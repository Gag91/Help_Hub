#include "build.hpp"

namespace {

    class HelpSerializeBuild final : public ProjectBuild {
      public:
        explicit HelpSerializeBuild(const std::filesystem::path &root) : ProjectBuild(Packages::HELP_SERIALIZE, "Help_Serialize", "https://github.com/Gag91/Help_Serialize", root, true) {}

        int compile() override {
            return compileWithHelpMake();
        }
    };

} // namespace

std::unique_ptr<Build> make_help_serialize_build(const std::filesystem::path &hubRoot) {
    return std::make_unique<HelpSerializeBuild>(hubRoot);
}
