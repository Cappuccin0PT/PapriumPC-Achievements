# RecompLauncher support — ALPHA 7.8

**The 51 achievement rules have NOT been validated through full real gameplay.**
This is an unofficial derivative of the original Paprium PC port. The release is a pre-release.

## Install and play

Download the Windows x64 ZIP from this repository's Releases and extract the whole folder.
For a local test before a catalog listing, enable RecompLauncher's Developer tools and add
the extracted build folder, with `Paprium.exe`, `pc_port.exe` and `recomplauncher.json` together.
Use Easy Setup to select your own supported ROM. Preparation runs without a window and
builds the game locally. Play opens the integrated menu, with the silent video behind the Play button.
Normal installation also opens Paprium.exe; the original helper is under tools/builder so automatic executable discovery treats it as a tool. F10 opens
Continue, Options and Achievements. Language, picture and audio settings are also declared
in the manifest for the RecompLauncher game page.

Outside RecompLauncher, start `Paprium.exe` to use the standalone ROM-selection menu.
No account is needed for local achievements. The ROM need not be beside the executable.

## Data and backups

`--frontend-data PATH` takes precedence; otherwise `RECOMPLAUNCHER_DATA` is honored.
RecompLauncher uses `recompdata` inside the install folder. Saves, achievement progress,
preferences and logs stay there; generated ROM/code stay in its `cache` subfolder.
The four manifest save entries preserve the game save, achievement profile and two settings
files. Cache files are not cloud saves. Do not copy game code or ROMs into public reports.
Standalone defaults remain `%LOCALAPPDATA%/Paprium PC Local`. There is no automatic import,
reset or merge of earlier saves. Use a copy of your own save for testing.

The public executable is `Paprium.exe` for both `prepare` and `start`. It inherits the local SDK pipe/environment, forwards arguments and output, waits for the runtime and its reset descendants, and closes its child process tree if cancelled.
The internal runtime remains `pc_port.exe`. Do not rename that runtime:
locally generated DLLs import that filename. The hidden, bundled original builder runs only
during preparation; gameplay stays in the root process and F10 keeps the same window.

## Updates and interrupted setup (ALPHA 7.8)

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
The accepted catalog and SDK ID is `papriumpc-achievements`. Current SDK version: `0.7.8-alpha`.

ALPHA 7.8 adds F10 > Teleports > Final trials in the isolated assisted profile:
Rondo, Royale A and Funiculus. Earlier prerequisites/history are explicitly
simulated, followed by a live Solarium final encounter. Hard is the minimum.
Rondo modifies only the QA copy's throne/mission records, clears its Arena bit
and preserves its checksum; the game must still compute the ending and unlock
Arena. Route trials seed only observer history. These are final-condition and
delivery diagnostics, not full-route validation. Use your personal draft test;
the SDK additionally reports Casual reason qa_simulated_prerequisites but
cannot verify the website's personal-test state. See docs/TESTING.md.
The draft also retains compatibility with the earlier `0.7.0-alpha.7.rl1` client.
Titles and descriptions are English. Numeric list IDs 1–51 are stable; event names match
the local profile IDs. Rondo requires the natural Arena unlock, never the Arcade code.
The List Builder draft contains 51 English definitions and all 51 symbolic icons. Personal test mode is enabled; this does not establish that the live game conditions work.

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

The public ZIP includes symbolic CC0 badges and the user-supplied logo, first-launch background, executable icon and silent gameplay preview. These menu media retain their respective owners' rights, including WaterMelon; they are not GPL code or CC0 badges. Side artwork, sprite portrait packs and Xbox audio are not included. Other optional local `ui` files remain supported. No ROM,
translated DLL, player save or personal achievement profile is included.
Corresponding modified source, firmware sources, SDK sources and required licence notices
are included in `source.zip` and the package's original builder source folder.

Made by Marsupial Solutions LLC: bJam, Freya, Isa, Spec and Koalakoa.
Copyright (C) 2026 Marsupial Solutions LLC. GPL-3.0-or-later.
Launcher and achievements by Cappuccin0PT.

References: [launcher developer guide](https://github.com/elripalda/RecompLauncher/blob/main/docs/DEVELOPERS.md),
[SDK](https://github.com/elripalda/RecompAchievements),
[list/channel format](https://github.com/elripalda/RecompAchievements/blob/main/docs/SPEC.md).
