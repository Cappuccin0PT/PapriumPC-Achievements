# RecompLauncher support report — BETA 8.0

The temporary Teleports and Assisted achievement test features have been
removed from runtime/source and the shipped manifest. Legacy achievement_test
preferences do not select a test folder or activate cheats. The 51 IDs and
normal data locations remain stable; old test folders are not imported.
The SDK client version is 0.8.0-beta. Normal sessions now use standard SDK
eligibility; history/save-load handling and cheat/debug exclusion remain.
The project author reports the achievement set was accepted after testing.
No website/editor/review state was changed by this release.

The following report is archived ALPHA implementation/testing history.
Descriptions of retired test tools below do not describe current features.

---

# RecompLauncher support report — ALPHA 7.9

## ALPHA 7.3 update

- Public entry point: `Paprium.exe`, with the user-supplied executable icon. It forwards arguments, output and the SDK environment to the internal `pc_port.exe`, whose filename generated DLLs require. It waits for the runtime/reset descendants and closes their process tree on cancellation.
- Original, unmodified preparation tools now live under `tools/builder`, which RecompLauncher's executable discovery treats as tools. Both manifest actions name `Paprium.exe`; preparation stays headless and Play opens the integrated menu.
- Normal installation and Easy Setup open the same native launcher menu. The requested logo, ROM-selection background and silent preview loop retain their respective media owners' rights, including WaterMelon; they are not GPL code or CC0 badges.
- Save paths, their four mappings/order, profile formats, retained ROM behavior and all 51 event IDs remain unchanged. No progress is reset. SDK client version: `0.7.3-alpha`; sessions remain Casual.
- Catalog/SDK ID is confirmed as `papriumpc-achievements`. The List Builder draft contains 51 English definitions and all 51 symbolic icons, with personal test mode enabled. These UI checks do not validate gameplay detectors or approve live points.
- Native checks use an isolated temporary installation and private ROM. The actual ZIP checker also rejects the old ambiguous helper layout. Matching source includes the supplied ICO as a branding build input, with original media/software credits and licences.
- Full campaign validation, live account unlock synchronization, physical controller/audio checks and other platforms remain pending. Only Windows x64 is shipped; no Linux, Proton, Steam Deck or macOS claim is made.

The older report below documents the ALPHA 7.1 baseline and its validation limits.

## Historical ALPHA 7.1 report

## What I added

Reviewed the existing manifest and published ALPHA 7 release first. Its JSON schema,
archive entry points, managed paths and file hashes were valid. It already provided
Easy Setup, settings, save mappings, a canonical prepare/play executable and the
experimental achievement SDK. The update fixes missing standards rather than replacing
that integration:

- `prepare.keeps_copy`, with the input flag/path as a single optional argument.
- Headless update/setup without the external ROM: reuse the original builder's retained
  ROM, recipe/build ID, SHA-256 checks and cleanup. Current content reports `Already built`.
- Fail closed if managed data is unwritable; resolve explicit relative data paths once.
- Keep the four save entries in their existing order and keep profile IDs/data formats.
- Remove the locally computed CRC from `dumps`; no independently sourced CRC was verified.
- Check the manifest inside each packaged ZIP, program paths and all file hashes.
- Add the exact official light/dark README badge and a short How to Play in PT/EN.
- Increase the release/build to ALPHA 7.1. SDK version is `0.7.1-alpha`; the draft also
  accepts the earlier `0.7.0-alpha.7.rl1` client. All achievement sessions remain Casual.

The new setup behavior applies to `--prepare-content` and its data/ROM arguments. Normal
no-argument startup keeps the standalone picker. The legacy split ROM argument still
works. No gameplay, picture, save format, settings format or achievement detector changes
are part of this fix. Original authorship and licence notices remain intact.

## What I checked, and how

- Read all of [ADD-SUPPORT.md](https://github.com/elripalda/RecompLauncher/blob/main/docs/ADD-SUPPORT.md)
  and the full [DEVELOPERS.md](https://github.com/elripalda/RecompLauncher/blob/main/docs/DEVELOPERS.md),
  including Recomp Standards, on 11 December 2026.
- Validated the old release manifest and the updated manifest against the current full
  official JSON schema using fastjsonschema. No unsupported top-level fields were added.
- Built the Windows x64 player with GCC/MinGW and SDL2 2.30.9. The portable package keeps
  the stripped canonical `pc_port.exe`, its dependencies and the original hidden builder.
- `tests/test_recomp_prepare.py`, against the actual player and original builder with a
  privately supplied ROM, checks first setup, update with the external copy removed,
  a missing completion marker, missing DLL, changed recipe, cancellation of a real build
  followed by retry, refusal of a wrong ROM with valid cached content, missing-copy errors,
  an unwritable managed data path, automatic saving, preserved achievement progress,
  direct Play/F10 in the same window, and exactly zero arguments at standalone startup.
  Its package/data/AppData are isolated temporary copies; no player profile is reset.
  The no-argument startup uses SDL's dummy video driver; it is a startup regression check,
  not a visual or hardware-controller test.
- `tools/test_source.py`: profile/rule tests, 51 synthetic SDK event IDs, historical versus
  live re-earns, assisted exclusions, local-pipe/toast ownership and reconnection, plus
  1,145 audio checks, 84 menu checks and notification mixing checks.
- `tools/check_recomp_release.py` checks the actual ZIP rather than only the repository:
  the source manifest matches, start/prepare programs exist beside it, runtime paths are
  managed, no `recompdata` or game/player files ship, and every packaged hash matches.
- Audited `pc_frontend.c`, `pc_main.c`, `pl_launcher.c` and the bundled translator entry
  point for update checks, self-updaters, download-and-replace and repair/self-patch paths.
  **No runtime self-updater or update check exists.** The original builder regenerates
  private game content from the player's copy; it does not update the shipped program.
  Development packaging can fetch software dependencies, but that is not runtime startup.
  No invented disable-updater flag was added. Any future updater must be disabled when
  `RECOMPLAUNCHER=1`.
- **Dump provenance:** the removed CRC came only from a local ROM calculation. It was not
  verified against Redump, No-Intro or independently documented upstream CRC data. The
  builder's supported ROM/DLL SHA-256 and content build ID come from the original 0.1.0
  package's `builder/tools/rules.json`; those checks remain in use. No launcher Verified
  Copies badge is claimed without accepted reference data.

**Not tested:** actual RecompLauncher Developer-tab UI/account synchronization, live
achievement campaign rules, physical gamepads/audio hardware, Linux, Proton, Steam Deck,
macOS or Windows 10 hardware. This build was tested natively on Windows 11 only. Do not
advertise those other platforms or a tested online achievement set on that evidence.

### Paths and Linux trace

Only a Windows x64 build is shipped. Both entry points name `pc_port.exe`.
`--frontend-data {data}`/`RECOMPLAUNCHER_DATA` resolve the one data directory. Configuration
and saves are its `paprium_pc.cfg`, `frontend_ui.cfg`, `paprium.sav` and `conquistas.dat`;
logs are under `{data}`. The retained ROM, generated DLL, original builder's record/temp
work and the completion sentinel stay under `{data}/cache`. No old AppData fallback is
listed in the manifest, and there is no automatic copy/import of previous player data.

There is no native Linux/AppImage release, `usr/` data path, `$APPIMAGE` or `$APPDIR`
branch to validate in this project. RecompLauncher documents that Windows programs
under Proton receive Windows-form data paths; this code uses that same passed path.
**Proton has not been run**, so this is a code/path trace, not a Linux compatibility claim.

## Things that would make this recomp better

| Remaining standard / improvement | Why players care | Size |
| --- | --- | --- |
| Native Linux and macOS builds | Avoid relying on an untested Windows compatibility layer on Steam Deck and other systems. Win32 windows/WIC, fibers, DLL loading and the bundled build toolchain need platform work. | Large |
| Independently sourced `dumps` data | Enables the launcher's Verified Copies badge. Requires a verifiable Redump/No-Intro/upstream reference; do not invent a value. | Small once a reference is available |
| Complete live validation and approval of the achievement set | Missing/false unlocks undermine Beaten/Mastered and Ranked results. The SDK and 51-entry draft exist, but all conditions remain experimental and sessions Casual. | Medium to large |
| Agreed leaderboard/Now Playing events | Adds scores and richer player profiles. No validated board definitions or score/time detectors are currently agreed; none are invented here. | Medium |
| A commented template for every settings key | Makes manual settings easier beyond the current minimal INI/defaults and option menus. Preserve existing formats and values. | Small |
| Retain logs for several runs | Current logs identify the last run; rotation would help diagnose intermittent problems across sessions. | Small |
| Launcher pad-hint-specific prompts | SDL2 already maps/remaps pads; using `RECOMPLAUNCHER_PAD` for consistent prompt defaults would improve couch use. SDL3 migration is optional, not a prerequisite. | Medium |

Disc formats/CHD, Switch keys/NUP, DLC inputs, shared BIOS/firmware and AppImage packaging
do not apply to this single-cartridge Windows release. The existing BIN/MD/GEN/SMD and
byte-order/copier-header support are retained. Compressed ROM archives still need to be
extracted by the player; ZIP input would be a separate convenience improvement.

## Anything I wasn't sure about

- The catalog endpoint `pc-catalog-web.json` could not be read (HTTP 403 / web-fetch error).
  No catalog ID was guessed. The badge therefore links to the launcher homepage until
  the project's listing/ID is confirmed. `papriumpc-achievements` is only the proposed
  achievement SDK/list ID and must be confirmed with the catalog team.
- The achievement list is a draft and has not been submitted/approved by this work.
- No authoritative CRC reference was found or assumed; `dumps` is intentionally absent.

## Make it yours on RecompLauncher

Sign in with the repository owner's GitHub account at [RecompLauncher Developers](https://recomplauncher.com/dev).
A free developer account finds the repositories and lets the owner claim this recomp,
request the Verified developer badge, edit the page/art, inspect stats and player reports,
and obtain faster release review once approved. If the project is not yet listed, submit
it at [Submit a PC recomp](https://recomplauncher.com/submit?platform=pc). Identify this as
an unofficial derivative, link the original port, disclose AI assistance, and request
pre-release/beta availability. Catalog/list approval is separate from GitHub publication.

Made by Marsupial Solutions LLC: bJam, Freya, Isa, Spec and Koalakoa.
Copyright (C) 2026 Marsupial Solutions LLC. GPL-3.0-or-later.
Launcher and achievements by Cappuccin0PT.


## ALPHA 7.3 detector correction and assisted QA

- Intercom/MTS misses were reproduced from an unassisted player log: their
  successful results never set the old provisional high-byte boss marker.
  Offline replay now recognizes those two main-ending scenes. All 24 primary
  terminal mappings have synthetic coverage; alternate scenes remain unconfirmed.
- Optional Settings > Testing > Assisted achievement test defaults Off. On uses
  a copied cart save and separate config/profile/logs under achievement-test/,
  reuses the retained content cache and enables health/pills/lives. Visible QA
  labels identify the run. Forced stages and scripted input remain excluded.
- The SDK cannot query personal draft-test activation. The user must enable it
  in RecompLauncher first. Assistance is reported as cheats_or_debug and every
  session remains Casual; this is not a Ranked eligibility workaround.
- Source/SDK tests passed. Isolated native checks passed for CLI and setting
  activation, a 120-frame game boot, original profile preservation, copied save,
  returning to normal mode, and unchanged real user files. Full assisted fights,
  online draft delivery and all-route campaign behavior remain to be tested.

## ALPHA 7.6 travel

Optional isolated F10 teleports are reported as qa_teleport/Casual. No SDK events are fired by travel itself. Only a later observed rule can emit an event. The normal profile, save mappings and all 51 event IDs remain unchanged. See docs/TESTING.md for native probe coverage and limits.

ALPHA 7.6 adds an Off-by-default experimental 16:9 scenery setting to the manifest. The draft keeps all stable IDs and accepts 0.7.6-alpha; its sax description now matches any Original stage. The website draft is a separate submission and has not been edited by these source changes.

ALPHA 7.6 changes presentation only: map-based foreground projection, centered HUD and uniformly zoomed/cropped distant backdrop. Narrow/fixed and unsupported scenes retain the original viewport. Existing experimental widescreen setting remains Off by default. No achievement rule, ID, save path, SDK eligibility or normal progress migration is changed.


## ALPHA 7.7 travel

Bion Mart now runs its required scenery/resource transition before entering
the final segment. QA skips the preceding street fights/camera gate only;
the destination's waves and boss must still be played. Two additional secret
interiors are enabled: Streets of Nostalgia (Reformatory) and Forgotten Desert
(Deep Storage). Their game initializers set their own discovery flags.

The draft accepts 0.7.7-alpha and retains all 51 event IDs. No website draft
or review status is changed by this source update. Normal saves/progress and
Casual SDK eligibility remain unchanged. Live unlock delivery remains to test.


## ALPHA 7.8 prepared final trials

An explicit Final trials group prepares Rondo, Royale A and Funiculus tests
only in the isolated assisted profile. Earlier route history or Rondo's
throne/mission prerequisites are simulated; the final encounter remains live.
Rondo clears only the QA copy's Arena bit and recomputes its record checksum.
The game itself must calculate ending 2 and commit Arena. The SDK additionally
reports Casual reason qa_simulated_prerequisites. It cannot verify the personal
website draft-test state: activate that test before using these trials.

All 51 event IDs remain stable; the local draft accepts 0.7.8-alpha. No website
list/review state was changed. Fixture completions diagnose final-condition
and delivery behavior, not complete route or natural prerequisite progression.


## ALPHA 7.9 isolated Bion Mart shortcut

The boss shortcut now prepares both scenery transitions, skips approach waves
and places the actual players inside the final arena. Arrival requires a live
Bion Mart boss reference. The game still performs combat and successful results;
QA does not damage the boss, set a clear or grant an award. Normal files stay
separate. Stable event IDs and Casual/draft exclusions remain unchanged.
The local draft accepts 0.7.9-alpha; no website review state was changed.

The stage-4 QA loader also clears the intro-only actor projection before room
initialization, matching the cleanup the skipped natural intro exit performs.
Without that cleanup, actor physics positions were valid but their rendered
positions diverged while moving forward. All Mart QA destinations receive the
repair; normal gameplay and other stage loaders are unchanged.
