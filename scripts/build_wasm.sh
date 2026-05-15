#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
OUT_DIR="${ROOT_DIR}/frontend"
OUT_JS="${OUT_DIR}/cmd_wasm.js"
SINGLE_FILE="${CMD_WASM_SINGLE_FILE:-1}"

ensure_emscripten() {
  if command -v emcc >/dev/null 2>&1; then
    return 0
  fi

  if [[ -n "${EMSDK:-}" ]] && [[ -f "${EMSDK}/emsdk_env.sh" ]]; then
    # shellcheck disable=SC1090
    source "${EMSDK}/emsdk_env.sh" >/dev/null 2>&1 || true
  fi

  if command -v emcc >/dev/null 2>&1; then
    return 0
  fi

  echo "[ERROR] emcc not found in PATH." >&2
  echo "        Activate emsdk first (example: source <emsdk>/emsdk_env.sh)." >&2
  return 1
}

ensure_emscripten

mkdir -p "${OUT_DIR}"

EM_FLAGS=(
  -std=c++17
  -I"${ROOT_DIR}/include"
  "${ROOT_DIR}/src/system/emulated_clock.cpp"
  "${ROOT_DIR}/src/system/file_system.cpp"
  "${ROOT_DIR}/src/shell/shell.cpp"
  "${ROOT_DIR}/src/shell/commands/cd.cpp"
  "${ROOT_DIR}/src/shell/commands/chdir.cpp"
  "${ROOT_DIR}/src/shell/commands/cls.cpp"
  "${ROOT_DIR}/src/shell/commands/cmd.cpp"
  "${ROOT_DIR}/src/shell/commands/color.cpp"
  "${ROOT_DIR}/src/shell/commands/date.cpp"
  "${ROOT_DIR}/src/shell/commands/dir.cpp"
  "${ROOT_DIR}/src/shell/commands/exit.cpp"
  "${ROOT_DIR}/src/shell/commands/help.cpp"
  "${ROOT_DIR}/src/shell/commands/md.cpp"
  "${ROOT_DIR}/src/shell/commands/mkdir.cpp"
  "${ROOT_DIR}/src/shell/commands/pwd.cpp"
  "${ROOT_DIR}/src/wasm_api.cpp"
  -O3
  --no-entry
  -sNO_EXIT_RUNTIME=1
  -sMODULARIZE=1
  -sENVIRONMENT=web
  -sEXPORT_NAME=createCmdModule
  -sEXPORTED_FUNCTIONS="['_malloc','_free','_cmd_shell_create','_cmd_shell_destroy','_cmd_shell_execute','_cmd_shell_prompt','_cmd_shell_banner','_cmd_shell_background_color','_cmd_shell_foreground_color']"
  -sEXPORTED_RUNTIME_METHODS="['ccall','cwrap','UTF8ToString']"
)

if [[ "${SINGLE_FILE}" == "1" ]]; then
  EM_FLAGS+=( -sSINGLE_FILE=1 )
fi

em++ "${EM_FLAGS[@]}" -o "${OUT_JS}"

echo "[OK] Built ${OUT_JS}"
if [[ "${SINGLE_FILE}" == "1" ]]; then
  echo "[INFO] Single-file mode enabled: no separate .wasm upload required."
else
  echo "[INFO] Separate wasm mode enabled: upload cmd_wasm.wasm with cmd_wasm.js."
fi
