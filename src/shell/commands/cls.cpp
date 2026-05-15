#include "shell/commands/cls.hpp"

#include "shell/shell.hpp"

namespace cmd {

  std::string ClsCommand::name() const {
    return "cls";
  }

  std::string ClsCommand::description() const {
    return "Clears the screen.";
  }

  std::string ClsCommand::execute(Shell& shell, const std::vector<std::string>& args) {
    (void)shell;
    (void)args;

    // ANSI escape code to clear the screen and move the cursor to the top-left corner
    return "\x1B[2J\x1B[H";
  }

}  // namespace cmd
