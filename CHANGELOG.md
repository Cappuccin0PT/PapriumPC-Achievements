# Changelog

## ALPHA 7.3

- Add opt-in assisted QA gameplay with health/pills/lives cheats, separate save/config/achievement progress and a visible test label. RecompLauncher setting defaults Off. SDK events remain Casual and assistance is reported; personal draft test must be enabled in the launcher because the SDK cannot query it.

- Fix missed Intercom and MTS boss unlocks: replace the invalid provisional high-byte flag with observed main-ending scenes and terminal results steps. The user's unassisted trace reproduces both misses and now passes offline replay.
- Map all 24 main stage-ending scenes. Require live scene evidence and matching terminal results; reject unconfirmed alternate exits, loaded results, incomplete scenes and the old marker alone. Alternate boss scenes still need mapping and campaign playtesting.
- Add an offline log replay diagnostic using disposable profiles and no SDK. Its assisted replay keeps unlocks blocked. Synthetic replay does not validate live gameplay or website delivery.
- Keep achievement IDs, credits, save locations and existing progress. No retrospective awards or profile migration.

## ALPHA 7.2

- Paprium.exe is the branded entry point, using the user-supplied character icon; pc_port.exe keeps its internal runtime name for generated DLL compatibility.
- Normal installation and Easy Setup both open the integrated launcher menu before gameplay. F10/Continue keeps the same window.
- Move the untouched original preparation tools to tools/builder so normal executable discovery cannot confuse their Paprium.exe with this launcher.
- Include the supplied first-launch background and silent preview loop behind Play, with original media rights notices.
- Preserve the original authors' credits, licences, save paths, progress and all stable achievement IDs. Achievement conditions remain unverified in a complete campaign.

## ALPHA 7.1

- Setup after updates reuses the retained, verified ROM without requiring the external file.
- Uses the original builder's build ID/hash validation and interrupted-build cleanup; current content reports `Already built`.
- Fail closed on an unwritable managed data directory; resolve explicit relative data paths consistently.
- Keep the four existing save mappings and their order; no profile reset, import or migration.
- Remove an independently unverified CRC from `dumps`; the original ROM SHA-256 validation remains.
- Validate the manifest and hashes inside each packaged release; add the official README badge and standards report.
- Release version increased to ALPHA 7.1 with a fresh Windows x64 build. Future corrections receive a new version and build.
- All achievement rules remain experimental and unverified in a complete real playthrough.

## ALPHA 7

Experimental source publication. **Achievements have not yet been validated through real gameplay.**

- Integrated single-window launcher, ROM preparation, Play and F10/Continue.
- PT/EN interface, options, credits and local achievement gallery.
- 51 provisional local objectives with persistent IDs/profile storage.
- Optional unlock sound using the game's output volume/mute.
- Explicit black game padding and optional side artwork without the reference frame/CRT centre.
- Preserved original author attribution, GPL licence and upstream history.

The repository is source-only. No ROM, generated game DLL, local media pack or personal progress is included.
See [LAUNCHER_CHANGES.txt](LAUNCHER_CHANGES.txt) for the local development history.

## ALPHA 7 / rl1 — RecompLauncher compatibility

- Canonical headless ROM preparation and direct Play; F10 retains the same window.
- Managed data and declared saves/settings, without importing or resetting existing data.
- Pinned RecompAchievements SDK, live and earlier event forwarding, quiet-toast handling.
- 51-entry draft list; all sessions Casual while detectors remain unverified in real play.
- Public portable package carries symbolic badges, source and credits, with no game media.
