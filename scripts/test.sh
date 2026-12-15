#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../src"
export UBSAN_OPTIONS=halt_on_error=1
for check in test_*.py; do
  [[ "$check" == test_compositor.py ]] && continue
  python3 "$check"
done
if [[ -n "${PAUSE_CROP:-}" ]]; then
  python3 test_compositor.py "$PAUSE_CROP"
  python3 test_icon.py "$PAUSE_CROP"
fi
if [[ -n "${ACCOUNT_CROP:-}" ]]; then
  python3 test_screen.py "$ACCOUNT_CROP"
fi
