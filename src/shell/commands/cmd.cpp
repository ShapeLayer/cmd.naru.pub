#include "shell/commands/cmd.hpp"

#include "shell/shell.hpp"

namespace cmd {

  std::string CmdCommand::name() const {
    return "cmd";
  }

  std::string CmdCommand::description() const {
    return "Starts a new command interpreter session.";
  }

  std::string CmdCommand::execute(Shell& shell, const std::vector<std::string>& args) {
    (void)args;
    return "\n" + Shell::bannerText() + "\n";
  }

}  // namespace cmd
