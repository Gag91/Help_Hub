#include "build_command.hpp"
#include "utils.hpp"

#include <cstdlib>
#include <system_error>

#ifndef _WIN32
#include <sys/wait.h>
#endif

namespace build_detail {

    std::string quote_argument(const std::string &argument) {
#ifdef _WIN32
        std::string quoted = "\"";
        for (const char ch : argument) {
            if (ch == '"')
                quoted += "\\\"";
            else
                quoted += ch;
        }
        quoted += '"';
        return quoted;
#else
        std::string quoted = "'";
        for (const char ch : argument) {
            if (ch == '\'')
                quoted += "'\\''";
            else
                quoted += ch;
        }
        quoted += '\'';
        return quoted;
#endif
    }

    int run_command(const std::string &command, const std::filesystem::path &workingDirectory) {
        std::error_code ec;
        const std::filesystem::path originalDirectory = std::filesystem::current_path(ec);
        if (ec) {
            print_error("Cannot determine the current working directory: " + ec.message());
            return 1;
        }

        std::filesystem::current_path(workingDirectory, ec);
        if (ec) {
            print_error("Cannot enter '" + workingDirectory.string() + "': " + ec.message());
            return 1;
        }

        const int status = std::system(command.c_str());
        std::filesystem::current_path(originalDirectory, ec);
        if (ec) {
            print_error("Cannot restore the current working directory: " + ec.message());
            return 1;
        }

        if (status == -1) {
            print_error("Could not start command: " + command);
            return 1;
        }

#ifdef _WIN32
        return status;
#else
        if (WIFEXITED(status))
            return WEXITSTATUS(status);
        if (WIFSIGNALED(status))
            return 128 + WTERMSIG(status);
        return 1;
#endif
    }

} // namespace build_detail
