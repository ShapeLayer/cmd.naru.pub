#include <iostream>
#include <string>

#include "shell/shell.hpp"

int main() {
  cmd::Shell shell;
  std::string line;

  std::cout << cmd::Shell::bannerText() << std::endl;

  while (true) {
    std::cout << shell.prompt();
    if (!std::getline(std::cin, line)) {
      break;
    }

    const std::string output = shell.execute(line);
    if (output == "__CMD_EXIT__") {
      break;
    }
    if (!output.empty()) {
      std::cout << output << std::endl;
    }
  }

  return 0;
}
