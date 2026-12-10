#include "path.hpp"
#include "utils.hpp"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <string>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <system_error>
#endif

namespace {

    std::string normalized_path(std::string value) {
        std::replace(value.begin(), value.end(), '\\', '/');
#ifdef _WIN32
        std::transform(value.begin(), value.end(), value.begin(), [](unsigned char ch) {
            return static_cast<char>(std::tolower(ch));
        });
#endif
        while (value.size() > 1 && value.back() == '/')
            value.pop_back();

        return value;
    }

#ifndef _WIN32
    std::string single_quote(const std::string &value) {
        std::string quoted = "'";
        for (const char ch : value) {
            if (ch == '\'')
                quoted += "'\\''";
            else
                quoted += ch;
        }

        quoted += '\'';
        return quoted;
    }

    std::string fish_quote(const std::string &value) {
        std::string quoted = "'";
        for (const char ch : value) {
            if (ch == '\\' || ch == '\'')
                quoted += '\\';
            quoted += ch;
        }

        quoted += '\'';
        return quoted;
    }

    std::filesystem::path shell_config_path(const std::filesystem::path &home, const std::string &shell) {
        const std::string shellName = std::filesystem::path(shell).filename().string();
        if (shellName == "fish")
            return home / ".config" / "fish" / "config.fish";
#ifdef __APPLE__
        if (shellName == "zsh")
            return home / ".zprofile";
        if (shellName == "bash")
            return home / ".bash_profile";
#else
        if (shellName == "zsh")
            return home / ".zshrc";
        if (shellName == "bash")
            return home / ".bashrc";
#endif
        return home / ".profile";
    }
#endif

} // namespace

Path::Path(std::filesystem::path filename, std::filesystem::path dirPath) : filename(std::move(filename)), dirPath(std::move(dirPath)) {}

bool Path::registerFile() {
    std::error_code ec;
    if (filename.empty() || !std::filesystem::is_regular_file(filename, ec) || ec) {
        print_error("Cannot register missing file '" + filename.string() + "'.");
        return false;
    }

    std::filesystem::path parent = filename.parent_path();
    if (parent.empty())
        parent = ".";
    return Path({}, std::move(parent)).registerPath();
}

bool Path::registerPath() {
    std::error_code ec;
    if (dirPath.empty() || !std::filesystem::is_directory(dirPath, ec) || ec) {
        print_error("Cannot register missing directory '" + dirPath.string() + "'.");
        return false;
    }

    std::filesystem::path canonicalPath = std::filesystem::weakly_canonical(dirPath, ec);
    if (ec) {
        ec.clear();
        canonicalPath = std::filesystem::absolute(dirPath, ec);
    }
    if (ec) {
        print_error("Cannot resolve directory '" + dirPath.string() + "': " +
                    ec.message());
        return false;
    }

    const std::string pathValue = canonicalPath.string();

#ifdef _WIN32
    HKEY key = nullptr;
    DWORD disposition = 0;
    const LSTATUS openStatus = RegCreateKeyExA(
        HKEY_CURRENT_USER, "Environment", 0, nullptr, 0,
        KEY_QUERY_VALUE | KEY_SET_VALUE, nullptr, &key, &disposition);
    if (openStatus != ERROR_SUCCESS) {
        print_error("Cannot open the current-user Environment registry key (error " +
                    std::to_string(openStatus) + ").");
        return false;
    }

    DWORD valueType = REG_EXPAND_SZ;
    DWORD bufferSize = 0;
    LSTATUS queryStatus =
        RegQueryValueExA(key, "Path", nullptr, &valueType, nullptr, &bufferSize);
    std::string currentPath;
    if (queryStatus == ERROR_SUCCESS && bufferSize > 0) {
        std::vector<char> buffer(static_cast<size_t>(bufferSize) + 1, '\0');
        queryStatus = RegQueryValueExA(
            key, "Path", nullptr, &valueType,
            reinterpret_cast<LPBYTE>(buffer.data()), &bufferSize);
        if (queryStatus != ERROR_SUCCESS) {
            RegCloseKey(key);
            print_error("Cannot read the current-user PATH registry value (error " +
                        std::to_string(queryStatus) + ").");
            return false;
        }
        currentPath.assign(buffer.data());
    } else if (queryStatus != ERROR_FILE_NOT_FOUND &&
               queryStatus != ERROR_SUCCESS) {
        RegCloseKey(key);
        print_error("Cannot query the current-user PATH registry value (error " +
                    std::to_string(queryStatus) + ").");
        return false;
    }

    size_t start = 0;
    while (start <= currentPath.size()) {
        const size_t end = currentPath.find(';', start);
        std::string entry = currentPath.substr(
            start, end == std::string::npos ? end : end - start);
        if (entry.size() >= 2 && entry.front() == '"' && entry.back() == '"')
            entry = entry.substr(1, entry.size() - 2);
        if (normalized_path(entry) == normalized_path(pathValue)) {
            RegCloseKey(key);
            return true;
        }
        if (end == std::string::npos)
            break;
        start = end + 1;
    }

    while (!currentPath.empty() && currentPath.back() == ';')
        currentPath.pop_back();
    const std::string updatedPath =
        currentPath.empty() ? pathValue : currentPath + ";" + pathValue;
    const DWORD writeType =
        valueType == REG_SZ || valueType == REG_EXPAND_SZ ? valueType : REG_EXPAND_SZ;
    if (updatedPath.size() >= MAXDWORD ||
        RegSetValueExA(key, "Path", 0, writeType,
                       reinterpret_cast<const BYTE *>(updatedPath.c_str()),
                       static_cast<DWORD>(updatedPath.size() + 1)) != ERROR_SUCCESS) {
        RegCloseKey(key);
        print_error("Cannot update the current-user PATH registry value.");
        return false;
    }
    RegCloseKey(key);

    DWORD_PTR messageResult = 0;
    SendMessageTimeoutA(HWND_BROADCAST, WM_SETTINGCHANGE, 0,
                        reinterpret_cast<LPARAM>("Environment"),
                        SMTO_ABORTIFHUNG, 5000, &messageResult);
    return true;
#else
    const char *homeEnvironment = std::getenv("HOME");
    const char *shellEnvironment = std::getenv("SHELL");
    if (!homeEnvironment || !*homeEnvironment) {
        print_error("HOME is not set; cannot choose a shell startup file.");
        return false;
    }
    const std::filesystem::path home(homeEnvironment);
    const std::string shell = shellEnvironment ? shellEnvironment : "";
    const std::filesystem::path configPath = shell_config_path(home, shell);

    if (std::filesystem::exists(configPath, ec) && !ec) {
        std::ifstream existing(configPath);
        if (!existing) {
            print_error("Cannot read shell configuration '" + configPath.string() + "'.");
            return false;
        }
        const std::string marker = "# Help_Hub PATH entry: " + pathValue;
        std::string line;
        while (std::getline(existing, line)) {
            if (line == marker)
                return true;
        }
        if (existing.bad()) {
            print_error("Failed while reading '" + configPath.string() + "'.");
            return false;
        }
    } else if (ec) {
        print_error("Cannot inspect shell configuration '" + configPath.string() +
                    "': " + ec.message());
        return false;
    }

    std::filesystem::create_directories(configPath.parent_path(), ec);
    if (ec) {
        print_error("Cannot create shell configuration directory: " + ec.message());
        return false;
    }
    std::ofstream config(configPath, std::ios::app);
    if (!config) {
        print_error("Cannot write shell configuration '" + configPath.string() + "'.");
        return false;
    }

    config << "\n# Help_Hub PATH entry: " << pathValue << '\n';
    if (std::filesystem::path(shell).filename() == "fish")
        config << "fish_add_path -- " << fish_quote(pathValue) << '\n';
    else
        config << "export PATH=" << single_quote(pathValue) << ":\"$PATH\"\n";
    if (!config) {
        print_error("Failed while updating '" + configPath.string() + "'.");
        return false;
    }
    return true;
#endif
}
