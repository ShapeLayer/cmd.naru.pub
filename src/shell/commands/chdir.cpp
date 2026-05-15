#include "shell/commands/chdir.hpp"

#include "shell/shell.hpp"

namespace cmd {

  std::string ChdirCommand::name() const {
    return "chdir";
  }

  std::string ChdirCommand::description() const {
    return "Displays the name of or changes the current directory.";
  }

  std::string ChdirCommand::execute(Shell& shell, const std::vector<std::string>& args) {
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
