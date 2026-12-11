# RecompLauncher support — ALPHA 7.1

**The 51 achievement rules have NOT been validated through full real gameplay.**
This is an unofficial derivative of the original Paprium PC port. The release is a pre-release.

## Install and play

Download the Windows x64 ZIP from this repository's Releases and extract the whole folder.
For a local test before a catalog listing, enable RecompLauncher's Developer tools and add
the extracted build folder, with `pc_port.exe` and `recomplauncher.json` together.
Use Easy Setup to select your own supported ROM. Preparation runs without a window and
builds the game locally. Play starts the game directly in its native window. F10 opens
Continue, Options and Achievements. Language, picture and audio settings are also declared
in the manifest for the RecompLauncher game page.

Outside RecompLauncher, start `pc_port.exe` to use the standalone ROM-selection menu.
No account is needed for local achievements. The ROM need not be beside the executable.

## Data and backups

`--frontend-data PATH` takes precedence; otherwise `RECOMPLAUNCHER_DATA` is honored.
RecompLauncher uses `recompdata` inside the install folder. Saves, achievement progress,
preferences and logs stay there; generated ROM/code stay in its `cache` subfolder.
The four manifest save entries preserve the game save, achievement profile and two settings
files. Cache files are not cloud saves. Do not copy game code or ROMs into public reports.
Standalone defaults remain `%LOCALAPPDATA%/Paprium PC Local`. There is no automatic import,
reset or merge of earlier saves. Use a copy of your own save for testing.

The canonical executable is `pc_port.exe` for both `prepare` and `start`. Do not rename it:
locally generated DLLs import that filename. The hidden, bundled original builder runs only
during preparation; gameplay stays in the root process and F10 keeps the same window.

## Updates and interrupted setup (ALPHA 7.1)

`prepare.keeps_copy` is enabled. The ROM argument is one token,
`--frontend-select-rom={input:game}`, so the launcher can omit the whole token when
the external copy is unavailable. The original builder then uses its retained,
normalized ROM in `{data}/cache/Paprium PC`; it verifies its own recipe/build ID,
ROM SHA-256 and DLL SHA-256 before reusing the result. A current build prints
`progress 1 Already built`. Missing, altered or outdated content is rebuilt locally.
No additional ROM normalization or achievement rule is introduced by this update.

The original builder owns build-version tracking and cleanup of an interrupted
`build.tmp`. Its OS-owned lock disappears when the process tree ends; setup does not
depend on a Python `finally` block. The existing completion filename
`prepared-alpha-7-rl1.txt` is deliberately retained for installations of ALPHA 7.
It is a readiness sentinel, not the content recipe version. The four save entries
and their order are unchanged, and no existing profile is imported, reset or moved.

Preparation fails if the selected data folder cannot be written; it must not fall
back to the helper's `my_copy` folder. Relative explicit data paths resolve before
the helper is started, so both processes use the same directory.

There is no `dumps` entry in this manifest. The earlier CRC was calculated locally,
without a Redump/No-Intro or independently documented upstream CRC reference; it
has been removed to follow ADD-SUPPORT.md. The original builder still validates the
ROM against its supported SHA-256. No launcher Verified Copies badge is claimed.

See [the standards report](RECOMPLAUNCHER_REPORT.md) for checks and remaining gaps.

## Experimental online achievements

The official RecompAchievements SDK sends the same stable event IDs used by the local
system. It talks only to RecompLauncher's local pipe; this game has no account login or
server credentials. Outside a launcher session the SDK is inert.

Already earned local records are reported as `earlier` (Casual); a fresh live re-earn is
reported independently of that history. Save loads and assisted/debug sessions are reported.
**This ALPHA also marks every session Casual (`experimental_detectors`) until the rules
have been validated. It must not be advertised as a tested Ranked achievement set.**
When a connected launcher requests quiet toasts, its notification takes precedence.
Standalone local notifications continue to work.

`achievements/recomp-draft.json` is a 51-entry **draft**, not a published achievement set.
The proposed catalog ID is `papriumpc-achievements`; confirm it when claiming the project.
It may need to change to the ID assigned by the catalog team. Current SDK version: `0.7.1-alpha`.
The draft also retains compatibility with the earlier `0.7.0-alpha.7.rl1` client.
Titles and descriptions are English. Numeric list IDs 1–51 are stable; event names match
the local profile IDs. Rondo requires the natural Arena unlock, never the Arcade code.
The current upstream list format uses a standard star; the separate local badge pack does
not promise per-achievement online icons that the service does not yet support.

To inspect SDK events outside RecompLauncher, set `RL_ACH_TEST` to the absolute path of
the draft JSON and `RL_ACH_TEST_LOG` to a file in your test data directory. This is a developer
test, not a way to earn account achievements. Synthetic SDK/channel tests are in
`tests/test_recomp.py`; they do not prove the live game detectors.

## Listing and review still required

Publishing a GitHub Release does not create an entry in the RecompLauncher catalog.
Sign in to [Submit](https://recomplauncher.com/submit) with the repository owner's account,
declare this unofficial derivative, link the original project and this pre-release, and
truthfully disclose AI assistance for code/documentation. Request beta/pre-release support.
Claim the game in the [developer hub](https://recomplauncher.com/dev), confirm the catalog
ID, then use the [List Builder](https://recomplauncher.com/achievements/make) to prepare
the draft list. Play-test every condition before requesting that it go live.
Catalog acceptance and live achievement approval belong to the RecompLauncher team.
No submission, original-author endorsement or live list is implied by this release.

## Media and source

The public ZIP contains original symbolic CC0 badges only. Game captures, sprites, logo,
demo video, side artwork and the user-provided Xbox sound are not redistributed. The
existing optional local `ui` layout still works in a private installation. No ROM,
translated DLL, player save or personal achievement profile is included.
Corresponding modified source, firmware sources, SDK sources and required licence notices
are included in `source.zip` and the package's original builder source folder.

Made by Marsupial Solutions LLC: bJam, Freya, Isa, Spec and Koalakoa.
Copyright (C) 2026 Marsupial Solutions LLC. GPL-3.0-or-later.
Launcher and achievements by Cappuccin0PT.

References: [launcher developer guide](https://github.com/elripalda/RecompLauncher/blob/main/docs/DEVELOPERS.md),
[SDK](https://github.com/elripalda/RecompAchievements),
[list/channel format](https://github.com/elripalda/RecompAchievements/blob/main/docs/SPEC.md).
