#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Launcher and local achievements: Cappuccin0PT.
"""Build the native player/frontend, without embedding a ROM or translated game.

Requires Windows, MSYS2 MinGW-w64 GCC, SDL2 2.30.9 development package, firmware
from paprium-pocket v0.3.0, and the original 0.1.0 package's sound_cores sources.
See targets/pc/pc_build.py for compiler discovery and dependency tracking.
"""
import argparse
from pathlib import Path
import sys

p = argparse.ArgumentParser(description=__doc__)
p.add_argument('--firmware', required=True)
p.add_argument('--sdl-dir', required=True)
p.add_argument('--sound-cores', required=True)
p.add_argument('--out', required=True)
p.add_argument('--workers', type=int, default=4)
a = p.parse_args()
for name in ('firmware', 'sdl_dir', 'sound_cores', 'out'):
    setattr(a, name, str(Path(getattr(a, name)).resolve()))
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'targets/pc'))
import pc_build
Path(a.out).mkdir(parents=True, exist_ok=True)
pc_build.build_player_program(a.firmware, a.out, a.sdl_dir,
    'f9192ac55b915ac65765688bd4944c98d4ebe2ea994e6d312e2e6e52f7e79d09',
    '370B489E08CD2F0D',
    {key: str(Path(a.sound_cores) / key) for key in ('z80', 'fm', 'psg')},
    workers=a.workers)
