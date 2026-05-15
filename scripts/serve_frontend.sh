#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
FRONTEND_DIR="${ROOT_DIR}/frontend"
PORT="${1:-8080}"

if [[ ! -d "${FRONTEND_DIR}" ]]; then
  echo "[ERROR] frontend directory not found: ${FRONTEND_DIR}" >&2
  exit 1
fi

if [[ ! -f "${FRONTEND_DIR}/cmd_wasm.js" ]]; then
  echo "[ERROR] cmd_wasm.js is missing in frontend/." >&2
  echo "        Run scripts/build_wasm.sh first." >&2
  exit 1
fi

if [[ ! -f "${FRONTEND_DIR}/cmd_wasm.wasm" ]]; then
  echo "[INFO] cmd_wasm.wasm not found. Assuming SINGLE_FILE build." >&2
fi

echo "[INFO] Serving frontend at http://localhost:${PORT}"
python3 -m http.server "${PORT}" --directory "${FRONTEND_DIR}"
