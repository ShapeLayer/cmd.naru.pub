#include "shell/shell.hpp"

#include <cstring>
#include <memory>
#include <string>

extern "C" {

  struct CmdEmuShellHandle {
    std::unique_ptr<cmd::Shell> shell;
    std::string outputBuffer;
    std::string promptBuffer;
    std::string bannerBuffer;
  };

  CmdEmuShellHandle* cmd_shell_create() {
    CmdEmuShellHandle* handle = new CmdEmuShellHandle();
    handle->shell = std::make_unique<cmd::Shell>();
    return handle;
  }

  void cmd_shell_destroy(CmdEmuShellHandle* handle) {
    delete handle;
  }

  const char* cmd_shell_execute(CmdEmuShellHandle* handle, const char* input) {
    if (handle == nullptr || handle->shell == nullptr) {
      return "";
    }

    const std::string command = (input == nullptr) ? "" : std::string(input);
    handle->outputBuffer = handle->shell->execute(command);
    return handle->outputBuffer.c_str();
  }

  const char* cmd_shell_prompt(CmdEmuShellHandle* handle) {
    if (handle == nullptr || handle->shell == nullptr) {
      return "";
    }

    handle->promptBuffer = handle->shell->prompt();
    return handle->promptBuffer.c_str();
  }

  const char* cmd_shell_banner(CmdEmuShellHandle* handle) {
    if (handle == nullptr || handle->shell == nullptr) {
      return "";
    }

    handle->bannerBuffer = cmd::Shell::bannerText();
    return handle->bannerBuffer.c_str();
  }

  int cmd_shell_background_color(CmdEmuShellHandle* handle) {
    if (handle == nullptr || handle->shell == nullptr) {
      return 0;
    }
    return handle->shell->backgroundColor();
  }

  int cmd_shell_foreground_color(CmdEmuShellHandle* handle) {
    if (handle == nullptr || handle->shell == nullptr) {
      return 15;
    }
    return handle->shell->foregroundColor();
  }

}
