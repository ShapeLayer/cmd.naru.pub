#include "shell/commands/date.hpp"

#include "shell/shell.hpp"

namespace cmd {

  std::string DateCommand::name() const {
    return "date";
  }

  std::string DateCommand::description() const {
    return "Displays or sets the date.";
  }

  std::string DateCommand::execute(Shell& shell, const std::vector<std::string>& args) {
    if (!args.empty() && (args[0] == "/?" || args[0] == "-?")) {
      return std::string(
        "Displays or sets the date.\n\n"
        "DATE [/T | date]\n\n"
        "Type DATE without parameters to display the current date setting and\n"
        "a prompt for a new one.  Press ENTER to keep the same date.\n\n"
        "If Command Extensions are enabled the DATE command supports\n"
        "the /T switch which tells the command to just output the\n"
        "current date, without prompting for a new date.");
    }

    if (!args.empty() && (args[0] == "/T" || args[0] == "/t")) {
      return shell.clock().dateString();
    }

    if (!args.empty()) {
      if (shell.clock().setDateFromIso(args[0])) {
        return {};
      }
      return "The system cannot accept the date entered.";
    }

    shell.beginDateInputMode();
    return std::string("The current date is: ") + shell.clock().dateString();
  }

}  // namespace cmd
