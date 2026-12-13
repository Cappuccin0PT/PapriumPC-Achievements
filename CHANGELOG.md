# Changelog

## BETA 8.0

- Extend the silent Play-menu gameplay preview from about 12 seconds to 60 seconds at the same 15 fps, using locally recorded footage. Short legacy media packs still loop normally; texture memory use stays constant.

- Retire the temporary Teleports menu, room travel/RAM writer and prepared final trials from both runtime and corresponding source.
- Remove Assisted achievement test from RecompLauncher settings and the launcher; ignore legacy achievement_test preferences and stop automatic test-profile/cheat activation. Existing normal data and old test folders remain untouched; no test progress is imported.
- Remove simulated route-history helpers and test-only SDK hooks. All 51 IDs, icons, credits and normal unlock rules are preserved. Cheats, scripted input and forced stages now always block local awards.
- End the blanket ALPHA experimental-detectors Casual reason. Normal sessions use the SDK eligibility policy; earlier history, save-load handling and cheat/debug Casual reporting remain in place.
- Update UI, SDK client version, documentation and distribution to BETA 8.0. Experimental 16:9 behavior is unchanged.

## ALPHA 7.9

- Change the isolated Bion Mart boss shortcut to prepare both scenery transitions and land directly in the final arena, bypassing the approach where walking forward was reported to move the player off-screen.
- Place actual player slots inside the arena, preserve their identity/HP and wait for a live boss. The game loads its resources and runs its own encounter/result code; the shortcut never damages the boss or awards progress.
- Allow a longer preparation timeout for this multi-step shortcut and log its arrival camera/player positions for diagnosis. Other destinations, all achievement IDs, normal progress and author credits remain unchanged.
- Restore normal actor projection for every Mart QA destination. Skipping its intro previously retained the intro projection and displaced sprites while walking forward. Let camera tracking stream the final arena normally; do not jump the camera past unprepared map columns. Scene-specific 16:9 defects remain possible.

## ALPHA 7.8

- Add isolated Final trials for Rondo, Royale A and Funiculus: simulated earlier prerequisites/history, followed by a live Solarium final encounter. Hard minimum; no automatic kill, results or award.
- Prepare Rondo throne/mission records only in the QA save, clear its Arena bit and update its checksum; let the game compute the ending and new Arena unlock. Normal save/progress stays untouched.
- Recognize Arena commits after successful Solarium results, retaining the observed final scene and section through the following loader. Reject loaded flags without an eligible win.
- Mark simulated-prerequisite SDK sessions Casual and label the trial clearly. These tests do not validate a complete route or natural prerequisite progression. Preserve all event IDs, credits and previous releases.

## ALPHA 7.7

- Fix Bion Mart QA travel by running the required scenery/resource transition before the final segment. Retire skipped street objects and settle only its camera gate; retain the final waves and boss for actual play.
- Enable direct secret-area travel to Streets of Nostalgia in Reformatory and Forgotten Desert in Deep Storage. All 44 menu destinations are selectable; game initializers set discovery flags.
- Preserve normal saves, achievement IDs/rules, existing progress, credits and optional 16:9 behavior. Live achievement delivery and complete campaign validation remain pending.

## ALPHA 7.6

- Replace VRAM side stitching with a read-only source-map panorama. Read complete foreground cells from the cartridge workspace outside the old viewport; retain canonical VDP cells inside it for live edits.
- Reproject world sprites and extend their clip; keep the supported image's reserved HUD tiles centered. Preserve cart/no-limit presentation options and original renderer output.
- Reframe finite distant backgrounds with uniform zoom and vertical crop, avoiding unprepared side cells without aspect stretching. This changes backdrop framing.
- Reject projected sprite-coordinate wrap and keep hidden/masking records hidden.
- Respect scene camera envelopes and opaque map padding. Keep narrow/fixed rooms and unsupported column-scroll/window/256px modes in their original view. Experimental notice and Off default remain.
- Add standalone --widescreen and diagnostic --dump-wide snapshots. Canonical screenshots/hashes stay unchanged; separate *_wide.ppm shots expose the panorama.
- Preserve game state, saves, credits and achievement IDs/rules. No universal defect-free or complete campaign validation is claimed.

## ALPHA 7.5

- Preserve observed successful route context through loader/title throne commits, fixing first_throne and Low Levels Spinal. Baseline loaded progress as before.
- Accept sax survival in any observed Original stage; exclude stale prior-stage actors. Retain fresh secret-entry edges until live input eligibility opens.
- Retire old-room NPC metadata before QA scene initialization and wait for an actual destination-stage callback. Add eight direct secret interiors; retain eight outside approaches. Green Cross/Labs movement checked; Bion Mart uses a labeled safe approach because direct arena graphics/spawn remain defective.
- Add opt-in experimental 16:9 resident scenery extension, preserving the original center and HUD. Display a visual-defects notice; default Off. No wider gameplay/collision/spawn bounds.
- Preserve credits, stable event IDs and normal progress. All achievement conditions remain experimental pending new live playtests.

## ALPHA 7.4

- Add F10 > Teleports in the isolated assisted-test profile: primary boss encounters, mapped secret-search segments and recruitment encounters, with selectable difficulty.
- Reload the destination stage through the game's normal loader before initializing the selected segment at step zero. Require a live Original Mode player; no menu/demo conversion, automatic kills or award/progress-bit injection.
- Reset the observer at each travel boundary, so route history and prior difficulty do not leak into a new isolated trial. Report qa_teleport as Casual and allow real events to be re-earned for diagnostic delivery.
- Keep normal saves/progress intact and show unsupported entrance mappings as N/A. Full routes, sax survival, thrones and natural Arena prerequisites still need normal progression within a trial.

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
