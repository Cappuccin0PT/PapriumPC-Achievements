# Build BETA 8.0

This is the published Windows package's build guide. The development tree also
contains BETA 8.2 Windows online work and a [native Linux prototype](LINUX.md).
Build development checks into a separate output directory to preserve an
existing player/package. Updating the source does not publish a binary release.

This builds the native Windows launcher/player, not a ROM or translated game DLL.
Keep `pc_port.exe` as the executable filename: generated game DLLs import runtime symbols from that name.

## Dependencies

- 64-bit Windows, Git, Python 3 and MSYS2 MinGW-w64 GCC on PATH.
- SDL2 **2.30.9** MinGW development package, including `x86_64-w64-mingw32/include`, `lib` and `bin`.
- The `firmware/` tree from [paprium-pocket v0.3.0](https://github.com/thekoalakoa/paprium-pocket/tree/v0.3.0)
  (commit `61867b0e`).
- The original PC 0.1.0 package's `source/sound_cores` directory. Its pinned z80/fm/psg source hashes
  and licence files are verified by `targets/pc/pc_build.py`.
- The complete [original PC 0.1.0 package](https://github.com/thekoalakoa/paprium-pc/releases/tag/v0.1.0)
  for its local ROM preparation tools, licence notices and optional Little-Man firmware.

Store local downloads/checkouts under ignored `deps/` or outside this repository.
Never put a ROM, generated `pc_game.dll`, save or personal configuration in the Git source tree.

## Compile

From the repository root in PowerShell, with the dependencies arranged as below:

```powershell
python tools/build_local_launcher.py `
  --firmware deps/paprium-pocket/firmware `
  --sdl-dir deps/SDL2-2.30.9 `
  --sound-cores deps/Paprium_PC_0.1.0/source/sound_cores `
  --out out/player --icon path/to/paprium.ico
```

The output includes `Paprium.exe`, the internal `pc_port.exe`, and `SDL2.dll`.
Use `tools/make_exe_icon.ps1 -Image path/to/image.jpg -Out path/to/paprium.ico` to convert a supplied image.
The optional ICO is embedded in Paprium.exe and included as a branding input in the source archive.
This is the modified launcher/player only; the original builder's companion files are also needed for ROM preparation.

## Arrange a local runnable folder

Copy the **contents** of the complete original package into `out/player/tools/builder/`.
Keep the original builder files and notices intact. Copy `gamecontrollerdb.txt`, `little_man_firmware.bin`
and the original `licences/` directory from that package beside the modified `out/player/pc_port.exe`.
Also retain the original `NOTICES.txt` and these modified-project credit/licence/readme files in a distribution.
Optional UI media goes in `out/player/ui/`; see [assets/README.md](../assets/README.md).

Run **`out/player/Paprium.exe`**, not `tools/builder/pc_port.exe` or `tools/builder/Paprium.exe`.
On first launch choose your own Paprium ROM. The modified frontend runs the original preparation worker
with `--headless --no-play`; it does not open a second game window.

User files go under `%LOCALAPPDATA%\Paprium PC Local`. The ROM and generated DLL remain on the player's PC.
The modified launcher uses a separate nested cache for the builder. Do not publish that cache or user data.

When distributing a modified executable, preserve the original notices and supply its matching GPL source,
including required firmware/dependency sources/notices. The `beta-8.0` Git tag identifies this compatible release.
Game media and third-party audio do not inherit the source-code licence.

## Source tests

```powershell
python tools/check_public_source.py
python tools/test_source.py
```

These tests use synthetic inputs and do not require a ROM or user data. They do **not** validate achievement
conditions in real gameplay. See [TESTING.md](TESTING.md).

## Public portable release

The pinned RecompAchievements SDK is included in `third_party/recomp-achievements` and built automatically.
See [RecompLauncher integration](RECOMPLAUNCHER.md) for managed data, preparation, menu startup and draft list status.
After building and testing, stage/commit the source so `git ls-files` contains every source file, then:

```powershell
python tools/package_release.py --build out/player --original ../Paprium_PC_0.1.0 --firmware ../paprium-pocket/firmware --sdl ../SDL2-2.30.9 --out out/release/PapriumPC-Achievements --icon path/to/paprium.ico --menu-media path/to/ui
```

The output directory must be new. The package includes corresponding source and original software notices.
Only logo.png, background.jpg and the 180 silent demo frames from --menu-media are copied, alongside symbolic badges.
The supplied artwork, executable icon and gameplay preview retain their respective owners' rights.
No ROM, translated game DLL, private progress, sprite portrait pack or third-party notification audio is packaged.

The packager runs `tools/check_recomp_release.py` on the actual ZIP to check the
entry points, manifest paths, matching source manifest and all packaged file hashes.
For full schema validation, install `fastjsonschema`, download the current official
`docs/recomplauncher.schema.json`, and run:

```powershell
python tools/check_recomp_release.py out/release/PapriumPC-Achievements-BETA-8.0-Windows-x64.zip --manifest recomplauncher.json --schema path/to/recomplauncher.schema.json
```

Optional integration checks use your own ROM and a temporary private installation:

```powershell
python tests/test_recomp_prepare.py --package out/release/PapriumPC-Achievements --rom path/to/your/paprium.bin
```

These check setup, update reuse, rebuilding and cancellation recovery, not live
achievement rules or the RecompLauncher application UI. Only native Windows is tested.
