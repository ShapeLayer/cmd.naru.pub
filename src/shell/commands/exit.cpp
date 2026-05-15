#include "shell/commands/exit.hpp"

#include "shell/shell.hpp"

namespace cmd {

  std::string ExitCommand::name() const {
    return "exit";
  }

  std::string ExitCommand::description() const {
    return "Quits the CMD.EXE program (command interpreter).";
  }

  std::string ExitCommand::execute(Shell& shell, const std::vector<std::string>& args) {
    (void)shell;
    (void)args;
    return "__CMD_EXIT__";
  }

}  // namespace cmd
