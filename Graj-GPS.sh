#!/bin/sh
set -eu
root=$(dirname "$(readlink -f "$0")")
export GTA2_DIR="${GTA2_DIR:-$HOME/Downloads/gta2-linux}"
cd "$GTA2_DIR"
exec "$root/build_linux/reg2" "$@"
