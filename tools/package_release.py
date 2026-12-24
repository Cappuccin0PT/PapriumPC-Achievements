#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Package the public Windows release. No ROM, generated game code or player data.

Run the build and tools/test_source.py first. Requires original 0.1.0 package,
paprium-pocket firmware tree and SDL2 development package as in docs/BUILD.md.
Tracked source (including staged additions) is included in source.zip.
"""
from pathlib import Path
import argparse,hashlib,json,re,shutil,struct,subprocess,sys,zipfile
p=argparse.ArgumentParser(description=__doc__)
for arg in ['build','original','firmware','sdl','out']:p.add_argument('--'+arg,required=True,type=Path)
p.add_argument('--menu-media',type=Path,help='Approved logo.png, background.jpg, optional side-overlay.png and up to 900 contiguous silent preview JPEG frames')
p.add_argument('--icon',type=Path,help='Original .ico used to build Paprium.exe; included as a branding build input in source.zip')
p.add_argument('--label',help='Archive label, for example BETA-8.1-ONLINE-PREVIEW')
p.add_argument('--include-untracked',action='store_true',help='Local previews: include non-ignored new source files as well as tracked files')
a=p.parse_args();root=Path(__file__).resolve().parents[1]
version=(root/'VERSION.txt').read_text(encoding='utf-8').strip()
label=a.label or '-'.join(version.split()[:2])
assert re.fullmatch(r'[A-Za-z0-9._-]+',label),'Unsafe archive label'
subprocess.run([sys.executable,root/'tools/check_public_source.py']+(['--include-untracked'] if a.include_untracked else []),check=True,cwd=root)
dest=a.out.resolve();dest.mkdir(parents=True,exist_ok=False)
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def write(p,s):p.write_text(s,encoding='utf-8',newline='\n')
shutil.copy2(a.build/'ship/pc_port.exe',dest/'pc_port.exe')
shutil.copy2(a.build/'Paprium.exe',dest/'Paprium.exe')
shutil.copy2(a.build/'SDL2.dll',dest/'SDL2.dll')
for name in ['gamecontrollerdb.txt','little_man_firmware.bin']:shutil.copy2(a.original/name,dest/name)
shutil.copytree(a.original,dest/'tools/builder')
shutil.copytree(a.original/'licences',dest/'licences')
shutil.copy2(a.original/'NOTICES.txt',dest/'ORIGINAL_NOTICES.txt')
for name in ['LICENSE','CREDITS.md','THIRD_PARTY.md','README.md','README.pt-PT.md','CHANGELOG.md','VERSION.txt','recomplauncher.json','ACHIEVEMENTS_GUIDE_EN.txt','GUIA_CONQUISTAS_PT.txt','ACHIEVEMENTS_MAPPING.txt']:
    shutil.copy2(root/name,dest/name)
shutil.copytree(root/'docs',dest/'docs')
shutil.copy2(root/'achievements/recomp-draft.json',dest/'recomp-achievements-draft.json')
subprocess.run([sys.executable,root/'achievements/build_icons.py'],check=True,cwd=root)
subprocess.run(['powershell','-NoProfile','-File',root/'achievements/render_icons.ps1'],check=True,cwd=root)
for state in ['locked','unlocked']:
    shutil.copytree(root/'achievements/icons/png256'/state,dest/'ui/icons'/state)
media_note='No menu media was supplied. Optional local ui files are supported; see source assets/README.md.'
if a.menu_media:
    preview=sorted((a.menu_media/'demo').glob('frame_*.jpg'))
    assert 1<=len(preview)<=900,'Expected 1..900 contiguous preview frames'
    assert [f.name for f in preview]==[f'frame_{i:04d}.jpg' for i in range(1,len(preview)+1)],'Preview frame numbering has gaps'
    selected=['logo.png','background.jpg',*[f'demo/{f.name}' for f in preview]]
    if (a.menu_media/'side-overlay.png').is_file():
        selected.append('side-overlay.png')
    for name in selected:
        source=a.menu_media/name
        assert source.is_file(),('Missing menu media',name)
        target=dest/'ui'/name;target.parent.mkdir(parents=True,exist_ok=True)
        shutil.copy2(source,target)
    media_note='Approved Paprium logo, background and silent gameplay preview are included.\nTheir rights remain with their respective owners, including WaterMelon.\nThese media are not relicensed under GPL or the CC0 badge dedication.\nNo sprite portrait pack, side artwork or Xbox notification audio is included.'
    if 'side-overlay.png' in selected:
        media_note=media_note.replace('No sprite portrait pack, side artwork or Xbox notification audio is included.',
                                     'Optional side artwork included. No sprite portrait pack or Xbox notification audio is included.')
write(dest/'ui/README.txt','Original symbolic badge geometry: CC0-1.0.\n'+media_note+'\n')
vendor=root/'third_party/recomp-achievements'
for src,name in [(vendor/'LICENSE','RECOMP_ACHIEVEMENTS_LICENSE.txt'),(vendor/'sdk/third_party/rcheevos/LICENSE','RCHEEVOS_LICENSE.txt'),(vendor/'sdk/third_party/cjson/LICENSE','CJSON_LICENSE.txt')]:shutil.copy2(src,dest/'licences'/name)
shutil.copy2(root/'third_party/miniupnpc/LICENSE',dest/'licences/MINIUPNPC_LICENSE.txt')
write(dest/'NOTICES.txt','''PapriumPC-Achievements — RELEASE_VERSION

Made by Marsupial Solutions LLC: bJam, Freya, Isa, Spec and Koalakoa.
Copyright (C) 2026 Marsupial Solutions LLC. GPL-3.0-or-later.
Launcher, achievements and experimental online/NAT integration by Cappuccin0PT.

Unofficial derivative. No original-author endorsement is claimed.
Paprium and its game content belong to their respective owners, including WaterMelon.
No ROM, translated game DLL, save or player progress is bundled.
The original builder, tools and notices are preserved under tools/builder/ and licences/.
RecompAchievements SDK by Ripalda: see licences/RECOMP_ACHIEVEMENTS_LICENSE.txt.
Used in this game-specific GPL port under its section 2 open-source-game grant.
rcheevos and cJSON retain their MIT licences. Original symbolic badges: CC0-1.0.
MiniUPnPc 2.3.5 by Thomas Bernard is linked statically under BSD-3-Clause.
See licences/MINIUPNPC_LICENSE.txt and the pinned source in source.zip.

Automatic UPnP requests only temporary TCP mappings on the default gateway.
Discord sharing copies a message only; it does not send DMs or use a Discord SDK.
Online sessions have separate saves and no achievement awards in this preview.

BETA 8.0 retires the temporary teleports and assisted achievement-test mode.
The 51 achievement IDs, normal saves and author credits are preserved.
Normal sessions use SDK eligibility; cheats/debug sessions remain excluded/Casual.
See docs/RECOMPLAUNCHER.md for integration details.

Start Paprium.exe: normal installation and Easy Setup open the native launcher menu.
pc_port.exe is the internal runtime and must keep its filename.
Keep the complete folder and the executable filename. Supply your own supported ROM.
'''.replace('RELEASE_VERSION',version)+ '\n'+media_note+'\n')
source_args=['git','ls-files','-z']+(['--cached','--others','--exclude-standard'] if a.include_untracked else [])
files=sorted(set(filter(None,subprocess.check_output(source_args,cwd=root).decode('utf-8').split('\0'))))
with zipfile.ZipFile(dest/'source.zip','w',zipfile.ZIP_DEFLATED,compresslevel=7) as z:
    if a.icon:z.write(a.icon,'branding/paprium.ico')
    z.writestr('BUILD_SOURCE.txt','''Corresponding source for PapriumPC-Achievements RELEASE_VERSION.
pc-source/: modified GPL port, SDK and documentation.
firmware/: original paprium-pocket v0.3.0 firmware sources and licence notices.
sdl-dev/: SDL2 2.30.9 Windows x64 headers/libraries and notices.
Sound cores and TinyCC sources are in ../tools/builder/source/ with their licences.

Extract source.zip to source/ beside tools/. Install Python 3 and MSYS2 MinGW-w64 GCC.
From source/:
  python pc-source/tools/build_local_launcher.py --firmware firmware --sdl-dir sdl-dev --sound-cores ../tools/builder/source/sound_cores --out rebuilt --icon branding/paprium.ico
Source-only tests:
  python pc-source/tools/test_source.py
No game data is needed for either. Developer checks do not replace gameplay verification.
Build compiler: GCC 16.2.0 MSYS2 Rev7. SDL2 2.30.9.
'''.replace('RELEASE_VERSION',version))
    for f in filter(None,files):z.write(root/f,'pc-source/'+f)
    # Firmware tree is tracked source, not a local build/cache folder.
    fwrepo=a.firmware.resolve().parent
    fwfiles=subprocess.check_output(['git','ls-files','-z','firmware'],cwd=fwrepo).decode().split('\0')
    for f in filter(None,fwfiles):z.write(fwrepo/f,f)
    for folder in ['include','lib','bin']:
        for f in (a.sdl/'x86_64-w64-mingw32'/folder).rglob('*'):
            if f.is_file():z.write(f,'sdl-dev/'+f.relative_to(a.sdl).as_posix())
    for name in ['LICENSE.txt','CREDITS.txt','README-SDL.txt']:z.write(a.sdl/name,'sdl-dev/'+name)
pe=(dest/'pc_port.exe').read_bytes();off=struct.unpack_from('<I',pe,0x3c)[0]
assert struct.unpack_from('<H',pe,off+24+68)[0]==2,'Must be a GUI executable'
for f in dest.rglob('*'):
    if not f.is_file():continue
    assert f.name.lower() not in ['paprium.bin','pc_game.dll','conquistas.dat','paprium.sav','frontend_ui.cfg','paprium_pc.cfg'],f
    assert not (f.suffix.lower() in ['.mp3','.mp4','.wav','.jpeg']),f
    if f.suffix.lower() in ['.png','.jpg']:
        rel=f.relative_to(dest).as_posix()
        assert rel.startswith('ui/icons/') or (a.menu_media and rel in {'ui/'+name for name in selected}),f
manifest={f.relative_to(dest).as_posix():sha(f) for f in dest.rglob('*') if f.is_file()}
write(dest/'FILES_SHA256.json',json.dumps(manifest,indent=2)+'\n')
archive=dest.parent/('PapriumPC-Achievements-'+label+'-Windows-x64.zip')
assert not archive.exists(),archive
with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED,compresslevel=7) as z:
    for f in dest.rglob('*'):
        if f.is_file():z.write(f,dest.name+'/'+f.relative_to(dest).as_posix())
with zipfile.ZipFile(archive) as z:assert z.testzip() is None
subprocess.run([sys.executable,root/'tools/check_recomp_release.py',archive,'--manifest',root/'recomplauncher.json'],check=True)
write(archive.parent/'SHA256SUMS',sha(archive)+'  '+archive.name+'\n')
print('Created',archive,'bytes',archive.stat().st_size,'SHA256',sha(archive))
