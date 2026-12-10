#include "hhub.hpp"
#include "utils.hpp"

#include <algorithm>
#include <cctype>
#include <system_error>

namespace {

    std::string normalize_name(const std::string &name) {
        std::string normalized;
        for (const unsigned char ch : name) {
            if (std::isalnum(ch))
                normalized += static_cast<char>(std::tolower(ch));
        }
        return normalized;
    }

    bool is_all(const std::string &name) {
        return normalize_name(name) == "all";
    }

    std::filesystem::path helpmake_executable(const std::filesystem::path &root) {
#ifdef _WIN32
        return root / "HelpMake" / "hm.exe";
#else
        return root / "HelpMake" / "hm";
#endif
    }

} // namespace

Hub::Hub() : Hub(default_hub_root()) {
    if (root.empty())
        print_error("HOME is not set; cannot choose the Help_Hub install directory.");
}

Hub::Hub(std::filesystem::path root) : root(std::move(root)), builders(make_builders(this->root)) {}

Build *Hub::find_package(const std::string &pkg) {
    const std::string requested = normalize_name(pkg);
    const auto it = std::find_if(builders.begin(), builders.end(), [&](const std::unique_ptr<Build> &builder) {
        return normalize_name(builder->name()) == requested;
    });

    return it == builders.end() ? nullptr : it->get();
}

int Hub::ensure_help_make() {
    if (root.empty())
        return 1;

    std::error_code ec;
    const std::filesystem::path executable = helpmake_executable(root);
    if (std::filesystem::is_regular_file(executable, ec) && !ec)
        return 0;

    Build *helpMake = find_package("HelpMake");
    if (!helpMake) {
        print_error("HelpMake builder is not registered.");
        return 1;
    }
    print_success("Bootstrapping HelpMake before compiling the requested project.");
    return helpMake->run();
}

int Hub::build(const std::string &pkg) {
    if (is_all(pkg))
        return build_all();
    if (root.empty())
        return 1;

    Build *builder = find_package(pkg);
    if (!builder) {
        print_error("Package '" + pkg + "' was not found.");
        print_all_pkgs();
        return 1;
    }

    if (builder->package() == Packages::HELPMAKE)
        return builder->run();

    if (const int result = builder->clone(); result != 0)
        return result;
    if (builder->requiresCompiler()) {
        if (const int result = ensure_help_make(); result != 0)
            return result;
    }
    if (const int result = builder->compile(); result != 0)
        return result;
    return builder->registerPath();
}

int Hub::build_all() {
    if (root.empty())
        return 1;

    Build *helpMake = find_package("HelpMake");
    if (!helpMake) {
        print_error("HelpMake builder is not registered.");
        return 1;
    }

    int overallResult = helpMake->run();
    std::error_code ec;
    if (!std::filesystem::is_regular_file(helpmake_executable(root), ec) || ec) {
        print_error("Cannot build other packages because HelpMake did not produce its executable.");
        return 1;
    }

    for (const auto &builder : builders) {
        if (builder->package() == Packages::HELPMAKE)
            continue;
        if (builder->run() != 0)
            overallResult = 1;
    }
    return overallResult;
}

int Hub::clone(const std::string &pkg) {
    std::error_code ec;
    const std::filesystem::path destinationParent = std::filesystem::current_path(ec);
    if (ec) {
        print_error("Cannot locate the current directory: " + ec.message());
        return 1;
    }

    if (is_all(pkg)) {
        int result = 0;
        for (const auto &builder : builders)
            if (builder->cloneTo(destinationParent) != 0)
                result = 1;
        return result;
    }

    Build *builder = find_package(pkg);
    if (!builder) {
        print_error("Package '" + pkg + "' was not found.");
        print_all_pkgs();
        return 1;
    }
    return builder->cloneTo(destinationParent);
}

int Hub::compile(const std::string &pkg) {
    if (root.empty())
        return 1;
    if (is_all(pkg)) {
        const int bootstrapResult = ensure_help_make();
        if (bootstrapResult != 0)
            return bootstrapResult;

        int result = 0;
        for (const auto &builder : builders)
            if (builder->compile() != 0)
                result = 1;
        return result;
    }

    Build *builder = find_package(pkg);
    if (!builder) {
        print_error("Package '" + pkg + "' was not found.");
        print_all_pkgs();
        return 1;
    }
    if (builder->package() != Packages::HELPMAKE && builder->requiresCompiler()) {
        const int result = ensure_help_make();
        if (result != 0)
            return result;
    }
    return builder->compile();
}

int Hub::register_path(const std::string &pkg) {
    if (root.empty())
        return 1;
    if (is_all(pkg)) {
        int result = 0;
        for (const auto &builder : builders)
            if (builder->registerPath() != 0)
                result = 1;
        return result;
    }

    Build *builder = find_package(pkg);
    if (!builder) {
        print_error("Package '" + pkg + "' was not found.");
        print_all_pkgs();
        return 1;
    }
    return builder->registerPath();
}

int Hub::print_all_pkgs() const {
    std::cout << "Available packages:\n";
    for (const auto &builder : builders)
        std::cout << " - " << builder->name() << '\n';
    std::cout << '\n';
    return 0;
}

bool Hub::is_pkg(const std::string &pkg) {
    return find_package(pkg) != nullptr;
}