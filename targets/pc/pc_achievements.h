/* SPDX-License-Identifier: GPL-3.0-or-later
 * Optional local-achievement prototype. It observes events; it never writes game memory.
 * Game-specific detectors live in pc_achievements_game.c. Keep this profile separate
 * from the game's save. The game adapter is experimental; see ACHIEVEMENTS_MAPPING.txt.
 */
#ifndef PC_ACHIEVEMENTS_H
#define PC_ACHIEVEMENTS_H

#include <stddef.h>
#include <stdint.h>

#define PC_ACH_MAX_RECORDS 128
#define PC_ACH_ID_MAX 48

typedef struct PcAchievementDef {
    const char *id;
    const char *event;
    const char *title;
    uint32_t target;
    int enabled;                /* false for inactive design candidates */
} PcAchievementDef;

typedef struct PcAchievementRecord {
    char id[PC_ACH_ID_MAX + 1];
    uint32_t progress;
    uint64_t unlocked_at;
} PcAchievementRecord;

typedef void (*PcAchievementNotice)(const PcAchievementDef *, void *);

typedef struct PcAchievements {
    const PcAchievementDef *defs;
    size_t def_count, record_count;
    PcAchievementRecord records[PC_ACH_MAX_RECORDS];
#ifdef __linux__
    char file[2048], temporary[2052];
    int lock_fd;
#else
    wchar_t file[2048], temporary[2052];
    void *lock;
#endif
    PcAchievementNotice live_event; /* after durable storage; also for live re-earns */
    PcAchievementNotice notice;
    void *notice_data;
    int open, assisted;
    char error[160];
} PcAchievements;

/* Windows, UTF-8 path. The parent directory must exist. One writer per profile.
 * Invalid/unsupported profiles are refused without changing their bytes.
 * Opening an existing profile never emits an unlock notice.
 */
int pc_achievements_open(PcAchievements *, const PcAchievementDef *, size_t,
                         const char *path, PcAchievementNotice, void *);
void pc_achievements_close(PcAchievements *);

/* Sticky for this process: switching cheats off does not restore eligibility.
 * A fresh, clean process may earn the achievements normally.
 */
void pc_achievements_assisted(PcAchievements *);

/* One live gameplay event, never a loaded-save/import/test observation.
 * historical != 0 refuses it; timestamp must be nonzero. Returns the number
 * unlocked, zero for no unlock, or -1 on a storage error. Notify only after
 * durable storage succeeded. Repeated events cannot unlock an achievement twice.
 */
int pc_achievements_event(PcAchievements *, const char *event, int historical, uint64_t timestamp);
/* A set of events from one frame: persist once, then notify every new unlock.
 * Duplicate event names in the set are counted once. */
int pc_achievements_events(PcAchievements *, const char *const *events, size_t count, int historical, uint64_t timestamp);
const PcAchievementRecord *pc_achievements_find(const PcAchievements *, const char *id);

#endif
