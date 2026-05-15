#include "shell/commands/pwd.hpp"

#include "shell/shell.hpp"

namespace cmd {

  std::string PwdCommand::name() const {
    return "pwd";
  }

  std::string PwdCommand::description() const {
    return "Prints the current working directory.";
  }

  std::string PwdCommand::execute(Shell& shell, const std::vector<std::string>& args) {
    (void)args;
    return shell.fileSystem().cwd();
  }

}  // namespace cmd
