#pragma once

#include <map>
#include <string>
#include <vector>

namespace cmd {

  class FileSystem {
  public:
    FileSystem();

    std::string cwd() const;
    bool changeDirectory(const std::string& rawPath, std::string& error);
    bool makeDirectory(const std::string& rawPath, std::string& error);
    std::vector<std::string> listDirectory(const std::string& rawPath, std::string& error) const;

  private:
    std::vector<std::string> tokenizePath(const std::string& rawPath) const;
    std::string normalizeSlashes(const std::string& input) const;
    std::string makeAbsolute(const std::string& rawPath) const;
    std::string canonicalPath(const std::string& absolutePath) const;
    static std::string toUpperAscii(std::string value);
    static bool validDrivePath(const std::string& path);

    bool exists(const std::string& canonicalPath) const;
    void ensureDir(const std::string& canonicalPath);

  private:
    std::map<std::string, std::vector<std::string>> tree_;
    std::string cwd_;
  };

}  // namespace cmd
