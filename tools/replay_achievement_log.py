#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Read an event log and replay its LAST session offline in disposable profiles.

No SDK is linked and no online events are sent. Logged armed samples are expanded
to synthetic frames: output diagnoses rules, not real-game test certification.
Use --assisted to check the cheat exclusion against the same observations.
"""
import argparse
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

p=argparse.ArgumentParser(description=__doc__)
p.add_argument('log',type=Path)
p.add_argument('--assisted',action='store_true')
a=p.parse_args()
root=Path(__file__).resolve().parents[1]
raw=a.log.read_text(encoding='utf-8').split('\n')[:-1]
sessions=[i for i,line in enumerate(raw) if line.startswith('SESSION ')]
if not sessions:p.error('No complete SESSION header; eligibility history is unknown.')
lines=[]
for line in raw[sessions[-1]:]:
    if not line.startswith('STATE '):continue
    values={key:int(value,16 if key in {'flags','scene','thrones','low_thrones'} else 10)
            for key,value in re.findall(r'([a-z_]+)=([0-9A-Fa-f]+)',line)}
    values['state']=int(line.split()[1])
    if a.assisted:values['assisted']=1
    keys=['state','stage','section','mode','difficulty','flags','scene','step','thrones',
          'low_thrones','arena','ending','sax_alive','sax_dead','assisted','armed']
    if not all(key in values for key in keys):p.error('Unsupported/incomplete state sample.')
    lines.append(' '.join(format(values[k],'x' if k in {'flags','scene'} else 'd') for k in keys))
if not lines:p.error('No complete state samples in the last session.')
gcc=shutil.which('gcc') or r'C:\msys64\mingw64\bin\gcc.exe'
env=dict(os.environ);env['PATH']=str(Path(gcc).parent)+os.pathsep+env.get('PATH','')
print('OFFLINE RULE REPLAY - disposable profile, no SDK or website events.',flush=True)
print('Synthetic expansion of logged samples; not a completed gameplay test.',flush=True)
with tempfile.TemporaryDirectory(prefix='paprium-trace-replay-') as scratch:
    scratch=Path(scratch);exe=scratch/'replay.exe'
    subprocess.run([gcc,'-std=c11','-Wall','-Wextra','-Werror','-I',root/'targets/pc',
                   root/'targets/pc/pc_achievements.c',root/'targets/pc/pc_achievements_game.c',
                   root/'tests/pc_achievement_trace_replay.c','-o',exe],check=True,env=env)
    subprocess.run([exe,scratch/'trace.dat'],input='\n'.join(lines)+'\n',text=True,check=True,env=env)
