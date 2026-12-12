#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Check a portable release's actual manifest, entry points and file hashes.

Optional full schema validation: install fastjsonschema and pass --schema PATH,
using docs/recomplauncher.schema.json from elripalda/RecompLauncher.
No game files or player data are read by this check.
"""
import argparse, hashlib, json, zipfile
from pathlib import Path, PurePosixPath

p=argparse.ArgumentParser(description=__doc__)
p.add_argument('archive',type=Path)
p.add_argument('--schema',type=Path)
p.add_argument('--manifest',type=Path,help='Require the release to contain this exact manifest')
a=p.parse_args()
with zipfile.ZipFile(a.archive) as z:
    names={n for n in z.namelist() if not n.endswith('/')}
    candidates=[n for n in names if PurePosixPath(n).name=='recomplauncher.json']
    assert len(candidates)==1,'Expected one manifest beside the player'
    name=candidates[0];base=name[:-len('recomplauncher.json')]
    assert not base or base.count('/')==1,'Only one optional outer folder is supported'
    raw=z.read(name);manifest=json.loads(raw.decode('utf-8'))
    if a.manifest:assert raw==a.manifest.read_bytes(),'Release manifest differs from source'
    assert manifest['repo']=='Cappuccin0PT/PapriumPC-Achievements'
    for action in ['start','prepare']:
        for program in manifest[action]['program']:
            assert base+program in names,(action,'missing program',program)
    assert manifest['start']['program']==manifest['prepare']['program']
    assert '--frontend' in manifest['start']['args'] and '--play' not in manifest['start']['args'],'Play must open the native launcher menu'
    assert base+'tools/builder/Paprium.exe' in names,'Missing original preparation helper'
    assert not any(n.startswith(base+'builder/') for n in names),'Legacy builder path can be mistaken for the game'
    # RecompLauncher's normal executable discovery excludes tools directories.
    # Keep every auxiliary executable there; only our player belongs outside it.
    entries={n[len(base):] for n in names if n.lower().endswith('.exe') and not n.startswith(base+'tools/')}
    assert entries=={'Paprium.exe','pc_port.exe'},('Ambiguous normal-mode entry points',entries)
    assert manifest['start']['program']==['Paprium.exe'],'Both installation modes must use the branded entry point'
    assert all(value.startswith('{data}/') for value in manifest['saves']+manifest['prepare']['done'])
    for config in manifest['config']:
        assert all(place['path'].startswith('{data}/') for place in config['file'])
    for places in manifest['folders'].values():
        assert all(place['path']=='{data}' or place['path'].startswith('{data}/') for place in places)
    assert not any(n.startswith(base+'recompdata/') for n in names),'Runtime data must not ship'
    forbidden={'paprium.bin','pc_game.dll','paprium.sav','conquistas.dat','paprium_pc.cfg','frontend_ui.cfg'}
    assert not any(PurePosixPath(n).name.lower() in forbidden for n in names),'Game/player data in release'
    hashes=json.loads(z.read(base+'FILES_SHA256.json'))
    assert {base+n for n in hashes}|{base+'FILES_SHA256.json'}==names,'Missing/untracked release file'
    for path,want in hashes.items():
        assert hashlib.sha256(z.read(base+path)).hexdigest()==want,('Hash mismatch',path)
    if a.schema:
        import fastjsonschema
        fastjsonschema.validate(json.loads(a.schema.read_text(encoding='utf-8-sig')),manifest)
        print('PASS: full official RecompLauncher JSON schema')
    print('PASS: release entry points, manifest paths, no bundled player data, and all file hashes')
