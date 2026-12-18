#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Reject accidentally tracked private data, binaries and local media."""
from pathlib import Path
import argparse
import re
import subprocess
import sys

root = Path(__file__).resolve().parents[1]
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--include-untracked',action='store_true',help='Also check non-ignored new source for a local preview')
args=parser.parse_args()
command=['git','ls-files','-z']+(['--cached','--others','--exclude-standard'] if args.include_untracked else [])
paths = subprocess.check_output(command, cwd=root).decode('utf-8').split('\0')
extensions = {'.bin', '.gen', '.smd', '.srm', '.sav', '.dat', '.exe', '.dll', '.o', '.obj',
              '.pdb', '.map', '.zip', '.7z', '.png', '.jpg', '.jpeg', '.webp', '.ppm',
              '.mp3', '.wav', '.pcm', '.mp4', '.ora', '.log', '.lock', '.tmp'}
local_roots = {'out', 'gen', 'deps', 'private', 'test-data', 'cache', 'dist', 'ui', 'builder', 'portable-releases'}
secrets = re.compile(rb'(?:gh[pousr]_[A-Za-z0-9]{30,}|github_pat_[A-Za-z0-9_]{30,}|-----BEGIN (?:RSA |EC |OPENSSH )?PRIVATE KEY-----)')
personal_path = re.compile(rb'[A-Za-z]:[\\/]+Users[\\/]+[A-Za-z0-9_~.-]+', re.I)
errors = []
for name in filter(None, paths):
    p = Path(name)
    if p.suffix.lower() in extensions or p.parts[0].lower() in local_roots:
        errors.append((name, 'local/binary/media path'))
    if name.startswith('assets/local/') or p.name in {'paprium_pc.cfg', 'frontend_ui.cfg', '.env'} or p.name.startswith('.env.'):
        errors.append((name, 'local configuration'))
    raw = (root / p).read_bytes()
    if b'\0' in raw:
        errors.append((name, 'binary content'))
    if secrets.search(raw):
        errors.append((name, 'possible secret; value withheld'))
    if personal_path.search(raw):
        errors.append((name, 'personal absolute path; value withheld'))
if errors:
    for name, why in errors:
        print(f'FAIL: {name}: {why}')
    sys.exit(1)
print(f'PASS: {sum(bool(p) for p in paths)} source files; no local media, binaries, saves, credentials or user paths')
