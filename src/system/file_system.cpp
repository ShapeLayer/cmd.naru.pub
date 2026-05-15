#include "system/file_system.hpp"

#include <algorithm>
#include <cctype>
#include <sstream>

namespace cmd {

  namespace {

    std::string trimCopy(const std::string& value) {
      std::size_t start = 0;
      while (start < value.size() && std::isspace(static_cast<unsigned char>(value[start]))) {
        ++start;
      }

      std::size_t end = value.size();
      while (end > start && std::isspace(static_cast<unsigned char>(value[end - 1]))) {
        --end;
      }
      return value.substr(start, end - start);
    }

  }  // namespace

  FileSystem::FileSystem() : cwd_("C:\\Users\\User") {
    ensureDir("C:\\");
    ensureDir("C:\\Users");
    ensureDir("C:\\Users\\User");
  }

  std::string FileSystem::cwd() const {
    return cwd_ + "\\";
  }

  bool FileSystem::changeDirectory(const std::string& rawPath, std::string& error) {
    const std::string absolute = makeAbsolute(rawPath);
    if (absolute.empty()) {
      error = "The system cannot find the path specified.";
      return false;
    }

    const std::string target = canonicalPath(absolute);
    if (!exists(target)) {
      error = "The system cannot find the path specified.";
      return false;
    }

    cwd_ = target;
    return true;
  }

  bool FileSystem::makeDirectory(const std::string& rawPath, std::string& error) {
    const std::string absolute = makeAbsolute(rawPath);
    if (absolute.empty()) {
      error = "The syntax of the command is incorrect.";
      return false;
    }

    const std::string target = canonicalPath(absolute);
    if (exists(target)) {
      error = "A subdirectory or file " + target + " already exists.";
      return false;
    }

    const auto sep = target.find_last_of('\\');
    std::string parent = "C:\\";
    if (sep != std::string::npos && sep > 2) {
      parent = target.substr(0, sep);
    }
    if (!exists(parent)) {
      error = "The system cannot find the path specified.";
      return false;
    }

    ensureDir(target);
    return true;
  }

  std::vector<std::string> FileSystem::listDirectory(
    const std::string& rawPath,
    std::string& error
  ) const {
    const std::string absolute = rawPath.empty() ? cwd_ : makeAbsolute(rawPath);
    if (absolute.empty()) {
      error = "File Not Found";
      return {};
    }

    const std::string target = canonicalPath(absolute);
    const auto it = tree_.find(target);
    if (it == tree_.end()) {
      error = "File Not Found";
      return {};
    }
    return it->second;
  }

  std::vector<std::string> FileSystem::tokenizePath(const std::string& rawPath) const {
    std::vector<std::string> parts;
    std::string token;
    const std::string input = normalizeSlashes(rawPath);
    for (char ch : input) {
      if (ch == '\\') {
        if (!token.empty()) {
          parts.push_back(token);
          token.clear();
        }
        continue;
      }
      token.push_back(ch);
    }
    if (!token.empty()) {
      parts.push_back(token);
    }
    return parts;
  }

  std::string FileSystem::normalizeSlashes(const std::string& input) const {
    std::string out = input;
    std::replace(out.begin(), out.end(), '/', '\\');
    return out;
  }

  std::string FileSystem::makeAbsolute(const std::string& rawPath) const {
    std::string path = trimCopy(rawPath);
    if (path.empty()) {
      return cwd_;
    }

    path = normalizeSlashes(path);
    if (path.size() >= 2 && std::isalpha(static_cast<unsigned char>(path[0])) && path[1] == ':') {
      if (path.size() == 2) {
        return toUpperAscii(path.substr(0, 1)) + ":\\";
      }
      if (path[2] == '\\') {
        return toUpperAscii(path.substr(0, 1)) + path.substr(1);
      }
      return toUpperAscii(path.substr(0, 1)) + ":\\" + path.substr(2);
    }

    if (!path.empty() && path.front() == '\\') {
      return cwd_.substr(0, 2) + path;
    }

    return cwd_ + "\\" + path;
  }

  std::string FileSystem::canonicalPath(const std::string& absolutePath) const {
    if (!validDrivePath(absolutePath)) {
      return {};
    }

    const std::string drive = toUpperAscii(absolutePath.substr(0, 1)) + ":";
    std::vector<std::string> stack;
    for (const std::string& part : tokenizePath(absolutePath.substr(2))) {
      if (part == ".") {
        continue;
      }
      if (part == "..") {
        if (!stack.empty()) {
          stack.pop_back();
        }
        continue;
      }
      stack.push_back(part);
    }

    std::ostringstream oss;
    oss << drive << "\\";
    for (std::size_t i = 0; i < stack.size(); ++i) {
      if (i > 0) {
        oss << "\\";
      }
      oss << stack[i];
    }

    std::string result = oss.str();
    if (result.size() > 3 && result.back() == '\\') {
      result.pop_back();
    }
    return result;
  }

  std::string FileSystem::toUpperAscii(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char ch) {
      return static_cast<char>(std::toupper(ch));
    });
    return value;
  }

  bool FileSystem::validDrivePath(const std::string& path) {
    return path.size() >= 3 && std::isalpha(static_cast<unsigned char>(path[0])) && path[1] == ':' && path[2] == '\\';
  }

  bool FileSystem::exists(const std::string& canonicalPath) const {
    return tree_.find(canonicalPath) != tree_.end();
  }

  void FileSystem::ensureDir(const std::string& canonicalPath) {
    if (exists(canonicalPath)) {
      return;
    }
    tree_[canonicalPath] = {};

    if (canonicalPath.size() <= 3) {
      return;
    }

    const auto sep = canonicalPath.find_last_of('\\');
    std::string parent = "C:\\";
    std::string name;
    if (sep != std::string::npos && sep > 2) {
      parent = canonicalPath.substr(0, sep);
      name = canonicalPath.substr(sep + 1);
    } else {
      name = canonicalPath.substr(3);
    }

    ensureDir(parent);
    auto& children = tree_[parent];
    if (std::find(children.begin(), children.end(), name) == children.end()) {
      children.push_back(name);
      std::sort(children.begin(), children.end());
    }
  }

}  // namespace cmd
