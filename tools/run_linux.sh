#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Launcher and native Linux adaptation: Cappuccin0PT.
set -eu
project=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
rom=${PAPRIUM_ROM:-}
if [ ! -x "$project/out/linux/Paprium" ] || [ ! -f "$project/out/linux/pc_game.so" ]; then
    if [ -z "$rom" ] || [ ! -r "$rom" ]; then
        echo 'Set PAPRIUM_ROM to your supported ROM before the first development build.' >&2
        echo 'See docs/LINUX.md for the required workspace and system dependencies.' >&2
        exit 2
    fi
    python3 "$project/targets/linux/build.py" "$rom"
fi
if [ -n "$rom" ]; then
    exec "$project/out/linux/Paprium" "$rom" "$@"
fi
exec "$project/out/linux/Paprium" "$@"
