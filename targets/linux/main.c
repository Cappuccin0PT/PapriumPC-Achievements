// Copyright (C) 2026 Marsupial Solutions LLC (machine startup adapted from pc_main.c)
// SPDX-License-Identifier: GPL-3.0-or-later
#include <SDL3/SDL.h>
#include <openssl/sha.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "frontend.h"
#include "video.h"
#include "pc_wide.h"
#include "pc_brain.h"
#include "pt_rt.h"
#include "pc_clock.h"
#include "pc_vdp.h"
#include "pr_local.h"
#include "pc_cart.h"
#include "pc_fiber.h"
#include "pc_io.h"
#include "pc_addons.h"
#include "pc_z80.h"
#include "pc_mix.h"
#include "pc_sound.h"

PtCtx pc_ctx;
static PcFrame frame;
static PcPicture picture;
static PrMemory render_memory;
static SDL_Window *window;
static SDL_Renderer *renderer;
static int reset_request;
static void apply_controls(void);
static u32 vectors(PtCtx *c);
static PrWideMap wide_map;
static SDL_AudioStream *audio;
static unsigned limit, frames, visible;
static int done, failed, video_test;
static uint64_t deadline, audio_frames;
static int peak;
static unsigned input;
static bool suppress;
static const char *data_dir;

void pt_watch_hit(int index) { (void)index; }
void pc_machine_frame_start(uint32_t n) { pc_vdp_frame_start(n); }

static void push(const int16_t *samples, uint32_t count) {
    if (video_test)
        for (uint32_t i = 0; i < 2 * count; i++) {
            int value = abs((int)samples[i]);
            if (value > peak)
                peak = value;
        }
    if (SDL_GetAudioStreamQueued(audio) < 19200) {
        if (SDL_PutAudioStreamData(audio, samples, count * 4))
            audio_frames += count;
        else
            failed = 1;
    }
}

static int open_window(void) {
    if (!SDL_Init(SDL_INIT_VIDEO))
        return 0;
    if (!SDL_InitSubSystem(SDL_INIT_GAMEPAD))
        fprintf(stderr, "Gamepads: %s\n", SDL_GetError());
    int requested = settings.renderer;
    for (int i = 0; i < 3 && !renderer; i++) {
        int id = (requested + i) % 3;
        SDL_WindowFlags flags = id == 0 ? SDL_WINDOW_VULKAN : id == 1 ? SDL_WINDOW_OPENGL : 0;
        window = SDL_CreateWindow("Paprium | Linux", 1280, 720, flags | SDL_WINDOW_RESIZABLE);
        if (window)
            renderer = SDL_CreateRenderer(window, drivers[id]);
        if (window && !renderer) {
            SDL_DestroyWindow(window);
            window = NULL;
        }
    }
    if (!renderer)
        return 0;
    if (local.fullscreen)
        SDL_SetWindowFullscreen(window, true);
    if (!SDL_SetRenderVSync(renderer, settings.vsync))
        settings.vsync = 0;
    printf("Renderer: %s\n", SDL_GetRendererName(renderer));
    SDL_AudioSpec spec = {SDL_AUDIO_S16, 2, 48000};
    if (SDL_InitSubSystem(SDL_INIT_AUDIO))
        audio = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, NULL, NULL);
    if (audio) {
        pc_mix_to_device(push);
        printf("Audio: %s, 48000 Hz stereo\n", SDL_GetCurrentAudioDriver());
    } else
        fprintf(stderr, "Audio unavailable: %s\n", SDL_GetError());
    return 1;
}

static void present(void) {
    SDL_Event e;
    bool pause = false;
    while (SDL_PollEvent(&e)) {
        devices_event(&e);
        if (e.type == SDL_EVENT_QUIT)
            done = 1;
        if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat &&
            (e.key.scancode == SDL_SCANCODE_ESCAPE || e.key.scancode == SDL_SCANCODE_F10))
            pause = true;
        if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN && e.gbutton.button == SDL_GAMEPAD_BUTTON_BACK)
            pause = true;
    }
    if (pause && !done && !limit) {
        int action = launcher(window, renderer, audio, true, 0);
        if (!action)
            done = 1;
        if (action == SOFT_RESET || (action == CONSOLE_RESET && !pc_cart_holding())) {
            if (action != SOFT_RESET || profile_save())
                reset_request = action;
        }
        if (action == PAUSE_GAME) {
            if (audio)
                SDL_PauseAudioStreamDevice(audio);
            SDL_SetWindowTitle(window, "Paprium | Pause");
            if (video_draw(renderer, &picture))
                pause_overlay(renderer);
            while (SDL_WaitEvent(&e)) {
                devices_event(&e);
                if (e.type == SDL_EVENT_QUIT) {
                    done = 1;
                    break;
                }
                if ((e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) ||
                    e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN || e.type == SDL_EVENT_MOUSE_BUTTON_DOWN)
                    break;
            }
            SDL_SetWindowTitle(window, "Paprium | Linux");
            if (audio)
                SDL_ResumeAudioStreamDevice(audio);
        }
        if (reset_request != SOFT_RESET)
            apply_controls();
        suppress = true;
        deadline = 0;
    }
    input = 0;
    unsigned held = 0;
    pc_io_set_present(2, device_name(2) != NULL);
    for (int i = 0; i < 3; i++) {
        unsigned buttons = devices_read(i);
        held |= buttons;
        if (suppress || limit)
            buttons = 0;
        input |= buttons;
        pc_io_set_pad(i, buttons);
    }
    if (!held)
        suppress = false;
    if (!video_draw(renderer, &picture)) {
        fprintf(stderr, "%s\n", SDL_GetError());
        failed = done = 1;
    }
    notices(renderer);
    if (!SDL_RenderPresent(renderer))
        failed = done = 1;
    uint64_t now = pc_fiber_host_time();
    if (now > deadline + 100000000)
        deadline = now;
    deadline += PC_MCLK_FRAME * 1000000000ull / 53693175;
    if (deadline > now)
        SDL_DelayPrecise(deadline - now);
}

void pc_machine_frame_end(uint32_t n) {
    (void)n;
    pc_cart_run_to(pc_clock_now());
    pc_sound_frame_end(pc_tick_position());
    PrOptions opts = {.limits = settings.limits ? PR_LIMITS_CART : PR_LIMITS_NONE};
    if (settings.wide && pt_mem_r8(pt_ram, 0x98dc) == 6) {
        uint32_t bytes;
        const uint8_t *workspace = pc_cart_workspace(&bytes);
        if (pc_wide_prepare(&wide_map, pt_ram, workspace, bytes)) {
            opts.wide_background = 1;
            opts.wide_map = &wide_map;
        }
    }
    pr_render_kept(&frame, &opts, &render_memory, &picture);
    ++frames;
    if (!limit)
        profile_frame(input);
    if (renderer)
        present();
    if (limit) {
        for (unsigned y = 0; y < picture.height; ++y)
            if (picture.width > 1 && memcmp(picture.rgb[y], picture.rgb[y] + 1, (picture.width - 1) * 4)) {
                ++visible;
                break;
            }
        if (frames >= limit)
            done = 1;
    }
    if (pc_cart_fatal_count())
        failed = done = 1;
    if (done || reset_request)
        pc_tick_stop_request();
}

static u32 restart(PtCtx *c) {
    memset(&render_memory, 0, sizeof render_memory);
    pc_vdp_reset();
    pc_io_reset();
    pc_addons_reset();
    pc_z80_reset();
    pc_tick_reset_handlers();
    while (pc_cart_holding() && !done && !reset_request) {
        pc_clock_stall(PC_MCLK_LINE);
        pc_tick_run_events();
        pc_cart_run_to(pc_clock_now());
    }
    pc_clock_stall(0);
    return vectors(c);
}
static u32 vectors(PtCtx *c) {
    uint32_t bytes;
    pt_low_ram = pc_cart_low(&bytes);
    pt_low_ram_end = bytes;
    pt_low_from_ram = memcmp(pt_low_ram, pt_rom, bytes) != 0;
    memset(c, 0, sizeof *c);
    c->imask = 7;
    pc_tick_stop_clear();
    A(7) = IMG_R32(0);
    return IMG_R32(4);
}

static void apply_controls(void) {
    pc_io_set_present(2, device_name(2) != NULL);
    for (int i = 0; i < 3; i++)
        pc_io_set_three_button(i, !settings.six[i]);
    pc_scum_set_cheats(cheats());
    PcArcade active;
    pc_scum_arcade_at_start(&active);
    active.stage = settings.arcade.stage;
    pc_scum_set_arcade(&active);
    if (cheats() || (active.stage && (active.mode == PC_ARCADE_ON || active.mode == PC_ARCADE_MULTIPLAYER)))
        profile_assist();
}

void pc_sha256_hex(const void *data, size_t bytes, char out[65]) {
    unsigned char hash[32];
    SHA256(data, bytes, hash);
    for (int i = 0; i < 32; i++)
        sprintf(out + 2 * i, "%02x", hash[i]);
}

static u32 power_on(PcCartConfig *cart, bool reset) {
    if (reset) {
        pc_scum_restore_stage();
        if (audio)
            SDL_ClearAudioStream(audio);
        pc_mix_power_cycle();
        if (audio)
            pc_mix_to_device(push);
        profile_reset();
        memset(&frame, 0, sizeof frame);
        memset(&render_memory, 0, sizeof render_memory);
        cart->save = local.save;
        cart->save_size = sizeof local.save;
    }
    input = 0;
    suppress = true;
    deadline = 0;
    pc_clock_reset();
    pc_tick_init();
    pc_tick_set_stack_floor(0);
    pc_vdp_reset();
    PcMachine mach;
    pc_console_machine(&settings.console, &mach);
    if (settings.console.cpumate && mach.cpumate_unit && !pc_brain_ready()) {
        char why[1024], *path = NULL;
        SDL_asprintf(&path, "%s%s", SDL_GetBasePath(), PC_BRAIN_DEFAULT);
        if (!path || pc_brain_load(path, why, sizeof why)) {
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "CPU MATE",
                                     path && why[0] ? why : "little_man_firmware.bin unavailable", window);
        }
        SDL_free(path);
    }
    pc_addons_configure(&settings.console);
    pc_addons_power_on();
    pc_io_reset();
    pc_z80_reset();
    cart->options = (cart->options & ~PC_MODEL_BITS_MASK) | mach.model;
    pc_cart_boot(cart);
    pc_cart_copy_boot_page(pt_rom, 0x10000);
    pt_switches = pt_switches_next = 0;
    pc_scum_start(cheats(), &settings.arcade, 0);
    apply_controls();
    pt_irq_level = 0;
    pt_low_from_ram = 0;
    pt_reset(&pc_ctx);
    printf("%s console=%d CD=%d 32X=%d CPU MATE=%d arcade=%d\n", reset ? "Soft Reset" : "Boot", mach.console,
           mach.unit, mach.x32, pc_addons_brain_ready(), settings.arcade.mode);
    return IMG_R32(4);
}

// Console reset timing follows pc_main.c. Keep the cartridge, VDP, RAM and I/O alive.
static u32 warm_reset(PtCtx *c) {
    uint64_t start = pc_clock_now(), z80 = start + 34364;
    uint64_t release = ((start * 2) / 32768 + 31) * 32768 / 2;
    bool held = false;
    profile_reset();
    pc_tick_set_stack_floor((uintptr_t)__builtin_frame_address(0) - (2u << 20));
    pc_cart_console_reset(start);
    while (!done && (pc_clock_now() < release || pc_cart_console_reset_pending())) {
        uint64_t now = pc_clock_now(), step = PC_MCLK_LINE;
        if (!held && z80 > now && z80 - now < step)
            step = z80 - now;
        pc_clock_stall(step);
        pc_tick_run_events();
        pc_cart_run_to(pc_clock_now());
        if (!held && pc_clock_now() >= z80) {
            pc_z80_console_reset();
            held = true;
        }
    }
    pc_clock_stall(0);
    pc_tick_reset_handlers();
    printf("Console Reset at frame %u\n", frames);
    return vectors(c);
}

static SDL_AtomicInt selected;
static char *selection;
static void SDLCALL chosen_rom(void *unused, const char *const *files, int filter) {
    (void)unused;
    (void)filter;
    if (files && files[0])
        selection = SDL_strdup(files[0]);
    SDL_SetAtomicInt(&selected, 1);
}

static const char *choose_rom(void) {
    static const SDL_DialogFileFilter filter = {"Paprium", "bin;md;gen"};
    if (!SDL_Init(SDL_INIT_VIDEO))
        return NULL;
    SDL_ShowOpenFileDialog(chosen_rom, NULL, NULL, &filter, 1, NULL, false);
    while (!SDL_GetAtomicInt(&selected)) {
        SDL_PumpEvents();
        SDL_Delay(20);
    }
    return selection;
}

int main(int argc, char **argv) {
    data_dir = getenv("RECOMPLAUNCHER_DATA");
    const char *rom = NULL;
    bool browse = false;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--frontend-data") && i + 1 < argc)
            data_dir = argv[++i];
        else if (!strcmp(argv[i], "--frontend"))
            continue;
        else if (!strcmp(argv[i], "--select-rom"))
            browse = true;
        else if ((!strcmp(argv[i], "--test-video") || !strcmp(argv[i], "--headless")) && i + 1 < argc) {
            video_test = !strcmp(argv[i], "--test-video");
            char *end;
            long n = strtol(argv[++i], &end, 10);
            if (*end || n < 1 || n > 10000000)
                return 2;
            limit = n;
        } else if (argv[i][0] != '-' && !rom)
            rom = argv[i];
        else {
            fprintf(stderr, "Usage: Paprium [ROM.bin] [--frontend-data DIR] [--select-rom]\n");
            return 2;
        }
    }
    if (!rom)
        rom = getenv("PAPRIUM_ROM");
    if (!rom) {
        char *path = NULL;
        SDL_asprintf(&path, "%srom.path", SDL_GetBasePath());
        if (path)
            rom = SDL_LoadFile(path, NULL);
        SDL_free(path);
    }
    if (!limit && (browse || !rom || !SDL_GetPathInfo(rom, NULL)))
        rom = choose_rom();
    if (!rom || pt_load_rom(rom, 0x10000) || pt_rom_size != 8388608) {
        fprintf(stderr, "A supported 8 MiB ROM is required.\n");
        return 2;
    }
    u8 *file = malloc(pt_rom_size);
    if (!file)
        return 2;
    for (u32 i = 0; i < pt_rom_size; ++i)
        file[i] = pt_mem_r8(pt_rom, i);
    char hex[65];
    pc_sha256_hex(file, pt_rom_size, hex);
    if (strcmp(hex, "f9192ac55b915ac65765688bd4944c98d4ebe2ea994e6d312e2e6e52f7e79d09")) {
        fprintf(stderr, "Unsupported ROM\n");
        return 2;
    }
    if (!limit && !profile_open(data_dir)) {
        SDL_ShowSimpleMessageBox(
            SDL_MESSAGEBOX_ERROR, "Paprium",
            "Não foi possível abrir o perfil. Verifica a pasta de dados e fecha outras instâncias.", NULL);
        return 2;
    }
    if (video_test)
        local.profile.defs = pc_achievements_definitions(&local.profile.def_count);
    if ((!limit || video_test) && !open_window()) {
        fprintf(stderr, "Renderer: %s\n", SDL_GetError());
        return 2;
    }
    if (renderer && !launcher(window, renderer, audio, false, video_test))
        goto cleanup;
    suppress = true;
    if (!limit)
        profile_start();
    pc_frame_rec = &frame;
    pc_vread_first = pc_vread_last = -1;
    pc_fiber_main_init();
    PcCartConfig cart = {.rom_bytes = file, .rom_words = pt_rom, .rom_size = pt_rom_size};
    if (local.loaded) {
        cart.save = local.save;
        cart.save_size = sizeof local.save;
    }
    u32 pc = power_on(&cart, false);
    bool warmed = false;
    while (!done) {
        if (!reset_request)
            pt_run(&pc_ctx, pc, 0xFFFFFFFEu);
        if (done)
            break;
        if (reset_request) {
            int request = reset_request;
            reset_request = 0;
            warmed = request == CONSOLE_RESET;
            pc = warmed ? warm_reset(&pc_ctx) : power_on(&cart, true);
        } else if (pc_cart_holding()) {
            pc = restart(&pc_ctx);
        } else if (warmed && (pc_ctx.stopped || pc_tick_stack_deep())) {
            // Early console resets can lock the actual console. Keep F10 usable.
            while (!done && !reset_request) {
                pc_clock_stall(PC_MCLK_LINE);
                pc_tick_run_events();
                pc_cart_run_to(pc_clock_now());
            }
        } else {
            failed = 1;
            break;
        }
    }
    printf("frames=%u nonuniform=%u fatal=%u\n", frames, visible, pc_cart_fatal_count());
    if (video_test)
        printf("Audio frames=%llu peak=%d\n", (unsigned long long)audio_frames, peak);
    if (!limit) {
        for (int tries = 0; tries < 4 && !profile_save(); ++tries)
            SDL_Delay(200);
        if (local.write_error)
            failed = 1;
    }
cleanup:
    if (!limit)
        profile_close();
    devices_close();
    launcher_close();
    if (audio)
        SDL_DestroyAudioStream(audio);
    video_close();
    if (renderer)
        SDL_DestroyRenderer(renderer);
    if (window)
        SDL_DestroyWindow(window);
    SDL_Quit();
    free(file);
    return failed || (limit && frames != limit);
}
