#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Source-only development checks. NOT a real-game achievement validation."""
from pathlib import Path
import math
import os
import shutil
import struct
import subprocess
import sys
import tempfile
import wave

root = Path(__file__).resolve().parents[1]
gcc = shutil.which('gcc') or r'C:\msys64\mingw64\bin\gcc.exe'
env = dict(os.environ)
env['PATH'] = str(Path(gcc).parent) + os.pathsep + env.get('PATH', '')
def run(args):
    subprocess.run(list(map(str, args)), cwd=root, env=env, check=True)
run([sys.executable, root / 'tests/test_local_achievements.py'])
run([sys.executable, root / 'tests/test_recomp.py'])
run([sys.executable, root / 'tests/test_net.py'])
run([sys.executable, root / 'tests/test_nat.py'])
with tempfile.TemporaryDirectory(prefix='paprium-source-checks-') as scratch:
    folder = Path(scratch)
    for name, sources in [
        ('widescreen', ['tests/pc_widescreen_test.c','targets/pc/pr_render.c','targets/pc/pr_planes.c','targets/pc/pr_sprites.c','targets/pc/pc_wide.c']),
        ('audio', ['tests/pc_audio_test.c']),
        ('menu', ['tests/pc_menu_test.c', 'targets/pc/pc_menu.c', 'targets/pc/pc_font.c']),
    ]:
        exe = folder / (name + '.exe')
        run([gcc, '-std=gnu11', '-O2', '-Wall', '-Werror', '-I', root / 'targets/pc',
             *[root / s for s in sources], '-o', exe])
        run([exe, folder] if name == 'menu' else [exe])
    # Original synthetic tones only; no third-party sound or game asset.
    wav_file = folder / 'synthetic-notice.wav'
    pcm = bytearray()
    for i in range(48000):
        pcm.extend(struct.pack('<hh', int(10000 * math.sin(2 * math.pi * 440 * i / 48000)),
                               int(10000 * math.sin(2 * math.pi * 660 * i / 48000))))
    with wave.open(str(wav_file), 'wb') as wav:
        wav.setparams((2, 2, 48000, 0, 'NONE', 'not compressed'))
        wav.writeframes(pcm)
    run([sys.executable, root / 'tests/test_notification.py', wav_file])
print('PASS: synthetic source checks. Development checks do not replace gameplay verification.')
