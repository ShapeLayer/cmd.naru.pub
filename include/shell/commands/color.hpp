#pragma once

#include "shell/command.hpp"

namespace cmd {

  class ColorCommand : public Command {
  public:
    std::string name() const override;
    std::string description() const override;
    std::string execute(Shell& shell, const std::vector<std::string>& args) override;
  };

}  // namespace cmd
