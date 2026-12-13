# BETA 8.0 development checks

The project author reports the achievement set was accepted after testing.
The temporary teleport/assisted-test system is removed from the current
application and source, including prepared prerequisites, simulated routes,
RecompLauncher Testing settings and automatic test cheats. Legacy preferences
are ignored. Existing normal data and old test folders are preserved.

Current checks exercise persistence, all 51 rules, SDK delivery, exclusion of
cheats/scripted input/forced stages, the normal F10 menu and legacy-config
startup. These development checks do not replace gameplay verification.

BETA 8.0 verification passed: persistence and all 51 synthetic rules; SDK
pipe/test/offline delivery with no testing-only events or blanket experimental
Casual reason; cheat/debug exclusion; widescreen/menu/audio source checks.
Native hidden-window PT/EN runs checked the home menu, F10 About/gallery and
normal-profile startup with a legacy enabled test preference. Old test folders,
normal achievement records and real user files were unchanged. Retired runtime
entry-point strings were absent. This is development evidence, not a replay of
every achievement in a natural campaign.

The silent menu preview was extended to 900 locally recorded samples at
15 fps (60 seconds). A native pre-play run continued past the old short-loop
duration and captured changing gameplay; the same executable also detected
and played a legacy 180-frame pack as a 12-second loop. PT/EN home/F10 checks
were repeated with the 900-frame pack. No normal user data was changed.

Everything below is archived ALPHA development history. Commands, shortcuts
and modes described in that history may have been removed in BETA 8.0.

---

# ALPHA 7 testing status

**Achievements are not yet validated in real gameplay.**

This is an experimental base for testing, not a finished or verified achievement set.
All 51 conditions must be treated as unverified. Unlocks may be missing, premature or incorrect.
Do not interpret the source test workflow or a green badge as a campaign playtest.

## What development checks cover

- Profile persistence, exclusive writer, atomic writes and rollback after storage failures.
- Duplicate, historical, assisted and draft-event exclusions using synthetic events.
- The 51 objective rules with constructed state transitions.
- Menu model and audio mixing behavior with synthetic input.
- Targeted local native UI checks: Play/F10/Continue, PT/EN, credits and gallery.
- Targeted local pixel checks: black padding and the same paused game picture with side art on/off.
- Local notification checks: the supplied clip reaches audio output; preview remains silent.

These checks do **not** prove that real boss/route/secret markers are correct.
Several boss markers remain provisional. Four boss portraits are pending.

## Live tests still needed

- Each boss: encounter seen, defeated, then successful results; alternate exits must not count.
- Every route and legitimate route transition.
- All four actual difficulty labels: Easy, Hard, Very Hard and Paprium, including lower-tier cascades.
- New L.Ektra, Ba Ba and Spinal recruitment/throne events in free save slots.
- Rondo via a **new natural Arena unlock**; Arcade code/selection must not count.
- Secret entrances, including the breakable door by the starting stairs.
- The saxophonist survives through the end of Central Park; death/absence/failure must not count.
- Game Over, resets, co-op, existing save flags and assisted settings must not create false positives.

Use a backup and an isolated test save rather than overwriting an original save.
Report mode, difficulty, stage, expected objective, actual behavior and reproducible steps.
Public issues should not contain ROMs, game DLLs, saves, achievement profiles or personal paths.

The older `ACHIEVEMENTS_PLAN.txt` is a historical r3 design note; the current version is ALPHA 7.
`ACHIEVEMENTS_MAPPING.txt` retains historical technical details and later additions. Treat it as investigation,
not confirmation of live unlock behavior.


## ALPHA 7.3 Intercom / MTS regression

The unassisted player log reached Intercom results at scene 03C4A0 step 7
and MTS results at scene 0408AC step 6 with flags 00000100 / 00000108.
The old 01000000 boss marker never appeared. Main scene/terminal-step rules
replace it; unconfirmed alternate scenes are excluded.

Offline diagnostics (requires MinGW GCC; temporary profiles only, no SDK):

```powershell
python tools/replay_achievement_log.py "path/to/conquistas.dat.events.log"
python tools/replay_achievement_log.py "path/to/conquistas.dat.events.log" --assisted
```

Only the last complete SESSION is replayed. Logged armed samples are expanded
to synthetic frames, so this is not frame-accurate or real-game certification.
Do not upload the input log without checking its contents. No user save/profile
is modified, and replay events never reach RecompLauncher.

In the new build, replay Intercom normally in Original Mode with cheats off,
wait for results, check boss_02 locally and the personal website test counter.
Repeat MTS for boss_03. Also test alternate exits and unsuccessful results.
All 24 primary scene mappings and route/difficulty dependencies still require
complete live testing; alternate boss scenes may need additional mappings.


## Assisted gameplay QA (ALPHA 7.3)

Activate your personal List Builder draft test first. In RecompLauncher game
Settings > Testing, set Assisted achievement test to On, then close/relaunch.
Alternatively start `Paprium.exe --frontend --achievement-test` for local QA.
Health, pills and lives cheats start enabled. Play Original Mode and defeat
bosses normally; no awards are injected and there is no unlock-all button.
Health cheat also makes player throws harmless to enemies: use punches/kicks.
Cheats require the translated game DLL; the interpreter does not support them.

The retained ROM/DLL cache is reused. The first QA run copies the normal cart
save/config into `achievement-test/` under the data directory. Achievements
start independently there. Subsequent QA runs keep that copy; original saves,
settings and achievements are never written back. Existing recruitment/throne
flags in the copied save still need a free slot for fresh-event tests.

A permanent ASSISTED QA TEST label identifies this mode. This permits only the
built-in health/pills/lives switches through the local observer; forced Arcade
stages, scripted input and memory patches remain blocked. Other eligibility
rules, Original Mode and terminal boss results still apply.

All SDK sessions remain Casual and cheats are reported as `cheats_or_debug`.
The pinned SDK does NOT expose the launcher's personal draft-test state, so the
runtime cannot automatically verify that it is active. The launcher controls
where those events go: use this feature only with your personal draft test on.
Without RecompLauncher this is local-only. These assisted tests diagnose rule
and delivery behavior and are not an unassisted campaign playtest.

To return to normal progress: turn the setting Off and relaunch, or omit the
CLI flag for a standalone session. Leave the isolated test folder in place if
it is needed for diagnosing a failure. No original progress needs resetting.


## Test teleports (ALPHA 7.4)

Enable the isolated Assisted achievement test as above and use your personal
RecompLauncher draft test. Press F10, then Teleports. Three groups are available:
Bosses, Secrets (search segments outside the rooms), and Recruits. Choose the
trial difficulty and click a destination. Keyboard: Tab changes group, arrows
select rows/pages, Enter or 1..8 loads a row, F1..F4 selects difficulty.

Start Original Mode and choose your character normally. A queued jump waits
for a live Original stage with an actual player; it does not convert an Arcade
run/demo into Original or inject menu inputs. Travel reloads the destination
stage through state 17, waits 180 live stage frames, then initializes the selected
segment at step zero. Typical travel takes a few seconds. Defeat the encounter,
enter the secret, or recruit the character yourself. There is no auto-kill,
unlock-all, trophy injection or progress-bit writer.

34 destinations are enabled: 24 main boss segments, 8 secret-search segments
and 2 recruitment encounters. The exact tribute entrances in Reformatory and
Deep Storage are not mapped: their rows show N/A. Secret-search segments may
still need exploration/combat before the entrance is reached; this does not
place the player inside a secret room or immediately award room entry.

Original save/config/achievement files remain separate. Existing recruitment,
secret or throne flags in the test save are not cleared by travel. Use a fresh
in-game save slot for new flag-edge tests. Local notices remain once-only; a
real re-earned rule can resend its diagnostic SDK event after another teleport.

Every travel boundary resets the achievement observer, route history and
minimum observed difficulty for the new trial. Therefore arbitrary jumps do
not test complete route sequences or difficulty across a whole campaign. Sax
survival needs the encounter AND the subsequent stage clear within the same
trial: another jump clears that observation. Spinal/thrones and natural Arena/
Rondo still need their game-side prerequisites; these flags are never forged.
All travel sessions stay Casual and qa_teleport is reported to the SDK.

Source tests cover gating, stage/scene order, invalid targets, loader waiting,
actor-health/progress preservation and SDK behavior. Isolated headless probes
of the production travel module loaded all 34 enabled destinations without a
fatal halt, in normalized Original fixtures. These probes are not live human
campaign tests and do not prove each secret entrance or unlock works.

## ALPHA 7.5 corrections and experimental 16:9

The reported Mid/Low throne traces commit occupancy in state 1, AFTER state 20
results and state 17 loading, with the terminal scene retained and section N.
The observer now keeps the observed winning route context for that transition.
It does not award loaded throne bits without an observed eligible result.
Offline replay of the user's Mid/Low samples recognizes first_throne and the
Low Levels Spinal objective. The Sky Spa trace recognizes sax_pacifist: any
Original stage with a live sax encounter and no observed death is supported.
An old actor from a prior stage's retained callback cannot start this challenge.
These are offline regressions; new live unlock/delivery tests remain pending.

Travel now waits for a callback belonging to the DESTINATION stage, then 60
live frames. It retires stale NPC IDs, collision/sprite links and temporary
room references before the room initializer runs. It preserves actual player
slots (using the game's first-NPC index), HP and save/world progress flags.
Green Cross and Sanophix Labs passed isolated movement-input probes. Bion Mart
still has broken direct-arena graphics/spawns, so the boss target deliberately
loads its safe approach (043DB2); complete that segment to reach the encounter.

There are 42 enabled destinations: 23 direct boss arenas, the Bion Mart approach,
8 secret INTERIORS, their 8 outside search segments and 2 recruitment encounters.
Two tribute entrances are still N/A. Interior initializers set entry flags via
the game itself; fresh observed entry edges wait for the real-input gate instead
of being lost during the first second. Move after arriving. Existing flag bits
stay historical: use a fresh in-game slot for an unused secret/recruit trial.
All 42 targets loaded without fatal halts in isolated normalized-Original probes;
movement was additionally checked for Bion approach, Green Cross, Labs and two
interiors. This does not certify every fight, secret exit or online unlock.

Enable optional 16:9 under F10 > Options > Video, or RecompLauncher Video settings.
It is OFF by default and explicitly labeled experimental: VISUAL DEFECTS MAY OCCUR.
It extends only resident plane tiles into the sides. The canonical 320-pixel
picture (HUD, sprites and game image) remains centered and unchanged. Menus,
results and 256-pixel scenes keep their viewport. No game camera, collision,
object-spawn or movement limit is widened. Resident maps can repeat, pop or show
stale/incomplete tiles outside the game viewport. This is not a full native
widescreen gameplay patch. Disable it for normal rendering/comparison.
Synthetic renderer tests check an identical center, resident side tiles, untouched
input state and the 256-pixel exclusion. Native F10 travel with 16:9 also boots,
loads Intercom, preserves user data and blocks scripted-fixture unlocks.

## ALPHA 7.6 map-based panorama

The 7.5 side-buffer stitch is replaced. A read-only adapter snapshots the
cartridge's complete 256-column foreground map and the current backdrop. The
original viewport uses its canonical VDP foreground cells, preserving dynamic
edits and fetch timing; newly exposed cells use the complete source map with
unwrapped camera coordinates. World sprites follow that projection and can
continue beyond the old clip. The image adapter supplies the reserved HUD tile
interval; those sprites keep the 53-pixel centered inset. Cart limits and the
no-limit setting are covered by synthetic tests.

The distant backdrop uses only its original valid viewport, uniformly enlarged
on both axes with vertical crop. It is not horizontally stretched, but its
framing changes. Foreground/sprite pixel scale stays unchanged. Camera envelopes
and opaque black map-padding columns bound the panorama. A fixed/narrow room
with less than 426 prepared pixels keeps the original view, as do 256-pixel,
per-column-scroll or active hardware-window modes. This prevents exposing known
unprepared cells; it does not certify every scene/effect as defect-free.
The setting remains optional, experimental, visibly labeled and Off by default.

Source checks cover stale-column replacement, unprepared backdrop exclusion,
canonical foreground edits, offscreen sprite continuation, HUD anchoring, no-limit
sprites, original output/state preservation and narrow/unsupported fallback.
The original renderer regression suite also remains applicable.

Developer diagnostics: --widescreen enables the panorama in standalone/headless
runs. --dump-wide FILE with --dump-range N-N stores one read-only PrWideMap
snapshot for this exact build. It contains game-derived data and MUST stay private.
Existing shot_*.ppm and frame hashes remain canonical; shot_*_wide.ppm is added
when the panorama is active. No ROM/save/profile is included in public artifacts.

Validation for this build: all 42 QA destinations completed isolated headless
load probes. At their final checkpoints 17 used the panorama and 25 retained
the original view; these are sampled checkpoints, not a promise of a fixed
aspect ratio throughout each stage. In six control runs (Block 888, Intercom,
Bion approach, Green Cross, Labs and Block's secret) all 16,095 frame records
had identical RAM hashes, canonical picture hashes and console clocks with
panorama On/Off. Source tests and the original renderer regression suite passed.
Native hidden-window Intercom travel passed with Sharp and CRT, preserving
original user files and keeping scripted-fixture unlocks blocked. Screenshots
were inspected for Intercom, Green Cross, Labs and the Block secret fallback.
This does not certify every animation, transition, shader or campaign scene.

A signed-coordinate sprite regression additionally rejects right-edge wrap into the left edge and prevents raw-X-zero masking records from becoming visible after projection. Native offscreen spawning/culling is preserved, so further appearance/transition artifacts remain possible.

## ALPHA 7.7 Bion Mart and tribute interiors

Bion Mart's old safe-approach fallback is replaced by a staged resource
transition into its final segment. The transition skips preceding street
fight/camera gates only in the isolated QA profile. Final waves and boss are
not defeated automatically. Arrival waits for the final room's playable step;
intermediate memory changes reset achievement observations as well.

All 44 menu destinations are now selectable. Streets of Nostalgia and Forgotten
Desert are on Secrets page 2 (Tab for Secrets, Right for the next page). Their
own initializers set fresh discovery bits; QA never injects those flags. Move
after arriving, and use a fresh in-game slot if the discovery is already saved.
Direct interior travel does not validate finding/breaking the natural entrance.
The original SOFTERROR! banner is retained: these are the game's Soft-Error
tribute stages, also documented in this [firsthand secrets guide](https://www.sega-mag.com/astuces/paprium-passages-alternatifs-zones-secretes-35561).

Validation: source checks passed, including transition ordering, intermediate
waits, timeout and preservation of player slots/HP/world flags. Native hidden
F10 trials reached Bion Mart, Streets of Nostalgia and Forgotten Desert; captures
were inspected. The tribute initializers produced their respective discovery
flags. Scripted-fixture awards stayed blocked and normal/user files were unchanged.
A separate eight-jump sequence (Labs, Bion, Desert, Bion, Nostalgia, Mart interior,
Mart storefront, Bion) completed without fatal halts. Each Bion arrival reached
the final scene and moved under Right input. The two tribute areas also moved.
The storefront movement sample was blocked by the live encounter; its position
was not changed to force movement. These checks do not certify every fight,
character, difficulty, secret exit, live achievement delivery or a full campaign.

## ALPHA 7.8 prepared final trials

The fourth Teleports group, **Final trials**, offers Rondo, Royale A and
Funiculus. These are explicit simulated-prerequisite tests in the isolated QA
profile. Select Original Mode and a valid save slot/character if travel is
queued. Easy is raised to Hard; Hard/Very Hard/Paprium remain selectable. Play
the final Solarium segment yourself, including the live boss, then wait for
the results/ending. No public trial injects input, kills a boss, selects a
winning result, sets an ending or grants an achievement automatically.

Rondo prepares two Low/Underground throne records with three missions each,
excludes other occupied thrones, clears the QA copy's Arena bit and recomputes
the current-save checksum. This explicitly changes progression in the isolated
test copy; subsequent game saves there may retain it. Normal files are never
updated from that copy. The game itself must calculate ending 2 and unlock Arena.
Royale A/Funiculus seed only the observer's earlier path, excluding Solarium.
The final live stage, player input and successful result still have to be seen.
Another teleport/reset discards the simulated route history.

The game displays SIMULATED PREREQUISITES and reports the SDK Casual reason
qa_simulated_prerequisites. Activate your personal RecompLauncher draft test
before use; the pinned SDK cannot verify that website test state. These trials
diagnose final-condition/delivery behavior and do not validate complete routes
or the natural prerequisite progression. The online draft/review state was not
changed by this source update. All 51 stable IDs remain unchanged.

A private scripted engine probe prepared Rondo's prerequisites, skipped combat
in the probe only and let the game's own result code run. It computed ending 2
and unlocked Arena at state 17, stage 1, section 24, scene 0762A4 step 15.
The observer now retains an eligible observed Solarium win through that loader
commit, while rejecting loaded flags without an eligible win. This change also
applies to normal gameplay; it does not create retrospective awards.

Validation: source/persistence/SDK/QA/audio/menu checks passed. Synthetic route
trials grant nothing when prepared; a matching observed final result triggers
only the matching route. Reset discards history. Late Arena-commit cases include
loaded flags and wrong context rejection. Rondo RAM checks enforce isolation,
Original stage, valid save header and a bounded write set; route trials preserve
all game RAM. Native hidden F10 trials reached the Hard Solarium boss for all
three entries, recorded the expected route prefixes and showed the simulation
label. Scripted-fixture awards stayed blocked; normal/user files were unchanged.
These are development checks, not a human final-boss or online delivery test.


## ALPHA 7.9 Bion Mart direct boss arena

Bion Mart's intro enables a special actor projection, cleared by its normal
intro exit. The old QA shortcut interrupted that intro before cleanup. Physics
coordinates appeared valid, but the retained projection displaced sprites as
the player walked forward. Comparison renders with the byte retained/cleared
confirmed the cause. Every stage-4 QA destination now restores normal actor
projection before initializing its room. Synthetic coverage includes all seven
character IDs and the interior/storefront destinations. This does not claim a
general widescreen repair; added-margin sprite artifacts remain possible.

The isolated Bion Mart boss shortcut instead prepares both scenery transitions
and lands inside the final arena with a live boss. It retires approach waves,
places actual player slots toward the game's camera endpoints, allowing normal
tracking to stream the map before arrival. Identity, HP, progress/ending flags and achievement rules are preserved.
The final script loads its resources and spawns the boss normally. Arrival
requires a live boss actor; the shortcut never writes boss damage, a stage
clear, a winning result or an award. Its timeout is 3600 frames; other jumps
retain 1800. Arrival camera and player coordinates are logged for diagnosis.

Use F10 > Teleports > Bosses > Bion Mart in the assisted test profile. Wait for
preparation, play the live final fight and wait for successful results. This
shortcut does not test the approach waves or a complete natural stage.

Development checks: the production QA module reached a live final boss in
all four difficulties with 4:3 and 16:9 presentation (eight private engine
runs). Each continued for 1800 frames, including 1500 frames of continuous
Right followed by Left, with the player remaining in the arena. No post-arrival
game memory was changed in those movement probes. A separate private combat
fixture lowered enemy HP to one, used real attack inputs and observed the
game's own subsequent results and next stage. That fixture diagnoses the
shortcut/result path, not unassisted combat or online award delivery.
