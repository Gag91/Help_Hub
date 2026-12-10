#pragma once

#include <cstddef>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

enum class Packages : std::size_t {
    HELP_LIBRARY,
    HELPMAKE,
    HELP_TEMP,
    HELP_BENCH,
    HELP_PATH,
    HELP_SERIALIZE,
    HELP_SNIP,
};

class Build {
  public:
    virtual ~Build() = default;

    virtual Packages package() const = 0;
    virtual const std::string &name() const = 0;
    virtual int clone() = 0;
    virtual int cloneTo(const std::filesystem::path &destinationParent) = 0;
    virtual int compile() = 0;
    virtual int registerPath() = 0;
    virtual bool requiresCompiler() const {
        return true;
    }

    int run();
};

class ProjectBuild : public Build {
  private:
    Packages packageId;
    std::string packageName;
    std::string repositoryUrl;
    std::filesystem::path hubRoot;
    bool headerOnly;

  protected:
    std::filesystem::path projectPath() const;
    int compileWithHelpMake() const;
    int installHelpMakeBinary() const;

  public:
    ProjectBuild(Packages packageId, std::string packageName, std::string repositoryUrl, std::filesystem::path hubRoot, bool headerOnly = false) : packageId(packageId), packageName(std::move(packageName)),
                                                                                                                                                 repositoryUrl(std::move(repositoryUrl)), hubRoot(std::move(hubRoot)), headerOnly(headerOnly) {}

    Packages package() const override;
    const std::string &name() const override;
    int clone() override;
    int cloneTo(const std::filesystem::path &destinationParent) override;
    int registerPath() override;
    bool requiresCompiler() const override;
};

std::vector<std::unique_ptr<Build>> make_builders(const std::filesystem::path &hubRoot);
std::filesystem::path default_hub_root();

std::unique_ptr<Build> make_help_library_build(const std::filesystem::path &hubRoot);
std::unique_ptr<Build> make_helpmake_build(const std::filesystem::path &hubRoot);
std::unique_ptr<Build> make_help_temp_build(const std::filesystem::path &hubRoot);
std::unique_ptr<Build> make_help_bench_build(const std::filesystem::path &hubRoot);
std::unique_ptr<Build> make_help_path_build(const std::filesystem::path &hubRoot);
std::unique_ptr<Build> make_help_serialize_build(const std::filesystem::path &hubRoot);
std::unique_ptr<Build> make_help_snip_build(const std::filesystem::path &hubRoot);
