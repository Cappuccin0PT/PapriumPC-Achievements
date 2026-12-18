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
import subprocess

p = argparse.ArgumentParser(description=__doc__)
p.add_argument('--firmware', required=True)
p.add_argument('--sdl-dir', required=True)
p.add_argument('--sound-cores', required=True)
p.add_argument('--out', required=True)
p.add_argument('--workers', type=int, default=4)
p.add_argument('--icon',type=Path,help='Optional user-supplied .ico for Paprium.exe')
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
root=Path(__file__).resolve().parents[1]
entry=Path(a.out)/'Paprium.exe'
resources=[]
if a.icon:
    icon=a.icon.resolve();assert icon.is_file(),icon
    rc=Path(a.out)/'paprium-entry.rc'
    rc.write_text('1 ICON "'+icon.as_posix()+'"\n',encoding='utf-8')
    resource=Path(a.out)/'paprium-entry-res.o'
    windres=Path(pc_build.GCC).with_name('windres.exe')
    subprocess.run([windres,rc,'-O','coff','-o',resource],env=pc_build.env(),check=True)
    resources=[resource]
subprocess.run([pc_build.GCC,'-std=gnu11','-O2','-Wall','-Werror','-municode','-mwindows',
    '-s','-Wl,--no-insert-timestamp',root/'targets/pc/pc_entry.c',*resources,'-lshell32','-o',entry],env=pc_build.env(),check=True)
print('Built',entry)
