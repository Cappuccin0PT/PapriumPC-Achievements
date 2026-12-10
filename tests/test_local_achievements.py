# SPDX-License-Identifier: GPL-3.0-or-later
"""Build and exercise the isolated local module with synthetic events only.

Windows + MinGW GCC. All executable and profile output stays in a fresh temp directory.
Run with Python 3; no third-party Python packages or game files are needed.
"""
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
gcc = shutil.which('gcc') or r'C:\msys64\mingw64\bin\gcc.exe'
env = dict(os.environ)
env['PATH'] = str(Path(gcc).parent) + os.pathsep + env.get('PATH', '')
with tempfile.TemporaryDirectory(prefix='paprium-local-achievements-') as scratch:
    exe = str(Path(scratch) / 'test.exe')
    subprocess.run([gcc, '-std=c11', '-Wall', '-Wextra', '-Werror', '-I', str(root / 'targets/pc'),
                    str(root / 'targets/pc/pc_achievements.c'), str(root / 'tests/pc_achievements_test.c'),
                    '-o', exe], check=True, env=env)
    subprocess.run([exe, scratch], check=True, env=env)
    game_exe = str(Path(scratch) / 'game_test.exe')
    subprocess.run([gcc, '-std=c11', '-Wall', '-Wextra', '-Werror', '-I', str(root / 'targets/pc'),
                    str(root / 'targets/pc/pc_achievements.c'), str(root / 'targets/pc/pc_achievements_game.c'),
                    str(root / 'tests/pc_achievements_game_test.c'), '-o', game_exe], check=True, env=env)
    subprocess.run([game_exe, scratch], check=True, env=env)
