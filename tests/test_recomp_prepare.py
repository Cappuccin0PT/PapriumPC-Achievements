#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Optional Windows integration checks against the real player and original builder.

python tests/test_recomp_prepare.py --package <portable-folder> --rom <your-ROM>
All game content and data are created in a temporary private installation, never
in the supplied package or the player's ordinary data folders. No ROM is bundled.
This verifies setup behavior, not achievement detectors or a live launcher account.
"""
from pathlib import Path
import argparse, hashlib, json, os, shutil, subprocess, tempfile, time

p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--package',type=Path,required=True)
p.add_argument('--rom',type=Path,required=True)
p.add_argument('--report',type=Path)
a=p.parse_args()
assert os.name=='nt','These are Windows-native checks; Proton/Linux are untested'
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
results={}
with tempfile.TemporaryDirectory(prefix='paprium-rl-') as scratch:
    tmp=Path(scratch);package=tmp/'game';package.mkdir()
    for name in ['Paprium.exe','pc_port.exe','SDL2.dll','little_man_firmware.bin','gamecontrollerdb.txt']:
        shutil.copy2(a.package/name,package/name)
    shutil.copytree(a.package/'tools/builder',package/'tools/builder')
    data=package/'recompdata';data.mkdir();work=data/'cache/Paprium PC'
    exe=package/'Paprium.exe'
    env=dict(os.environ,RECOMPLAUNCHER='1',RECOMPLAUNCHER_DATA=str(data),SDL_AUDIODRIVER='dummy')
    for key in ['RL_SESSION','RL_ACH_TEST','RL_ACH_TEST_LOG']:env.pop(key,None)
    def run(name,args,code=0,e=env):
        r=subprocess.run([exe,*map(str,args)],env=e,cwd=tmp,capture_output=True,timeout=100)
        log=(r.stdout+r.stderr).decode('utf-8',errors='strict')
        assert r.returncode==code,(name,r.returncode,log[-2000:])
        results[name]=True;print('PASS: '+name,flush=True);return log
    def prepare(name,extra=(),code=0):return run(name,['--prepare-content',*extra],code)
    own_rom=tmp/'my copy.bin';shutil.copy2(a.rom,own_rom)
    log=prepare('first_setup',['--frontend-select-rom='+str(own_rom)])
    assert 'progress 1 Ready to play' in log and 'FRONTEND READY' not in log
    rom_hash=sha(work/'paprium.bin');dll_hash=sha(work/'pc_game.dll')
    record=work/'build_record.txt';record_text=record.read_text(encoding='utf-8')
    original_times={name:(work/name).stat().st_mtime_ns for name in ['paprium.bin','pc_game.dll','build_record.txt']}
    # Mimic the player removing the external copy after installation.
    own_rom.unlink()
    assert 'progress 1 Already built' in prepare('update_without_external_copy')
    assert original_times=={name:(work/name).stat().st_mtime_ns for name in original_times}
    (data/'cache/prepared-alpha-7-rl1.txt').unlink()
    assert 'progress 1 Already built' in prepare('missing_completion_marker')
    (work/'pc_game.dll').unlink()
    assert 'progress 1 Ready to play' in prepare('rebuild_missing_DLL_from_kept_copy')
    assert sha(work/'pc_game.dll')==dll_hash and sha(work/'paprium.bin')==rom_hash
    # A new content recipe must be checked by the existing original builder.
    record.write_text(record_text.replace('build_id=','build_id=obsolete-'),encoding='utf-8')
    assert 'progress 1 Ready to play' in prepare('changed_recipe_rebuilds')
    assert record.read_text(encoding='utf-8')==record_text
    # Cancel an actual build, without relying on finally/lock cleanup in the victim.
    (work/'pc_game.dll').unlink()
    with (tmp/'cancel.log').open('wb') as log:
        child=subprocess.Popen([exe,'--prepare-content'],env=env,cwd=tmp,stdout=log,stderr=log)
        try:
            deadline=time.monotonic()+15
            while not (work/'build.tmp').exists() and child.poll() is None and time.monotonic()<deadline:time.sleep(.01)
            assert child.poll() is None and (work/'build.tmp').exists(),'No active build to cancel'
        finally:
            if child.poll() is None:child.kill()
            child.wait(timeout=10)
    time.sleep(.25)
    assert 'progress 1 Ready to play' in prepare('retry_after_cancelled_process')
    assert not (work/'build.tmp').exists() and sha(work/'pc_game.dll')==dll_hash
    assert not (work/'launcher.lock').exists()
    (data/'paprium_pc.cfg').write_text('save=paprium.sav\nmenu_bar=off\nfilter=sharp\nvsync=off\nsound=off\n',encoding='utf-8')
    profile=data/'conquistas.dat'
    profile.write_bytes(b'PAPRIUM_LOCAL_ACHIEVEMENTS 1\nboss_01 1 1\n')
    profile_hash=sha(profile)
    keys=data/'keys.txt';keys.write_text('20 down F10\n21 up F10\n50 down Return\n51 up Return\n')
    log=run('direct_Play_and_F10',['--play','--hidden-window','--key-script',keys,'--frames','100','--no-logs','--test-save-change','5'])
    assert 'FRONTEND PLAY/CONTINUE' in log and sha(profile)==profile_hash
    handles={line.split('window=')[1].split()[0] for line in log.splitlines() if line.startswith('FRONTEND ') and 'window=' in line}
    assert len(handles)==1,'Play and F10 must use one native window'
    assert (data/'paprium.sav').exists() and (data/'session.log').exists()
    # Both automatic/normal launches and the Easy Setup manifest open our menu.
    # An explicit --play remains available to callers that want direct gameplay.
    menu_keys=data/'menu-keys.txt'
    menu_keys.write_text('10 down Up\n11 up Up\n20 down Return\n21 up Return\n')
    for mode,args in [('environment_data_menu',[]),('explicit_data_menu',['--frontend-data',data])]:
        log=run(mode,[*args,'--frontend','--hidden-window','--key-script',menu_keys,'--no-logs'])
        assert 'entry=menu' in log and 'FRONTEND PLAY/CONTINUE' not in log
        assert sha(profile)==profile_hash
    # An explicitly selected wrong copy must be refused even with a valid cache.
    bad=tmp/'wrong.bin';bad.write_bytes(b'Not a game ROM')
    assert 'wrong-input game' in prepare('wrong_copy_refused',['--frontend-select-rom='+str(bad)],2)
    assert sha(work/'paprium.bin')==rom_hash and sha(profile)==profile_hash
    assert 'Already built' in prepare('valid_cache_survives_refusal')
    missing=tmp/'empty';missing.mkdir()
    assert 'wrong-input game' in prepare('no_copy_available',['--frontend-data',missing],2)
    blocked=tmp/'blocked';blocked.write_bytes(b'A file cannot be used as a data directory')
    prepare('unwritable_data_fails_closed',['--frontend-data',blocked,'--frontend-select-rom='+str(a.rom.resolve())],2)
    assert not (package/'tools/builder/my_copy').exists(),'No fallback outside the selected data folder'
    # Exactly zero command-line arguments, with isolated normal per-user storage.
    appdata=tmp/'local';appdata.mkdir();standalone=dict(env,LOCALAPPDATA=str(appdata),SDL_VIDEODRIVER='dummy')
    for key in ['RECOMPLAUNCHER','RECOMPLAUNCHER_DATA']:standalone.pop(key,None)
    with (tmp/'standalone.log').open('wb') as log:
        child=subprocess.Popen([exe],env=standalone,cwd=tmp,stdout=log,stderr=log)
        try:
            default_config=appdata/'Paprium PC Local/paprium_pc.cfg'
            deadline=time.monotonic()+5
            while not default_config.exists() and child.poll() is None and time.monotonic()<deadline:time.sleep(.02)
            assert child.poll() is None and default_config.exists(),'No-argument standalone startup failed'
            time.sleep(.25);assert child.poll() is None
        finally:
            if child.poll() is None:child.terminate()
            child.wait(timeout=10)
    results['no_argument_standalone_start']=True;print('PASS: no_argument_standalone_start',flush=True)
    assert not any((package/name).exists() for name in ['paprium.sav','conquistas.dat','paprium_pc.cfg'])
    assert sha(profile)==profile_hash
    results.update(existing_progress_unchanged=True,external_copy_not_required_after_setup=True,live_campaign_validated=False,actual_RecompLauncher_UI_tested=False,Proton_tested=False)
if a.report:a.report.write_text(json.dumps(results,indent=2)+'\n',encoding='utf-8')
print('PASS: isolated native setup checks; live achievement campaign and launcher UI remain untested.')
