/* SPDX-License-Identifier: GPL-3.0-or-later
 * Separate, opt-in foundation for local achievements. No network or game data.
 */
#include "pc_achievements.h"
#ifdef __linux__
#include <sys/file.h>
#include <fcntl.h>
#include <unistd.h>
#else
#include <windows.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

static int fail(PcAchievements *a, const char *why)
{
    snprintf(a->error, sizeof(a->error), "%s", why);
    return -1;
}

static int valid_id(const char *id)
{
    size_t i, n = id ? strlen(id) : 0;
    if (!n || n > PC_ACH_ID_MAX) return 0;
    for (i = 0; i < n; ++i)
        if (!(id[i] >= 'a' && id[i] <= 'z') && !(id[i] >= '0' && id[i] <= '9') && id[i] != '_') return 0;
    return 1;
}

static int record_index(const PcAchievements *a, const char *id)
{
    size_t i;
    for (i = 0; i < a->record_count; ++i)
        if (!strcmp(a->records[i].id, id)) return (int)i;
    return -1;
}

const PcAchievementRecord *pc_achievements_find(const PcAchievements *a, const char *id)
{
    int i = a && id ? record_index(a, id) : -1;
    return i < 0 ? NULL : &a->records[i];
}

static int load(PcAchievements *a)
{
    char line[180], id[PC_ACH_ID_MAX + 1];
    char *p, *end;
    unsigned long long progress, unlocked;
    FILE *f;
#ifdef __linux__
    f = fopen(a->file, "rb");
    if (!f && errno == ENOENT) return 0;
#else
    DWORD attrs = GetFileAttributesW(a->file);
    if (attrs == INVALID_FILE_ATTRIBUTES) {
        DWORD e = GetLastError();
        return e == ERROR_FILE_NOT_FOUND ? 0 : fail(a, "Cannot inspect the local achievement profile.");
    }
    f = _wfopen(a->file, L"rb");
#endif
    if (!f) return fail(a, "Cannot read the local achievement profile.");
    if (!fgets(line, sizeof(line), f) || strcmp(line, "PAPRIUM_LOCAL_ACHIEVEMENTS 1\n")) goto corrupt;
    while (fgets(line, sizeof(line), f)) {
        if (!strchr(line, '\n') || a->record_count == PC_ACH_MAX_RECORDS) goto corrupt;
        p = strchr(line, ' ');
        if (!p || (size_t)(p - line) > PC_ACH_ID_MAX) goto corrupt;
        memcpy(id, line, (size_t)(p - line));
        id[p - line] = 0;
        if (!valid_id(id) || record_index(a, id) >= 0) goto corrupt;
        ++p;
        if (*p < '0' || *p > '9') goto corrupt;
        errno = 0;
        progress = strtoull(p, &end, 10);
        if (errno || progress > UINT32_MAX || *end != ' ') goto corrupt;
        p = end + 1;
        if (*p < '0' || *p > '9') goto corrupt;
        errno = 0;
        unlocked = strtoull(p, &end, 10);
        if (errno || unlocked > INT64_MAX || *end != '\n' || end[1] || (unlocked && !progress)) goto corrupt;
        strcpy(a->records[a->record_count].id, id);
        a->records[a->record_count].progress = (uint32_t)progress;
        a->records[a->record_count++].unlocked_at = (uint64_t)unlocked;
    }
    if (ferror(f)) goto corrupt;
    fclose(f);
    return 0;
corrupt:
    fclose(f);
    return fail(a, "Profile is invalid or from another version; it was left unchanged.");
}

static int store(PcAchievements *a)
{
    char data[16384];
    size_t i, used = 0;
#ifdef __linux__
    int fd;
#else
    DWORD written;
    HANDLE f;
#endif
    used = (size_t)snprintf(data, sizeof(data), "PAPRIUM_LOCAL_ACHIEVEMENTS 1\n");
    for (i = 0; i < a->record_count; ++i) {
        int n = snprintf(data + used, sizeof(data) - used, "%s %u %llu\n", a->records[i].id,
                         (unsigned)a->records[i].progress, (unsigned long long)a->records[i].unlocked_at);
        if (n < 0 || (size_t)n >= sizeof(data) - used) return fail(a, "Local profile exceeds its storage limit.");
        used += (size_t)n;
    }
    /* A fixed temporary path is safe while the exclusive profile lock is held.
       Recovery after a crash uses the old complete file, never this temporary. */
#ifdef __linux__
    fd = open(a->temporary, O_WRONLY | O_CREAT | O_TRUNC | O_NOFOLLOW, 0600);
    if (fd < 0) return fail(a, "Cannot create achievement profile.");
    int ok = write(fd, data, used) == (ssize_t)used && !fsync(fd);
    if (close(fd) || !ok || rename(a->temporary, a->file)) {
        unlink(a->temporary);
        return fail(a, "Cannot save achievement profile.");
    }
#else
    f = CreateFileW(a->temporary, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) return fail(a, "Cannot create a temporary achievement profile.");
    if (!WriteFile(f, data, (DWORD)used, &written, NULL) || written != used || !FlushFileBuffers(f)) {
        CloseHandle(f);
        DeleteFileW(a->temporary);
        return fail(a, "Cannot flush the achievement profile; no unlock was awarded.");
    }
    if (!CloseHandle(f)) {
        DeleteFileW(a->temporary);
        return fail(a, "Cannot close the achievement profile; no unlock was awarded.");
    }
    if (!MoveFileExW(a->temporary, a->file, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        DeleteFileW(a->temporary);
        return fail(a, "Cannot replace the achievement profile; no unlock was awarded.");
    }
#endif
    return 0;
}

int pc_achievements_open(PcAchievements *a, const PcAchievementDef *defs, size_t count,
                         const char *path, PcAchievementNotice notice, void *data)
{
    size_t i, j;
#ifdef __linux__
    char lockpath[2056];
#else
    wchar_t lockpath[2056];
#endif
    memset(a, 0, sizeof(*a));
    if (!defs || !count || count > PC_ACH_MAX_RECORDS || !path || !*path) return fail(a, "Invalid achievement setup.");
    for (i = 0; i < count; ++i) {
        if (!valid_id(defs[i].id) || !valid_id(defs[i].event) || !defs[i].target || !defs[i].title)
            return fail(a, "Invalid achievement definition.");
        for (j = 0; j < i; ++j)
            if (!strcmp(defs[i].id, defs[j].id)) return fail(a, "Duplicate achievement id.");
    }
#ifdef __linux__
    if (strlen(path) >= sizeof a->file) return fail(a, "Profile path too long.");
    strcpy(a->file, path);
    snprintf(a->temporary, sizeof a->temporary, "%s.tmp", path);
    snprintf(lockpath, sizeof lockpath, "%s.lock", path);
    a->lock_fd = open(lockpath, O_CREAT | O_RDWR | O_CLOEXEC | O_NOFOLLOW, 0600);
    if (a->lock_fd < 0 || flock(a->lock_fd, LOCK_EX | LOCK_NB)) {
        if (a->lock_fd >= 0) close(a->lock_fd);
        return fail(a, "Profile is busy or cannot be written.");
    }
    a->open = 1;
#else
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1, a->file, 2048)) return fail(a, "Invalid UTF-8 profile path.");
    swprintf(a->temporary, 2052, L"%ls.tmp", a->file);
    swprintf(lockpath, 2056, L"%ls.lock", a->file);
    a->lock = CreateFileW(lockpath, GENERIC_WRITE, 0, NULL, OPEN_ALWAYS,
                          FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE, NULL);
    if (a->lock == INVALID_HANDLE_VALUE) {
        a->lock = NULL;
        return fail(a, "Profile is busy or its folder cannot be written.");
    }
#endif
    a->defs = defs;
    a->def_count = count;
    a->notice = notice;
    a->notice_data = data;
    if (load(a)) {
        pc_achievements_close(a);
        return -1;
    }
    a->open = 1;
    return 0;
}

void pc_achievements_close(PcAchievements *a)
{
#ifdef __linux__
    if (a->open) close(a->lock_fd);
#else
    if (a->lock) CloseHandle((HANDLE)a->lock);
    a->lock = NULL;
#endif
    a->open = 0;
}

void pc_achievements_assisted(PcAchievements *a) { a->assisted = 1; }

int pc_achievements_events(PcAchievements *a, const char *const *events, size_t count, int historical, uint64_t timestamp)
{
    PcAchievementRecord before[PC_ACH_MAX_RECORDS];
    size_t i, j, old_count;
    int unlocked[PC_ACH_MAX_RECORDS], n = 0, changed = 0;
    a->error[0] = 0;
    if (!a->open) return fail(a, "Achievement profile is not open.");
    if (!events || !count || historical || a->assisted || !timestamp) return 0;
    if (count > PC_ACH_MAX_RECORDS) return fail(a, "Too many simultaneous achievement events.");
    memcpy(before, a->records, sizeof(before));
    old_count = a->record_count;
    for (i = 0; i < a->def_count; ++i) {
        const PcAchievementDef *d = &a->defs[i];
        PcAchievementRecord *r;
        int k, matches = 0;
        for (j = 0; j < count; ++j)
            if (events[j] && !strcmp(d->event, events[j])) matches = 1;
        if (!d->enabled || !matches) continue;
        k = record_index(a, d->id);
        if (k < 0) {
            if (a->record_count == PC_ACH_MAX_RECORDS) goto full;
            k = (int)a->record_count++;
            memset(&a->records[k], 0, sizeof(a->records[k]));
            strcpy(a->records[k].id, d->id);
        }
        r = &a->records[k];
        if (r->unlocked_at) continue;
        if (r->progress < d->target) ++r->progress;
        if (r->progress >= d->target) {
            r->unlocked_at = timestamp;
            unlocked[n++] = (int)i;
        }
        changed = 1;
    }
    if (changed && store(a)) goto rollback;
    if (a->live_event) for (i = 0; i < a->def_count; ++i) {
        const PcAchievementRecord *earned = pc_achievements_find(a, a->defs[i].id);
        if (!a->defs[i].enabled || !earned || !earned->unlocked_at) continue;
        for (j = 0; j < count; ++j) if (events[j] && !strcmp(a->defs[i].event, events[j])) {
            a->live_event(&a->defs[i], a->notice_data);
            break;
        }
    }
    for (i = 0; i < (size_t)n; ++i)
        if (a->notice) a->notice(&a->defs[unlocked[i]], a->notice_data);
    return n;
full:
    fail(a, "Profile is full; existing and future achievement records were preserved.");
rollback:
    memcpy(a->records, before, sizeof(before));
    a->record_count = old_count;
    return -1;
}

int pc_achievements_event(PcAchievements *a, const char *event, int historical, uint64_t timestamp)
{
    return pc_achievements_events(a, &event, 1, historical, timestamp);
}
