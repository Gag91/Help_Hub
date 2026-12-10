#include "build.hpp"
#include "build_command.hpp"
#include "path.hpp"
#include "utils.hpp"

#include <chrono>
#include <system_error>

int Build::run() {
    if (const int result = clone(); result != 0)
        return result;
    if (const int result = compile(); result != 0)
        return result;

    return registerPath();
}

Packages ProjectBuild::package() const {
    return packageId;
}

const std::string &ProjectBuild::name() const {
    return packageName;
}

std::filesystem::path ProjectBuild::projectPath() const {
    return hubRoot / packageName;
}

int ProjectBuild::clone() {
    return cloneTo(hubRoot);
}

int ProjectBuild::cloneTo(const std::filesystem::path &destinationParent) {
    std::error_code ec;
    std::filesystem::create_directories(destinationParent, ec);
    if (ec) {
        print_error("Cannot create '" + destinationParent.string() + "': " + ec.message());
        return 1;
    }

    const std::filesystem::path destination = destinationParent / packageName;
    if (std::filesystem::exists(destination, ec)) {
        if (ec) {
            print_error("Cannot inspect '" + destination.string() + "': " + ec.message());
            return 1;
        }
        if (std::filesystem::exists(destination / ".git", ec) && !ec) {
            print_success(name() + " is already cloned.");
            return 0;
        }
        print_error("Refusing to overwrite existing directory '" +
                    destination.string() + "'.");
        return 1;
    }

    const std::string command =
        "git clone --depth 1 " + build_detail::quote_argument(repositoryUrl) +
        " " + build_detail::quote_argument(destination.string());
    const int result = build_detail::run_command(command, destinationParent);
    if (result != 0)
        print_error("Cloning " + name() + " failed with exit code " +
                    std::to_string(result) + ".");
    return result;
}

int ProjectBuild::registerPath() {
    if (headerOnly) {
        print_success(name() + " is header-only; no PATH entry is needed.");
        return 0;
    }

    Path path({}, projectPath());
    if (!path.registerPath()) {
        print_error("Could not add '" + projectPath().string() + "' to PATH.");
        return 1;
    }
    print_success(name() + " directory is available on PATH in new terminals.");
    return 0;
}

int ProjectBuild::compileWithHelpMake() const {
    if (headerOnly) {
        print_success(name() + " is header-only; no compilation is needed.");
        return 0;
    }

    const std::filesystem::path tool =
        hubRoot / "HelpMake" /
#ifdef _WIN32
        "hm.exe";
#else
        "hm";
#endif
    std::error_code ec;
    if (!std::filesystem::is_regular_file(tool, ec) || ec) {
        print_error("HelpMake is not built at '" + tool.string() +
                    "'. Build HelpMake first.");
        return 1;
    }

    const int result = build_detail::run_command(
        build_detail::quote_argument(tool.string()) + " -b --quiet", projectPath());
    if (result != 0)
        print_error("Compiling " + name() + " failed with exit code " + std::to_string(result) + ".");

    return result;
}

bool ProjectBuild::requiresCompiler() const {
    return !headerOnly;
}

int ProjectBuild::installHelpMakeBinary() const {
#ifdef _WIN32
    const std::string executableName = "hm.exe";
    const std::string archiveName = "hm-release.zip";
    const std::string releaseUrl =
        "https://github.com/Gag91/Help_Make/releases/latest/download/hm-windows-x86_64.zip";
    const std::string extractCommandPrefix = "powershell.exe -NoProfile -NonInteractive -Command ";
#elif defined(__APPLE__)
    const std::string executableName = "hm";
    const std::string archiveName = "hm-release.tar.gz";
    const std::string releaseUrl =
        "https://github.com/Gag91/Help_Make/releases/latest/download/hm-macos-x86_64.tar.gz";
    const std::string extractCommandPrefix = "tar -xzf ";
#else
    const std::string executableName = "hm";
    const std::string archiveName = "hm-release.tar.gz";
    const std::string releaseUrl =
        "https://github.com/Gag91/Help_Make/releases/latest/download/hm-linux-x86_64.tar.gz";
    const std::string extractCommandPrefix = "tar -xzf ";
#endif

    const std::filesystem::path executable = projectPath() / executableName;
    std::error_code ec;
    if (std::filesystem::is_regular_file(executable, ec) && !ec) {
        print_success("HelpMake executable is already available.");
        return 0;
    }

    const std::filesystem::path tempBase = std::filesystem::temp_directory_path(ec);
    if (ec) {
        print_error("Cannot locate the temporary directory: " + ec.message());
        return 1;
    }

    const auto timestamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const std::filesystem::path tempDirectory =
        tempBase / ("help_hub_helpmake_" + std::to_string(timestamp));
    if (!std::filesystem::create_directory(tempDirectory, ec) || ec) {
        print_error("Cannot create HelpMake download directory '" +
                    tempDirectory.string() + "': " + ec.message());
        return 1;
    }

    const std::filesystem::path extractDirectory = tempDirectory / "extracted";
    if (!std::filesystem::create_directory(extractDirectory, ec) || ec) {
        print_error("Cannot create HelpMake extraction directory '" +
                    extractDirectory.string() + "': " + ec.message());
        return 1;
    }

    const std::filesystem::path archive = tempDirectory / archiveName;
    const std::string downloadCommand =
#ifdef _WIN32
        "curl.exe -fL --retry 2 --retry-delay 1 " +
#else
        "curl -fL --retry 2 --retry-delay 1 " +
#endif
        build_detail::quote_argument(releaseUrl) + " -o " +
        build_detail::quote_argument(archive.string());
    int result = build_detail::run_command(downloadCommand, tempDirectory);
    if (result != 0) {
        print_error("Downloading the HelpMake release failed with exit code " +
                    std::to_string(result) + ". Temporary files are in '" +
                    tempDirectory.string() + "'.");
        return result;
    }

#ifdef _WIN32
    auto ps_quote = [](const std::string &value) {
        std::string quoted = "'";
        for (const char ch : value)
            quoted += ch == '\'' ? "''" : std::string(1, ch);
        return quoted + "'";
    };
    const std::string extractScript =
        "Expand-Archive -LiteralPath " + ps_quote(archive.string()) +
        " -DestinationPath " + ps_quote(extractDirectory.string()) + " -Force";
    const std::string extractCommand = extractCommandPrefix +
                                       build_detail::quote_argument(extractScript);
#else
    const std::string extractCommand = extractCommandPrefix +
                                       build_detail::quote_argument(archive.string()) + " -C " +
                                       build_detail::quote_argument(extractDirectory.string());
#endif
    result = build_detail::run_command(extractCommand, tempDirectory);
    if (result != 0) {
        print_error("Extracting the HelpMake release failed with exit code " +
                    std::to_string(result) + ". Temporary files are in '" +
                    tempDirectory.string() + "'.");
        return result;
    }

    const std::filesystem::path downloadedExecutable =
        extractDirectory / executableName;
    if (!std::filesystem::is_regular_file(downloadedExecutable, ec) || ec) {
        print_error("The HelpMake release did not contain '" + executableName +
                    "'. Temporary files are in '" + tempDirectory.string() + "'.");
        return 1;
    }

    std::filesystem::copy_file(downloadedExecutable, executable,
                               std::filesystem::copy_options::overwrite_existing, ec);
    if (ec) {
        print_error("Cannot install HelpMake to '" + executable.string() +
                    "': " + ec.message());
        return 1;
    }
#ifndef _WIN32
    std::filesystem::permissions(
        executable,
        std::filesystem::perms::owner_exec |
            std::filesystem::perms::group_exec |
            std::filesystem::perms::others_exec,
        std::filesystem::perm_options::add, ec);
    if (ec) {
        print_error("Cannot mark HelpMake executable: " + ec.message());
        return 1;
    }
#endif

    std::filesystem::remove_all(tempDirectory, ec);
    if (ec) {
        print_error("HelpMake was installed, but temporary files could not be removed from '" +
                    tempDirectory.string() + "': " + ec.message());
        return 1;
    }
    print_success("Installed the platform HelpMake release at '" +
                  executable.string() + "'.");
    return 0;
}

std::filesystem::path default_hub_root() {
#ifdef _WIN32
    return "C:\\Help_Hub";
#else
    const char *homeDirectory = std::getenv("HOME");
    if (!homeDirectory || !*homeDirectory)
        return {};
    return std::filesystem::path(homeDirectory) / "Help_Hub";
#endif
}
