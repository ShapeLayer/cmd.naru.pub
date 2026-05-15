cmake_minimum_required(VERSION 3.16)
project(cmd LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(cmd_core STATIC
    src/system/emulated_clock.cpp
    src/system/file_system.cpp
    src/shell/shell.cpp
    src/shell/commands/cd.cpp
    src/shell/commands/chdir.cpp
    src/shell/commands/cls.cpp
    src/shell/commands/cmd.cpp
    src/shell/commands/color.cpp
    src/shell/commands/date.cpp
    src/shell/commands/exit.cpp
    src/shell/commands/md.cpp
    src/shell/commands/mkdir.cpp
    src/shell/commands/dir.cpp
    src/shell/commands/pwd.cpp
    src/shell/commands/help.cpp
)

target_include_directories(cmd_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

add_executable(cmd_cli src/main.cpp)
target_link_libraries(cmd_cli PRIVATE cmd_core)

if(EMSCRIPTEN)
    add_executable(cmd_wasm src/wasm_api.cpp)
    target_link_libraries(cmd_wasm PRIVATE cmd_core)
    set_target_properties(cmd_wasm PROPERTIES SUFFIX ".js")
    target_link_options(cmd_wasm PRIVATE
        "--no-entry"
        "-sNO_EXIT_RUNTIME=1"
        "-sMODULARIZE=1"
        "-sENVIRONMENT=web"
        "-sEXPORT_NAME=createCmdModule"
        "-sEXPORTED_FUNCTIONS=['_malloc','_free','_cmd_shell_create','_cmd_shell_destroy','_cmd_shell_execute','_cmd_shell_prompt','_cmd_shell_banner','_cmd_shell_background_color','_cmd_shell_foreground_color']"
        "-sEXPORTED_RUNTIME_METHODS=['ccall','cwrap','UTF8ToString']"
    )
endif()
