#include "build.hpp"

std::vector<std::unique_ptr<Build>> make_builders(const std::filesystem::path &hubRoot) {
    std::vector<std::unique_ptr<Build>> builders;
    builders.reserve(7);
    builders.push_back(make_help_library_build(hubRoot));
    builders.push_back(make_helpmake_build(hubRoot));
    builders.push_back(make_help_temp_build(hubRoot));
    builders.push_back(make_help_bench_build(hubRoot));
    builders.push_back(make_help_path_build(hubRoot));
    builders.push_back(make_help_serialize_build(hubRoot));
    builders.push_back(make_help_snip_build(hubRoot));
    return builders;
}
