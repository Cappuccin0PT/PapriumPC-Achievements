/* SPDX-License-Identifier: GPL-3.0-or-later
 * Exercise the production WAV loader and notice trigger without speakers,
 * gameplay or any achievement-profile writes. Unused UI is discarded at link. */
#define PC_AUDIO_NO_SDL
#include "pc_frontend.c"
#include "pc_audio.c"
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #c); return 1; } } while (0)
int main(int argc, char **argv)
{
    char error[80];
    int16_t *out;
    CHECK(argc == 2);
    wide(argv[1], program, PATHN);
    enabled = 1; definition_count = 51;
    load_notice_sound();
    CHECK(notice_pcm && notification_length > 0);
    uint32_t n = notification_length;
    out = calloc((size_t)n, 4); CHECK(out);
    CHECK(pc_audio_open("test", 100, error, sizeof(error)) == 0);
    pc_frontend_notice(0); pc_audio_pull(out, n);
    for (uint32_t i = 0; i < n * 2; i++) CHECK(out[i] == 0); /* preview stays silent */
    started = 1;
    pc_frontend_notice(0); pc_audio_pull(out, n);
    CHECK(!memcmp(out, notice_pcm, n * 4)); /* actual loaded file reaches output */
    pc_frontend_notice(999); pc_audio_pull(out, n);
    for (uint32_t i = 0; i < n * 2; i++) CHECK(out[i] == 0);
    pc_audio_pull(out, n);
    for (uint32_t i = 0; i < n * 2; i++) CHECK(out[i] == 0); /* visual redraw cannot repeat it */
    pc_audio_close(); free(out); SDL_FreeWAV(notice_pcm);
    puts("PASS: production asset loader and notice-to-audio path; silent preview and invalid IDs");
    return 0;
}
