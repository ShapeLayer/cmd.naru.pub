#pragma once

#include <string>
#include <vector>

namespace cmd {

class Shell;

  class Command {
  public:
    virtual ~Command() = default;

    virtual std::string name() const = 0;
    virtual std::string description() const = 0;
    virtual std::string execute(Shell& shell, const std::vector<std::string>& args) = 0;
  };

}  // namespace cmd
