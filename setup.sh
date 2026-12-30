#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
if [[ ! -d .venv ]]; then uv venv .venv; fi
uv pip install --python .venv/bin/python -r requirements.txt -e '.[visual,test]'
.venv/bin/python -m pytest -q
