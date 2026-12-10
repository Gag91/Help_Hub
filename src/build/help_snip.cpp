#include "build.hpp"

namespace {

    class HelpSnipBuild final : public ProjectBuild {
      public:
        explicit HelpSnipBuild(const std::filesystem::path &root) : ProjectBuild(Packages::HELP_SNIP, "Help_Snip", "https://github.com/Gag91/Help_Snip", root) {}

        int compile() override {
            return compileWithHelpMake();
        }
    };

} // namespace

std::unique_ptr<Build> make_help_snip_build(const std::filesystem::path &hubRoot) {
    return std::make_unique<HelpSnipBuild>(hubRoot);
}
