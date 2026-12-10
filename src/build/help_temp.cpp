#include "build.hpp"

namespace {

    class HelpTempBuild final : public ProjectBuild {
      public:
        explicit HelpTempBuild(const std::filesystem::path &root) : ProjectBuild(Packages::HELP_TEMP, "HelpTemp", "https://github.com/Gag91/HelpTemp", root) {}

        int compile() override {
            return compileWithHelpMake();
        }
    };

} // namespace

std::unique_ptr<Build> make_help_temp_build(const std::filesystem::path &hubRoot) {
    return std::make_unique<HelpTempBuild>(hubRoot);
}
