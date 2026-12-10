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
