# PapriumPC-Achievements

<a href="https://recomplauncher.com/game/papriumpc-achievements"><picture><source media="(prefers-color-scheme: dark)" srcset="https://recomplauncher.com/assets/press/launcher/badge-light.svg"><img alt="Get it on RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="48"></picture></a>

**Version: ALPHA 7.9 — experimental, unfinished.**

> **Achievements have not yet been validated through real gameplay.**
> They may fail to unlock or unlock incorrectly. Automated code tests do **not**
> establish that the achievements work during a real campaign.

[Português](README.pt-PT.md) · [Credits and copyright](CREDITS.md) · [GPL-3.0-or-later](LICENSE) · [Build guide](docs/BUILD.md)

An unofficial Windows launcher and local-achievement extension of
[Paprium on PC by Marsupial Solutions LLC](https://github.com/thekoalakoa/paprium-pc).
The project name is **PapriumPC-Achievements**. **ALPHA 7.9 is the version**, not the project name.

ALPHA 7.9 changes the assisted **Bion Mart boss teleport** to land directly inside the final arena, after its map and resources have loaded and a live boss has spawned. Earlier approach waves are skipped in this isolated QA shortcut; the final fight and successful results are still required. It also clears the intro-only actor projection that QA previously left active. That projection displaced sprites as the player walked forward; the normal intro exit would have cleared it. The repair applies to all Mart QA destinations. This is not a general widescreen repair.

ALPHA 7.8 adds **F10 → Teleports → Final trials** in the isolated assisted profile: Rondo, Royale A and Funiculus. These explicitly simulate earlier prerequisites/history; you still play the Solarium final segment. Hard is the minimum difficulty for these trials. Rondo prepares only the QA copy of throne/mission records and clears its Arena flag; the game must compute the ending and unlock Arena. Route trials seed only the observer's earlier path. Use your personal RecompLauncher draft test; these trials are not proof of a complete route or natural prerequisite progression.

Rondo's detector also retains an observed winning Solarium context for the Arena commit after results. Existing saves do not grant retrospective awards.

The Bion Mart correction and Streets of Nostalgia / Forgotten Desert interiors remain available. In the isolated test profile, open F10 → Teleports → Secrets and select either area. Move after arrival; use a fresh in-game slot if its discovery was already saved. Bion Mart now waits for both scenery transitions and lands at the live boss arena.

The optional 16:9 renderer retains the map-based panorama. It reads the cartridge's complete foreground map for newly visible areas, preserves live foreground edits in the original viewport and projects world sprites into the wider view. The HUD stays centered. No game memory, collision, camera logic, spawns or achievement rules are modified by this renderer.

**Experimental 16:9 remains Off by default.** Enable it under F10 → Options → Video. The distant background is zoomed uniformly and cropped vertically to fill the view without stretching or reading unprepared side tiles. This changes its framing; it does not invent extra background art. Foreground geometry and world sprites retain their pixel scale. The view respects prepared scene bounds and black map padding. Narrow/fixed rooms, 256-pixel scenes, column-scroll effects and hardware-window scenes retain 4:3 automatically. Remaining scene-specific defects are possible; this is not a universal defect-free widescreen patch. See [Testing](docs/TESTING.md#alpha-76-map-based-panorama).

The ALPHA 7.5 achievement fixes and isolated QA teleports remain available. Normal saves and progress are preserved. All 51 achievement conditions still require live gameplay validation.

## Quick start

1. Download the portable Windows x64 ZIP from [Releases](https://github.com/Cappuccin0PT/PapriumPC-Achievements/releases) and extract the complete folder.
2. Open `Paprium.exe` and select your own supported Paprium ROM (`.bin`, `.md`, `.gen` or `.smd`). It does not need to be in the program folder.
3. Press Play; F10 opens Continue, Options and Achievements. In RecompLauncher, install normally or use Easy Setup: both open this launcher menu.

ALPHA 7.8 reuses the locally retained copy after updates, even if the external ROM is gone.
Native Windows only; Linux, Proton, Steam Deck and macOS have not been tested.
The project is listed on RecompLauncher; its 51-entry achievement list remains a test draft.
See the [integration standards report](docs/RECOMPLAUNCHER_REPORT.md).

Assisted QA is available under RecompLauncher game **Settings → Testing**. Enable your personal draft test first; the mode uses separate progress and health/pills/lives cheats. See [Testing](docs/TESTING.md#assisted-gameplay-qa-alpha-73).

## Authors and attribution

**Made by Marsupial Solutions LLC: bJam, Freya, Isa, Spec and Koalakoa.**

**Copyright (C) 2026 Marsupial Solutions LLC. GPL-3.0-or-later.**

**Launcher and local achievements by [Cappuccin0PT](https://github.com/Cappuccin0PT).**

The original PC port, translator, runtime and console/cartridge implementation are credited to the original team.
This extension is based on upstream commit
[`a0257fcc60a8bf275692d76202a92a419dee164f`](https://github.com/thekoalakoa/paprium-pc/commit/a0257fcc60a8bf275692d76202a92a419dee164f).
The original Git history, licence and third-party notices are preserved.
The original README is retained in [UPSTREAM_README.md](UPSTREAM_README.md).

Paprium, its ROM, name, logo, characters and game artwork belong to their respective owners, including WaterMelon.
They are not relicensed under this repository's GPL. This is an unofficial extension and claims no endorsement.

## ALPHA 7.8 features

- ROM selection and local preparation using the original builder.
- Launcher, gameplay and F10/Continue in the same native window.
- PT/EN interface with persistent preferences.
- 51 experimental local achievement definitions: bosses, routes, difficulties, secrets, recruitment and challenges.
- Icon gallery, local progress and queued unlock notices.
- Optional local unlock sound, mixed with game audio and respecting volume/mute.
- Black side margins and optional artwork under **Options → Video → Enable side overlay**.
- RecompLauncher Easy Setup, the integrated launcher menu, managed data and optional experimental SDK events.

The side artwork option does not add a grey TV frame or impose a CRT effect on the game.
Optional images and audio are local media files, not included in this source repository.

## Achievement status: not yet validated in real play

**All achievement conditions must be considered unverified in real play in ALPHA 7.8.**
Synthetic persistence/rule tests and targeted local UI/audio/pixel checks are development tools,
not evidence of a complete playthrough or a finished achievement set. Alternate boss scenes remain unmapped.
Routes, endings, difficulty cascades, Spinal, natural Arena/Rondo recruitment and the saxophonist challenge
still need complete live validation. The release uses symbolic achievement icons.

Please report the game mode, difficulty, stage, expected achievement and what happened when testing.
Avoid attaching ROMs, generated game DLLs, saves or personal achievement profiles to public issues.
See [TESTING.md](docs/TESTING.md) and [the technical mapping](ACHIEVEMENTS_MAPPING.txt).

## Build and use

Portable Windows x64 pre-releases are available under [Releases](https://github.com/Cappuccin0PT/PapriumPC-Achievements/releases). The ROM is supplied by the player.
See [RecompLauncher setup and draft achievements](docs/RECOMPLAUNCHER.md).
See [the build guide](docs/BUILD.md) and [local asset layout](assets/README.md).

In a complete local package, start `Paprium.exe`, select your own ROM and press Play.
The ROM does not need to be in the program's root folder. Keep the executable's `pc_port.exe` filename;
the generated game DLL imports from it.

F10 opens the launcher menu. Use Continue, Options and Achievements within the same window.
Local files are kept in `%LOCALAPPDATA%\Paprium PC Local`, separate from the original installation.
ALPHA 7.8 keeps the earlier local-launcher profile IDs/data directory and does not reset progress.
RecompLauncher sessions can send experimental Casual achievement events through its SDK.
The catalog listing is accepted; live achievement approval and full gameplay tests are still pending.
RetroAchievements account integration is not enabled.

[English unlock guide](ACHIEVEMENTS_GUIDE_EN.txt) · [Guia em português](GUIA_CONQUISTAS_PT.txt)

## Licence and source contents

Source code is GPL-3.0-or-later; see [LICENSE](LICENSE), [CREDITS.md](CREDITS.md) and [THIRD_PARTY.md](THIRD_PARTY.md).
Original symbolic badge geometry has a separate CC0 notice in [achievements/ICONS_README.txt](achievements/ICONS_README.txt).
That dedication excludes game sprites, captures, logos and third-party audio.

No ROM, generated `pc_game.dll`, binaries, local media pack, user saves, credentials or personal progress
are committed here. `tools/check_public_source.py` checks tracked files for accidental local data.
