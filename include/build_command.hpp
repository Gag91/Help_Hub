#pragma once

#include <filesystem>
#include <string>

namespace build_detail {

std::string quote_argument(const std::string &argument);
int run_command(const std::string &command, const std::filesystem::path &workingDirectory);

} // namespace build_detail
