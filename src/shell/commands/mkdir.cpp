#include "shell/commands/mkdir.hpp"

#include "shell/shell.hpp"

namespace cmd {

  std::string MkdirCommand::name() const {
    return "mkdir";
  }

  std::string MkdirCommand::description() const {
    return "Creates a directory.";
  }

  std::string MkdirCommand::execute(Shell& shell, const std::vector<std::string>& args) {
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
