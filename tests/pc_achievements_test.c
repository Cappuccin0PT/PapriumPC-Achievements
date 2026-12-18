/* SPDX-License-Identifier: GPL-3.0-or-later
 * Synthetic events only. No ROM, generated game code, or real player save.
 */
#include "pc_achievements.h"
#ifdef __linux__
#include <sys/stat.h>
#include <unistd.h>
#define CreateDirectoryW(path, ignored) (mkdir(path, 0700)==0)
#define RemoveDirectoryW(path) (rmdir(path)==0)
#else
#include <windows.h>
#endif
#include <assert.h>
#include <stdio.h>
#include <string.h>

static int notices;
static int live_events;
static void live(const PcAchievementDef *d, void *data) { (void)d; (void)data; ++live_events; }
static void notice(const PcAchievementDef *d, void *data) { (void)d; (void)data; ++notices; }
static const PcAchievementDef defs[] = {
    {"test_first", "test_step", "Synthetic first step", 1, 1},
    {"test_three", "test_step", "Synthetic three steps", 3, 1},
    {"draft", "unverified", "Unverified detector", 1, 0}
};

int main(int argc, char **argv)
{
    PcAchievements a, b;
    char path[2048], bad[2048], text[256];
    FILE *f;
    assert(argc == 2);
    snprintf(path, sizeof(path), "%s/profile.dat", argv[1]);
    snprintf(bad, sizeof(bad), "%s/corrupt.dat", argv[1]);
    assert(pc_achievements_open(&a, defs, 3, path, notice, NULL) == 0);
    assert(pc_achievements_open(&b, defs, 3, path, notice, NULL) == -1); /* one writer */
    assert(pc_achievements_event(&a, "test_step", 1, 10) == 0); /* loaded save */
    assert(pc_achievements_event(&a, "test_step", 0, 0) == 0);
    assert(a.record_count == 0);
    assert(pc_achievements_event(&a, "unverified", 0, 10) == 0);
    assert(pc_achievements_event(&a, "test_step", 0, 10) == 1);
    assert(notices == 1);
    assert(pc_achievements_event(&a, "test_step", 0, 20) == 0);
    assert(pc_achievements_find(&a, "test_three")->progress == 2);
    pc_achievements_close(&a);
    assert(pc_achievements_open(&a, defs, 3, path, notice, NULL) == 0);
    assert(notices == 1); /* reading a save never re-awards */
    assert(pc_achievements_find(&a, "test_first")->unlocked_at == 10);
    assert(pc_achievements_event(&a, "test_step", 0, 30) == 1);
    assert(notices == 2);
    assert(pc_achievements_event(&a, "test_step", 0, 40) == 0);
    pc_achievements_assisted(&a);
    assert(pc_achievements_event(&a, "test_step", 0, 50) == 0);
    pc_achievements_close(&a);

    /* Unknown records survive upgrades rather than being silently erased. */
    f = fopen(path, "ab"); assert(f);
    fputs("future_id 4 99\n", f); fclose(f);
    assert(pc_achievements_open(&a, defs, 3, path, notice, NULL) == 0);
    assert(pc_achievements_find(&a, "future_id")->unlocked_at == 99);
    pc_achievements_close(&a);

    /* A later version adds a definition and writes the file; the unknown id remains. */
    {
        PcAchievementDef next[] = {{"test_later", "test_later", "A later version", 1, 1}};
        assert(pc_achievements_open(&a, next, 1, path, notice, NULL) == 0);
        assert(pc_achievements_event(&a, "test_later", 0, 70) == 1);
        pc_achievements_close(&a);
        assert(pc_achievements_open(&a, defs, 3, path, notice, NULL) == 0);
        assert(pc_achievements_find(&a, "future_id")->unlocked_at == 99);
        assert(pc_achievements_find(&a, "test_first")->unlocked_at == 10);
        pc_achievements_close(&a);
    }

    f = fopen(bad, "wb"); assert(f); fputs("NOT A PROFILE\n", f); fclose(f);
    assert(pc_achievements_open(&a, defs, 3, bad, notice, NULL) == -1);
    f = fopen(bad, "rb"); assert(f); assert(fgets(text, sizeof(text), f)); fclose(f);
    assert(!strcmp(text, "NOT A PROFILE\n"));

    /* Storage failure rolls back in-memory counters and emits no success notice. */
    snprintf(path, sizeof(path), "%s/failure.dat", argv[1]);
    assert(pc_achievements_open(&a, defs, 3, path, notice, NULL) == 0);
    assert(CreateDirectoryW(a.temporary, NULL));
    assert(pc_achievements_event(&a, "test_step", 0, 60) == -1);
    assert(a.record_count == 0 && notices == 3);
    assert(RemoveDirectoryW(a.temporary));
    pc_achievements_assisted(&a);
    assert(pc_achievements_event(&a, "test_step", 0, 60) == 0);
    pc_achievements_close(&a);

    /* UTF-8 filenames go through the wide-character Windows APIs. */
    snprintf(path, sizeof(path), "%s/prova_\xC3\xA7.dat", argv[1]);
    assert(pc_achievements_open(&a, defs, 3, path, notice, NULL) == 0);
    assert(pc_achievements_event(&a, "test_step", 0, 80) == 1);
    pc_achievements_close(&a);
    assert(pc_achievements_open(&a, defs, 3, path, notice, NULL) == 0);
    assert(pc_achievements_find(&a, "test_first")->unlocked_at == 80);
    pc_achievements_close(&a);

    /* A negative number is corruption, not an unsigned timestamp. */
    f = fopen(bad, "wb"); assert(f);
    fputs("PAPRIUM_LOCAL_ACHIEVEMENTS 1\ntest_first 1 -1\n", f); fclose(f);
    assert(pc_achievements_open(&a, defs, 3, bad, notice, NULL) == -1);
    /* A finale can award several objectives together. Duplicate events count once,
       and a failed batch must roll back every record before any notice. */
    {
        const char *events[] = {"test_step", "test_step"};
        int previous_notices = notices;
        snprintf(path, sizeof(path), "%s/batch.dat", argv[1]);
        assert(pc_achievements_open(&a, defs, 3, path, notice, NULL) == 0);
        a.live_event = live;
        assert(CreateDirectoryW(a.temporary, NULL));
        assert(pc_achievements_events(&a, events, 2, 0, 90) == -1);
        assert(a.record_count == 0 && notices == previous_notices);
        assert(live_events == 0); /* no SDK success on failed persistence */
        assert(RemoveDirectoryW(a.temporary));
        assert(pc_achievements_events(&a, events, 2, 0, 90) == 1);
        assert(pc_achievements_find(&a, "test_three")->progress == 1);
        assert(live_events == 1); /* the target-three objective is not earned yet */
        assert(pc_achievements_event(&a, "test_step", 1, 91) == 0);
        assert(live_events == 1);
        assert(pc_achievements_event(&a, "test_step", 0, 92) == 0);
        assert(live_events == 2); /* a fresh re-earn is visible to the bridge */
        assert(pc_achievements_event(&a, "test_step", 0, 93) == 1);
        assert(live_events == 4); /* both target-one and target-three now earned */
        pc_achievements_assisted(&a);
        assert(pc_achievements_event(&a, "test_step", 0, 94) == 0);
        assert(live_events == 4);
        pc_achievements_close(&a);
    }
    puts("PASS: persistence, once-only unlocks, historical/assisted/draft exclusion, exclusive writer, corruption preservation, storage failure rollback");
    return 0;
}
