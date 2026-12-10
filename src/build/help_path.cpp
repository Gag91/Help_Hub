#include "build.hpp"

namespace {

    class HelpPathBuild final : public ProjectBuild {
      public:
        explicit HelpPathBuild(const std::filesystem::path &root) : ProjectBuild(Packages::HELP_PATH, "Help_Path", "https://github.com/Gag91/Help_Path", root) {}

        int compile() override {
            return compileWithHelpMake();
        }
    };

} // namespace

std::unique_ptr<Build> make_help_path_build(const std::filesystem::path &hubRoot) {
    return std::make_unique<HelpPathBuild>(hubRoot);
}
