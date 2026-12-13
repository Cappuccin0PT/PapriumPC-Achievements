#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Synthetic SDK/adapter checks. This does NOT validate the live game detectors."""
from pathlib import Path
import json, os, subprocess, sys, tempfile
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'targets/pc'))
import pc_build
env=pc_build.env()
with tempfile.TemporaryDirectory(prefix='paprium-recomp-') as scratch:
    tmp=Path(scratch);exe=tmp/'bridge.exe'
    jobs=pc_build.machine_jobs(str(tmp/'obj'),'-O1',('pc_achievements','pc_achievements_game','pc_recomp'))
    objects=pc_build.compile_jobs(jobs,4)
    subprocess.run([pc_build.GCC,'-std=gnu11','-O1','-Wall','-Werror','-I',str(root/'targets/pc'),str(root/'tests/pc_recomp_test.c'),*objects,'-lm','-o',str(exe)],env=env,check=True)
    for mode in ['pipe','test','offline']:
        folder=tmp/mode;folder.mkdir()
        e=dict(env)
        for key in ['RL_SESSION','RL_ACH_TEST','RL_ACH_TEST_LOG']:e.pop(key,None)
        if mode=='test':e.update(RL_ACH_TEST=str(root/'achievements/recomp-draft.json'),RL_ACH_TEST_LOG=str(folder/'sdk.log'))
        result=subprocess.run([exe,folder,mode],env=e,capture_output=True,timeout=25)
        assert result.returncode==0,(mode,result.stdout.decode(errors='replace'),result.stderr.decode(errors='replace'))
        if mode=='test':
            log=(folder/'sdk.log').read_text(encoding='utf-8')
            assert 'PROBLEM' not in log,log
            assert 'from event' in log and 'Unlock Rondo: Arena' in log
        print(mode+': '+result.stdout.decode().strip())
    reconnect=tmp/'reconnect.exe'
    subprocess.run([pc_build.GCC,'-std=gnu11','-O1','-I',str(root/'third_party/recomp-achievements/sdk/include'),str(root/'tests/recomp_sdk_reconnect.c'),*objects,'-lm','-o',str(reconnect)],env=env,check=True)
    result=subprocess.run([reconnect],env=env,capture_output=True,timeout=25)
    assert result.returncode==0,result.stdout.decode(errors='replace')+result.stderr.decode(errors='replace')
    print('SDK reconnect: '+result.stdout.decode().strip())
    manifest=json.loads((root/'recomplauncher.json').read_text(encoding='utf-8'))
    assert all(x['id']!='achievement_test' and x.get('group')!='Testing' for x in manifest['settings'])
    assert all('achievement_test' not in x.get('ensure',{}) for x in manifest['config'])
    draft=json.loads((root/'achievements/recomp-draft.json').read_text(encoding='utf-8'))
    assert manifest['start']['program']==manifest['prepare']['program']==['Paprium.exe']
    assert '--frontend' in manifest['start']['args'] and '--play' not in manifest['start']['args']
    assert '--prepare-content' in manifest['prepare']['args']
    assert manifest['prepare']['keeps_copy'] is True
    assert '--frontend-select-rom={input:game}' in manifest['prepare']['args']
    assert not any(a=='{input:game}' for a in manifest['prepare']['args'])
    assert len(draft['achievements'])==51 and len({a['id'] for a in draft['achievements']})==51
    assert all(p.startswith('{data}/') for p in manifest['saves']+manifest['prepare']['done'])
    assert all(a['points'] in [5,10,25,50] for a in draft['achievements'])
print('PASS: SDK integration and manifest consistency; 51 stable IDs and no retired testing settings.')
