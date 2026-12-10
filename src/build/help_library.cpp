#include "build.hpp"

namespace {

    class HelpLibraryBuild final : public ProjectBuild {
      public:
        explicit HelpLibraryBuild(const std::filesystem::path &root) : ProjectBuild(Packages::HELP_LIBRARY, "Help_Library", "https://github.com/Gag91/Help_Library", root, true) {}

        int compile() override {
            return compileWithHelpMake();
        }
    };

} // namespace

std::unique_ptr<Build> make_help_library_build(const std::filesystem::path &hubRoot) {
    return std::make_unique<HelpLibraryBuild>(hubRoot);
}