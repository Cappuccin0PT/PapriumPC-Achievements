# PapriumPC-Achievements

<a href="https://recomplauncher.com/game/papriumpc-achievements"><picture><source media="(prefers-color-scheme: dark)" srcset="https://recomplauncher.com/assets/press/launcher/badge-light.svg"><img alt="Get it on RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="48"></picture></a>

**Development source: BETA 9.2.1 Windows preview and a native Linux prototype.**
The Windows launcher defaults to borderless mode. Press **F11** to switch between borderless and windowed mode. Your choice is saved.

On Windows, enable **Options > Sound > VU meter and track title** for a 13-band pixel art display in the lower left. It is off by default.

**Online multiplayer is experimental.** Use the same Windows build on both PCs.
See [Linux setup and limitations](docs/LINUX.md) and [experimental Windows online](docs/ONLINE.md).

[Português](README.pt-PT.md) · [Credits and copyright](CREDITS.md) · [GPL-3.0-or-later](LICENSE) · [Build guide](docs/BUILD.md)

An unofficial launcher and achievement extension of
[Paprium on PC by Marsupial Solutions LLC](https://github.com/thekoalakoa/paprium-pc).
The project name remains **PapriumPC-Achievements**; BETA 9.2.1 remains the Windows development version. Linux does not have a separate release version yet.

The temporary **Teleports** menu, prepared final trials and **Assisted achievement test** setting have been removed from the application and source. Old `achievement_test=on` preferences are ignored. They cannot activate a test profile or automatic health/pills/lives cheats.

Existing normal saves and local achievement records keep their paths and format. Old `achievement-test/` folders are left untouched and are not merged into normal progress. The 51 achievement IDs and icons are unchanged. The project author reports that the achievement set has been accepted following testing.

## Quick start

1. Download the complete Windows x64 ZIP from [Releases](https://github.com/Cappuccin0PT/PapriumPC-Achievements/releases), then extract it.
2. Open `Paprium.exe` and select your own supported Paprium ROM (`.bin`, `.md`, `.gen` or `.smd`). It does not need to be in the program folder.
3. Press Play. **F10** opens Continue, Options, Achievements, About and Exit in the same window.
4. RecompLauncher normal installation and Easy Setup use this same launcher. The locally retained ROM/build cache is reused after updates.

The downloadable release is for native Windows. The source also contains an experimental native Linux x86-64 port using SDL3, with Vulkan presentation by default and OpenGL/software alternatives. It shares the 51 achievement rules, cartridge saves and firmware with Windows; it does not use Wine or Proton.

Linux currently needs the full developer workspace and locally prepared resources. It is not a standalone installer or a validated RecompLauncher Easy Setup package. See [the Linux development guide](docs/LINUX.md). Steam Deck, Linux online play and a complete Linux campaign remain unvalidated.

## Achievements and settings

- 51 achievements covering bosses, routes, difficulties, secrets, recruitment and challenges.
- Icon gallery, persistent local progress, queued notices and optional local unlock audio.
- PT/EN interface and persistent preferences.
- A 60-second silent gameplay preview behind the Play menu.
- Black side margins, optional side artwork and built-in picture filters.
- RecompLauncher SDK events with stable IDs. Normal sessions use the SDK's standard eligibility rules. Earlier unlocks and loaded saves retain their SDK handling; cheats, scripted input and forced stages remain excluded/Casual.

The original port's manual cheat options remain available, but using them blocks normal achievement awards. The retired assisted-test exception is gone.

**Experimental 16:9 remains Off by default.** Enable it under F10 → Options → Video. Some scenes fall back to 4:3 and scene-specific sprite/map defects are still possible. Use 4:3 for the original presentation. This release does not change rendering or game mechanics.

Windows uses `recompdata` beside Paprium.exe by default. An empty installation imports the previous local profile automatically. Back up this folder before replacing the installation. Linux normally uses `~/.local/share/Cappuccin0PT/PapriumPC-Achievements/`. Both support `--frontend-data` and `RECOMPLAUNCHER_DATA`. See [integration details](docs/RECOMPLAUNCHER.md), [English unlock guide](ACHIEVEMENTS_GUIDE_EN.txt) and [Portuguese guide](GUIA_CONQUISTAS_PT.txt).

## Authors and attribution

**Made by Marsupial Solutions LLC: bJam, Freya, Isa, Spec and Koalakoa.**

**Copyright (C) 2026 Marsupial Solutions LLC. GPL-3.0-or-later.**

**Launcher, local achievements and native Linux adaptation by [Cappuccin0PT](https://github.com/Cappuccin0PT).**

The original PC port, translator, runtime and console/cartridge implementation are credited to the original team.
This extension is based on upstream commit
[`a0257fcc60a8bf275692d76202a92a419dee164f`](https://github.com/thekoalakoa/paprium-pc/commit/a0257fcc60a8bf275692d76202a92a419dee164f).
The original Git history, licence and third-party notices are preserved.
The original README is retained in [UPSTREAM_README.md](UPSTREAM_README.md).

Paprium, its ROM, name, logo, characters and game artwork belong to their respective owners, including WaterMelon.
They are not relicensed under this repository's GPL. This is an unofficial extension and claims no endorsement.

## Build, licence and development

Corresponding source and dependencies are included in each release's `source.zip` and original builder source directory. No ROM, generated game DLL, player save or personal achievement profile is bundled. Keep `pc_port.exe` under its original filename because locally generated game DLLs import that module name.

Source checks cover persistence, the 51 rules, SDK delivery, menus and audio. They do not establish complete gameplay correctness. [Historical ALPHA testing notes](docs/TESTING.md) are retained as development history; removed features described there are not available in BETA 8.0.

See [Build](docs/BUILD.md), [Third-party notices](THIRD_PARTY.md) and [Upstream README](UPSTREAM_README.md). Report bugs with the version, mode, difficulty, stage and expected achievement; do not attach ROMs or personal saves.
