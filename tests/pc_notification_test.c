/* SPDX-License-Identifier: GPL-3.0-or-later
 * Device-only notification regression test. The supplied PCM is external media,
 * never embedded in the code or used as an achievement/profile event. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define PC_AUDIO_NO_SDL
#include "pc_audio.c"

#define CHECK(c) do { if (!(c)) { fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #c); return 1; } } while (0)
int main(int argc, char **argv)
{
    FILE *f;
    long bytes;
    uint32_t n, i;
    int16_t *pcm, *out;
    char error[80];
    CHECK(argc == 2);
    f = fopen(argv[1], "rb"); CHECK(f);
    fseek(f, 0, SEEK_END); bytes = ftell(f); rewind(f);
    CHECK(bytes > 0 && bytes % 4 == 0);
    n = (uint32_t)bytes / 4;
    pcm = malloc(bytes); out = calloc((size_t)n + 512, 4); CHECK(pcm && out);
    CHECK(fread(pcm, 1, bytes, f) == (size_t)bytes); fclose(f);
    CHECK(pc_audio_set_notification(NULL, n) == -1);
    CHECK(pc_audio_set_notification(pcm, n) == 0);
    CHECK(pc_audio_open("test", 100, error, sizeof(error)) == 0);
    CHECK(pc_audio_set_notification(pcm, n) == -1); /* immutable while open */
    pc_audio_pull(out, 256);
    for (i = 0; i < 512; i++) CHECK(out[i] == 0); /* no startup autoplay */
    pc_audio_play_notification();
    pc_audio_pull(out, n + 32);
    CHECK(!memcmp(out, pcm, bytes)); /* every decoded sample, both channels */
    for (i = n * 2; i < (n + 32) * 2; i++) CHECK(out[i] == 0);
    pc_audio_pull(out, 256);
    for (i = 0; i < 512; i++) CHECK(out[i] == 0); /* no repeat */
    pc_audio_play_notification(); pc_audio_pull(out, 256);
    CHECK(!memcmp(out, pcm, 256 * 4));
    pc_audio_play_notification(); pc_audio_pull(out, 256);
    CHECK(!memcmp(out, pcm, 256 * 4)); /* a new notice starts at the beginning */
    pc_audio_set_volume(25); pc_audio_play_notification(); pc_audio_pull(out, n);
    for (i = 0; i < n * 2; i++) CHECK(out[i] == to_s16(pcm[i] * 0.25f));
    pc_audio_set_volume(100); pc_audio_toggle_mute();
    pc_audio_play_notification(); pc_audio_pull(out, n + 32);
    for (i = 0; i < (n + 32) * 2; i++) CHECK(out[i] == 0);
    pc_audio_toggle_mute(); pc_audio_pull(out, 256);
    for (i = 0; i < 512; i++) CHECK(out[i] == 0); /* unmute doesn't replay */
    /* With gameplay present, the overlay is added through the normal saturator. */
    {
        int16_t base[2 * 4096]; unsigned clipped = 0;
        for (i = 0; i < 2 * 4096; i++) base[i] = 32000;
        pc_audio_push(base, 4096); pc_audio_pull(out, 256);
        pc_audio_play_notification();
        for (uint32_t at = 0; at < n; at += 256) {
            uint32_t take = n - at < 256 ? n - at : 256;
            pc_audio_push(base, take); pc_audio_pull(out, take);
            for (i = 0; i < take * 2; i++) if (out[i] == 32767) clipped++;
        }
        CHECK(clipped > 100);
    }
    pc_audio_close();
    free(pcm); free(out);
    printf("PASS: %u stereo pairs; exact sound, once-only playback, restart, volume, mute and saturating gameplay mix\n", n);
    return 0;
}
