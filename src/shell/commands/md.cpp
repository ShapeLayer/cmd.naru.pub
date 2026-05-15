#include "shell/commands/md.hpp"

#include "shell/shell.hpp"

namespace cmd {

  std::string MdCommand::name() const {
    return "md";
  }

  std::string MdCommand::description() const {
    return "Creates a directory.";
  }

  std::string MdCommand::execute(Shell& shell, const std::vector<std::string>& args) {
    if (args.empty()) {
      return "The syntax of the command is incorrect.";
    }

    std::string error;
    if (!shell.fileSystem().makeDirectory(args[0], error)) {
      return error;
    }

    return {};
  }

}  // namespace cmd
