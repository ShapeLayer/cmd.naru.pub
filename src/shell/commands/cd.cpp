#include "shell/commands/cd.hpp"

#include "shell/shell.hpp"

namespace cmd {

  std::string CdCommand::name() const {
    return "cd";
  }

  std::string CdCommand::description() const {
    return "Changes the current directory.";
  }

  std::string CdCommand::execute(Shell& shell, const std::vector<std::string>& args) {
    if (args.empty()) {
      return shell.fileSystem().cwd();
    }

    std::string error;
    if (!shell.fileSystem().changeDirectory(args[0], error)) {
      return error;
    }

    return shell.fileSystem().cwd();
  }

}  // namespace cmd
