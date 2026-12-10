#include "build.hpp"

namespace {

    class HelpBenchBuild final : public ProjectBuild {
      public:
        explicit HelpBenchBuild(const std::filesystem::path &root) : ProjectBuild(Packages::HELP_BENCH, "Help_Bench", "https://github.com/Gag91/Help_Bench", root) {}

        int compile() override {
            return compileWithHelpMake();
        }
    };

} // namespace

std::unique_ptr<Build> make_help_bench_build(const std::filesystem::path &hubRoot) {
    return std::make_unique<HelpBenchBuild>(hubRoot);
}