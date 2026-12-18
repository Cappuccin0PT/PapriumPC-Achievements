# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import subprocess
import sys

here = Path(__file__).resolve().parent
repo = here.parents[1]
sys.path.insert(0, str(here.parent / 'pc'))
import pc_build as pc

out = repo / 'out/linux'
fw = repo.parent / 'paprium-pocket-reference/firmware'
jobs = pc.firmware_jobs(str(fw), str(out / 'fw'), '-O1')
jobs.append((pc.HERE + '/pc_boot_image.c', str(out / 'boot.o'), *jobs[0][2:]))
objects = pc.compile_jobs(jobs, 4)
subprocess.run([pc.GCC, *objects, here / 'fiber.c', '-lm', '-o', out / 'pc_boot_image'], check=True)

if len(sys.argv) > 1:
    rom = Path(sys.argv[1]).resolve()
    tools = repo / 'out/beta82-online-preview/PapriumPC-Achievements/tools/builder/tools'
    import hashlib, json
    rules = tools / 'rules.json'
    if hashlib.sha256(rom.read_bytes()).hexdigest() != json.loads(rules.read_text())['rom_sha256']:
        sys.exit('Unsupported ROM')
    subprocess.run([out/'pc_boot_image', rom, out/'boot.json'], check=True)
    subprocess.run([sys.executable, '-IB', tools/'translator/pl_translate.py',
                    '--rules', rules, '--rom', rom, '--boot', out/'boot.json', '--out', out], check=True)

if (out/'gen/pt_game_build.h').exists():
    generated = pc.generated_jobs(str(out/'gen'), str(out/'code'), '-O0', ['-fPIC'])
    code = pc.compile_jobs(generated, 2)
    subprocess.run([pc.GCC, '-shared', *code, '-o', out/'pc_game.so'], check=True)
    cores = {name: str(repo.parent/'Paprium_PC_0.1.0/source/sound_cores'/name)
             for name in pc.SOUND_CORE_PINS}
    names = ('pc_clock','pc_vdp','pc_bus','pc_io','pc_z80','pc_scum',
             'pc_wide','pc_save','pc_recomp','pc_achievements','pc_achievements_game','pc_addons','pc_brain','pc_rv32') + pc.SOUND_Z + pc.RENDERER
    jobs = pc.machine_jobs(str(out/'machine'), '-O2', names, pc.sound_core_flags(cores)+['-ffunction-sections'])
    jobs += pc.sound_core_jobs(cores, str(out/'cores'), '-O2')
    jobs += pc.runtime_jobs(str(out/'rt'), '-O2')
    native = pc.compile_jobs(jobs, 4)
    sdl = subprocess.check_output(['pkg-config','--cflags','--libs','sdl3','pangocairo','libturbojpeg'], text=True).split()
    subprocess.run([pc.GCC, '-O2', '-DPT_PC_BUILD', '-I',pc.RUNTIME,'-I',pc.HERE,
                    *sorted(here.glob('*.c')), *objects[:-1], *native, '-Wl,--gc-sections,--export-dynamic-symbol=pt_*',
                    '-L',out, '-Wl,-rpath,$ORIGIN', '-l:pc_game.so', *sdl, '-lcrypto', '-lm',
                    '-o',out/'Paprium'], check=True)
    ui = out / 'ui'
    if not ui.exists():
        ui.symlink_to('../beta82-online-preview/PapriumPC-Achievements/ui', target_is_directory=True)
    import shutil
    shutil.copyfile(here/'recomplauncher.json',out/'recomplauncher.json')
    if len(sys.argv)>1:
        (out/'rom.path').write_text(str(rom), encoding='utf8')
    firmware = out / 'little_man_firmware.bin'
    if not firmware.exists() and not firmware.is_symlink():
        firmware.symlink_to('../beta82-online-preview/PapriumPC-Achievements/little_man_firmware.bin')
