#pragma once

#include <filesystem>

class Path {
  private:
    std::filesystem::path filename;
    std::filesystem::path dirPath;

  public:
    Path(std::filesystem::path filename, std::filesystem::path dirPath);

    bool registerFile();
    bool registerPath();
};
