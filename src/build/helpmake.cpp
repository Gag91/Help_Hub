#include "build.hpp"

namespace {

    class HelpMakeBuild final : public ProjectBuild {
      public:
        explicit HelpMakeBuild(const std::filesystem::path &root) : ProjectBuild(Packages::HELPMAKE, "HelpMake", "https://github.com/Gag91/HelpMake", root) {}

        int compile() override {
            return installHelpMakeBinary();
        }
    };

} // namespace

std::unique_ptr<Build> make_helpmake_build(const std::filesystem::path &hubRoot) {
    return std::make_unique<HelpMakeBuild>(hubRoot);
}
