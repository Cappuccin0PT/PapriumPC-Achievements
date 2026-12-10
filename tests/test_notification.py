# SPDX-License-Identifier: GPL-3.0-or-later
"""Test a notification WAV through the audio output, without opening speakers.

Usage: python tests/test_notification.py PATH_TO_achievement-unlock.wav [SDL2_DEV_FOLDER]
Requires Windows + MinGW-w64 GCC; uses only Python's standard library.
"""
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import wave

root = Path(__file__).resolve().parents[1]
with wave.open(sys.argv[1], 'rb') as wav:
    assert (wav.getframerate(), wav.getnchannels(), wav.getsampwidth()) == (48000, 2, 2)
    pcm = wav.readframes(wav.getnframes())
gcc = shutil.which('gcc') or r'C:\msys64\mingw64\bin\gcc.exe'
env = dict(os.environ)
env['PATH'] = str(Path(gcc).parent) + os.pathsep + env.get('PATH', '')
with tempfile.TemporaryDirectory(prefix='paprium-notification-') as scratch:
    folder = Path(scratch)
    (folder / 'sound.pcm').write_bytes(pcm)
    exe = folder / 'test.exe'
    subprocess.run([gcc, '-std=gnu11', '-O2', '-Wall', '-Wextra', '-Werror',
                    '-I', str(root / 'targets/pc'), str(root / 'tests/pc_notification_test.c'),
                    '-o', str(exe)], check=True, env=env)
    subprocess.run([str(exe), str(folder / 'sound.pcm')], check=True, env=env)
    if len(sys.argv) > 2:
        sdk = Path(sys.argv[2]) / 'x86_64-w64-mingw32'
        native = folder / 'frontend.exe'
        subprocess.run([gcc, '-std=gnu11', '-O2', '-fwhole-program',
                        '-ffunction-sections', '-fdata-sections', '-Wl,--gc-sections',
                        '-I', str(root / 'targets/pc'), '-I', str(sdk / 'include/SDL2'),
                        str(root / 'tests/pc_frontend_notice_test.c'), '-L', str(sdk / 'lib'),
                        '-lSDL2', '-lgdi32', '-lole32', '-lwindowscodecs', '-luuid', '-lcomdlg32',
                        '-o', str(native)], check=True, env=env)
        package = Path(sys.argv[1]).resolve().parent.parent
        env['PATH'] = str(package) + os.pathsep + str(sdk / 'bin') + os.pathsep + env['PATH']
        subprocess.run([str(native), str(package)], check=True, env=env)
