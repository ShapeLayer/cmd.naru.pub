#include "shell/commands/color.hpp"

#include <cctype>
#include <algorithm>

#include "shell/shell.hpp"

namespace cmd {

  namespace {

  bool isValidHexColorAttribute(const std::string& code) {
    if (code.empty() || code.size() > 2) {
      return false;
    }

    for (char ch : code) {
      const unsigned char u = static_cast<unsigned char>(ch);
      if (!std::isxdigit(u)) {
        return false;
      }
    }

    return true;
  }

  int hexToInt(char ch) {
    const unsigned char u = static_cast<unsigned char>(ch);
    if (u >= '0' && u <= '9') {
      return static_cast<int>(u - '0');
    }

    return 10 + static_cast<int>(std::tolower(u) - 'a');
  }

  std::string toLowerAscii(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char ch) {
      return static_cast<char>(std::tolower(ch));
    });
    return value;
  }

  }  // namespace

  std::string ColorCommand::name() const {
    return "color";
  }

  std::string ColorCommand::description() const {
    return "Changes console text/background colors.";
  }

  std::string ColorCommand::execute(Shell& shell, const std::vector<std::string>& args) {
    if (args.empty()) {
      shell.resetColors();
      return shell.ansiColorSequence();
    }

    if (args[0] == "/?") {
      return "Changes the foreground and background colors.\n"
             "COLOR [attr]\n"
             "  attr: one hex digit (foreground) or two hex digits (background/foreground).";
    }

    if (args.size() > 1) {
      return "The syntax of the command is incorrect.";
    }

    if (!isValidHexColorAttribute(args[0])) {
      return "Invalid parameter - " + args[0];
    }

    const std::string attr = toLowerAscii(args[0]);

    int background = shell.backgroundColor();
    int foreground = shell.foregroundColor();

    if (attr.size() == 1) {
      background = shell.defaultBackgroundColor();
      foreground = hexToInt(attr[0]);
    } else {
      background = hexToInt(attr[0]);
      foreground = hexToInt(attr[1]);
    }

    if (background == foreground) {
      return "ERROR: The foreground and background color attributes cannot be the same.";
    }

    shell.setColors(background, foreground);
    return shell.ansiColorSequence();
  }

}  // namespace cmd
