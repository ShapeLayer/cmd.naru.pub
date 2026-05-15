#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"

"${ROOT_DIR}/scripts/build_wasm.sh"
"${ROOT_DIR}/scripts/serve_frontend.sh" "${1:-8080}"
