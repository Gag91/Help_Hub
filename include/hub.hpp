#pragma once

#include "build.hpp"

#include <filesystem>
#include <memory>
#include <string>
#include <vector>

class Hub {
  private:
    std::filesystem::path root;
    std::vector<std::unique_ptr<Build>> builders;

    Build *find_package(const std::string &pkg);
    int ensure_help_make();

  public:
    Hub();
    explicit Hub(std::filesystem::path root);
    ~Hub() = default;

    int build(const std::string &pkg);
    int build_all();
    int clone(const std::string &pkg);
    int compile(const std::string &pkg);
    int register_path(const std::string &pkg);
    int print_all_pkgs() const;

    bool is_pkg(const std::string &pkg);
};
