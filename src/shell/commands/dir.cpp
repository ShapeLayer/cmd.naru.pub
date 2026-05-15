#include "shell/commands/dir.hpp"

#include <sstream>

#include "shell/shell.hpp"

namespace cmd {

  std::string DirCommand::name() const {
    return "dir";
  }

  std::string DirCommand::description() const {
    return "Lists directory contents.";
  }

  std::string DirCommand::execute(Shell& shell, const std::vector<std::string>& args) {
    const std::string target = args.empty() ? "" : args[0];

    std::string error;
    const std::vector<std::string> entries = shell.fileSystem().listDirectory(target, error);
    if (!error.empty()) {
      return error;
    }

    std::ostringstream oss;
    oss << " Directory of " << (target.empty() ? shell.fileSystem().cwd() : target) << "\n\n";
    for (const std::string& entry : entries) {
      oss << "<DIR>\t" << entry << "\n";
    }
    oss << "\n" << entries.size() << " Dir(s)";
    return oss.str();
  }

}  // namespace cmd
