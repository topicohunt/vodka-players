#!/usr/bin/env bash
# Build the Windows x64 launcher, VISE plugin and installer on Linux.
set -euo pipefail
cd "$(dirname "$0")/.."
root=$PWD
if [[ -z "${ZIG:-}" ]]; then
  ZIG=$(command -v zig || python3 -c 'from pathlib import Path; import ziglang; print(Path(ziglang.__file__).with_name("zig"))')
fi
export ZIG
[[ "$("$ZIG" version)" == "0.14.1" ]] || { echo "Use Zig 0.14.1"; exit 1; }
file=VISE-Runner-Bundle-0.6.0-windows-x64.zip
mkdir -p build
bundle=${VISE_ZIP:-$root/build/$file}
if [[ ! -f "$bundle" && -z "${VISE_ZIP:-}" ]]; then
  curl -fLSs --retry 3 "https://github.com/letilav0/VISE/releases/download/v0.6.0/$file" -o "$bundle.tmp"
  mv "$bundle.tmp" "$bundle"
fi
bundle=$(realpath "$bundle")
cd src
python3 gen.py
bash build.sh
python3 bundle.py "$bundle"
bash setup.sh
