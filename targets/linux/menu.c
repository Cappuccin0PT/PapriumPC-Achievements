// SPDX-License-Identifier: GPL-3.0-or-later
// Linux adaptation of Cappuccin0PT's integrated launcher.
#include "frontend.h"
#include "pc_recomp.h"
#include <turbojpeg.h>
#include <pango/pangocairo.h>
#include <stdio.h>
#include <string.h>

#define T(pt, en) (local.english ? en : pt)
#define PINK 0xff3687
#define WHITE 0xfffafc
#define MUTED 0xcac0d3
static SDL_Renderer *r;
static SDL_Texture *logo, *video, *wall, *icons[PC_ACH_MAX_RECORDS];
static int video_index = -1, page, chosen, row;
static const PcAchievementDef *queue[PC_ACH_MAX_RECORDS];
static unsigned first, last;
static Uint64 until;
static SDL_Texture *toast;

static SDL_Surface *jpeg(const char *path) {
    size_t size = 0;
    unsigned char *data = SDL_LoadFile(path, &size);
    if (!data)
        return NULL;
    tjhandle decoder = tj3Init(TJINIT_DECOMPRESS);
    SDL_Surface *surface = NULL;
    if (decoder && !tj3DecompressHeader(decoder, data, size)) {
        int w = tj3Get(decoder, TJPARAM_JPEGWIDTH), h = tj3Get(decoder, TJPARAM_JPEGHEIGHT);
        if (w > 0 && w <= 4096 && h > 0 && h <= 4096)
            surface = SDL_CreateSurface(w, h, SDL_PIXELFORMAT_RGBA32);
        if (surface && tj3Decompress8(decoder, data, size, surface->pixels, surface->pitch, TJPF_RGBA)) {
            SDL_DestroySurface(surface);
            surface = NULL;
        }
    }
    if (decoder)
        tj3Destroy(decoder);
    SDL_free(data);
    return surface;
}
static SDL_Texture *image(const char *file) {
    char *path = g_build_filename(SDL_GetBasePath(), "ui", file, NULL);
    SDL_Surface *s = g_str_has_suffix(file, ".png") ? SDL_LoadPNG(path) : jpeg(path);
    g_free(path);
    if (!s)
        return NULL;
    SDL_Texture *t = SDL_CreateTextureFromSurface(r, s);
    SDL_DestroySurface(s);
    return t;
}
static void draw(SDL_Texture *t, int x, int y, int w, int h) {
    SDL_FRect a = {x, y, w, h};
    if (t)
        SDL_RenderTexture(r, t, NULL, &a);
}
static void box(int x, int y, int w, int h, unsigned rgb, int alpha) {
    SDL_FRect a = {x, y, w, h};
    SDL_SetRenderDrawColor(r, rgb >> 16, rgb >> 8, rgb, alpha);
    SDL_RenderFillRect(r, &a);
}
static SDL_Texture *text_texture(const char *str, int size, unsigned color, int width) {
    int height = size * 2;
    cairo_surface_t *s = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, width, height);
    cairo_t *cr = cairo_create(s);
    PangoLayout *l = pango_cairo_create_layout(cr);
    PangoFontDescription *font = pango_font_description_from_string("Sans Bold");
    pango_font_description_set_absolute_size(font, size * PANGO_SCALE);
    pango_layout_set_font_description(l, font);
    pango_layout_set_text(l, str, -1);
    pango_layout_set_width(l, width * PANGO_SCALE);
    pango_layout_set_ellipsize(l, PANGO_ELLIPSIZE_END);
    cairo_set_source_rgb(cr, (color >> 16) / 255., ((color >> 8) & 255) / 255., (color & 255) / 255.);
    pango_cairo_show_layout(cr, l);
    cairo_surface_flush(s);
    SDL_Texture *t = SDL_CreateTexture(r, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, width, height);
    if (t) {
        SDL_UpdateTexture(t, NULL, cairo_image_surface_get_data(s), cairo_image_surface_get_stride(s));
        SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND_PREMULTIPLIED);
    }
    pango_font_description_free(font);
    g_object_unref(l);
    cairo_destroy(cr);
    cairo_surface_destroy(s);
    return t;
}
// Keep labels alive across presents. Destroying a texture just queued for
// drawing forces the Vulkan renderer to submit a separate batch per label.
typedef struct {
    char *text;
    int size, width;
    unsigned color;
    SDL_Texture *texture;
} Label;
static Label labels[144];
static unsigned slot;
static void label(int x, int y, int size, unsigned color, int width, const char *s) {
    if (!s || !*s)
        return;
    for (unsigned i = 0; i < SDL_arraysize(labels); i++) {
        Label *l = &labels[i];
        if (l->size == size && l->width == width && l->color == color && l->text && !strcmp(l->text, s)) {
            draw(l->texture, x, y, width, size * 2);
            return;
        }
    }
    Label *l = &labels[slot++ % SDL_arraysize(labels)];
    if (l->texture)
        SDL_DestroyTexture(l->texture);
    SDL_free(l->text);
    *l = (Label){SDL_strdup(s), size, width, color, text_texture(s, size, color, width)};
    draw(l->texture, x, y, width, size * 2);
}
static int unlocked(int i) {
    const PcAchievementRecord *rec = pc_achievements_find(&local.profile, local.profile.defs[i].id);
    return rec && rec->unlocked_at;
}
static SDL_Texture *icon(int i) {
    if (!icons[i]) {
        char file[160];
        snprintf(file, sizeof file, "icons/%s/%s.png", unlocked(i) ? "unlocked" : "locked",
                 local.profile.defs[i].id);
        icons[i] = image(file);
    }
    return icons[i];
}
void notify_unlock(const PcAchievementDef *def, void *unused) {
    (void)unused;
    int i = def - local.profile.defs;
    if (icons[i]) {
        SDL_DestroyTexture(icons[i]);
        icons[i] = NULL;
    }
    if (!pc_recomp_quiet() && last - first < PC_ACH_MAX_RECORDS)
        queue[last++ % PC_ACH_MAX_RECORDS] = def;
}
void notices(SDL_Renderer *renderer) {
    r = renderer;
    if (local.write_error || local.profile.error[0]) {
        box(0, 0, 960, 44, 0x99002a, 255);
        label(16, 8, 19, WHITE, 920, T("Erro ao guardar o progresso", "Could not save progress"));
        return;
    }
    if (SDL_GetTicks() >= until) {
        if (toast) {
            SDL_DestroyTexture(toast);
            toast = NULL;
        }
        if (first == last)
            return;
        const PcAchievementDef *d = queue[first++ % PC_ACH_MAX_RECORDS];
        toast = text_texture(d->title, 20, WHITE, 360);
        until = SDL_GetTicks() + 3500;
    }
    box(490, 22, 452, 84, 0x170e22, 238);
    box(490, 22, 4, 84, PINK, 255);
    draw(icon(queue[(first - 1) % PC_ACH_MAX_RECORDS] - local.profile.defs), 504, 32, 64, 64);
    label(578, 33, 14, PINK, 350, T("CONQUISTA DESBLOQUEADA", "ACHIEVEMENT UNLOCKED"));
    draw(toast, 578, 56, 360, 40);
}

static int tab;
static bool in_game;
static const char *status;
static int row_height(void) { return tab == SCUM ? 34 : 49; }
static void settings_panel(SDL_AudioStream *audio) {
    const char *tabs[] = {T("Jogo", "Game"), T("Vídeo", "Video"), T("Som", "Sound"), "Scum!",
                          T("Consola", "Console")};
    for (int k = 0; k < GROUPS; k++) {
        int x = 470 + k * 148;
        label(x + 12, 115, 22, tab == k ? WHITE : MUTED, 134, tabs[k]);
        if (tab == k)
            box(x + 8, 151, 121, 3, PINK, 255);
    }
    int n;
    const Option *a = options(tab, &n);
    char text[128];
    for (int i = 0; i < n; i++) {
        int y = 169 + i * row_height();
        const Option *o = a + i;
        int inactive = !o->value && o->count && !in_game;
        if (row == i)
            box(470, y, 740, row_height() - 2, 0x54203f, 255);
        label(484, y + 4, 20, inactive ? 0x817685 : WHITE, 337, local.english ? o->en : o->pt);
        if (!o->value) {
            label(833, y + 4, 18, MUTED, 360,
                  inactive                    ? T("Durante o jogo", "In game")
                  : o->count == SOFT_RESET    ? "Soft Reset"
                  : o->count == CONSOLE_RESET ? "Console Reset"
                                              : "↵");
            continue;
        }
        int v = *o->value;
        const char *value = o->labels ? o->labels[v] : v ? T("Ligado", "On") : T("Desligado", "Off");
        if (o->value == &settings.arcade.stage && v)
            value = pc_scum_stage_name(v);
        if (!local.english && o->value == &settings.arcade.mode) {
            static const char *names[] = {"Desligado", "Ligado", "Multijogador", "Só arcade stick"};
            value = names[v];
        }
        if (!local.english && o->value == &settings.arcade.coins) {
            static const char *names[] = {"1 moeda por crédito", "2 moedas por crédito",
                                          "Créditos infinitos (0012)"};
            value = names[v];
        }
        if (!local.english && o->value == &settings.shape && v == 1)
            value = "Píxeis quadrados";
        if (o->value == &local.volume) {
            snprintf(text, sizeof text, "%d %%", v);
            value = text;
        }
        label(833, y + 4, 20, row == i ? PINK : MUTED, 338, value);
        if (row == i) {
            label(797, y + 2, 22, WHITE, 30, "‹");
            label(1172, y + 2, 22, WHITE, 30, "›");
        }
    }
    const Option *o = &a[row];
    const char *hint = "";
    if (tab == GAME) {
        hint =
            T("F10 ou Esc abre o menu e pausa a partida.", "F10 or Esc opens the menu and pauses gameplay.");
        if (row == 2)
            hint = T("Durante o arranque pode bloquear. Usa Soft Reset.",
                     "Reset during boot can hang. Use Soft Reset to recover.");
    }
    if (tab == VIDEO && row == 0)
        hint = T("Experimental. Algumas salas mantêm 4:3.", "Experimental. Some rooms stay in 4:3.");
    if (tab == VIDEO && row == 5) {
        snprintf(text, sizeof text,
                 T("Ativo: %s  •  Alterar ao reabrir o programa", "Active: %s  •  Restart the app to change"),
                 SDL_GetRendererName(r));
        hint = text;
    }
    if (tab == SOUND) {
        label(485, 310, 20, MUTED, 695,
              audio ? T("Estéreo  •  48 kHz", "Stereo  •  48 kHz")
                    : T("Sem dispositivo de áudio", "Audio device unavailable"));
        for (int i = 0; i < 3; i++) {
            snprintf(text, sizeof text, "P%d    %s", i + 1,
                     device_name(i) ? device_name(i)
                     : i            ? "—"
                                    : T("Teclado", "Keyboard"));
            label(485, 363 + i * 44, 18, MUTED, 700, text);
        }
    }
    if (tab == SCUM) {
        if (row < 3 || row == 6)
            hint = T("Cheats ou fase forçada desativam conquistas nesta sessão.",
                     "Cheats or forced stages disable achievements this session.");
        if (row == 4 && settings.arcade.coins == PC_COINS_INFINITE)
            hint = T("Créditos infinitos provocam o ecrã 0012.", "Infinite credits trigger screen 0012.");
    }
    if (o->reboot == 1 && !*hint)
        hint =
            T("Aplicado ao iniciar o jogo ou com Soft Reset.", "Applied at game start or with Soft Reset.");
    if (tab == CONSOLE) {
        PcMachine m;
        pc_console_machine(&settings.console, &m);
        if (m.dropped)
            hint = T("Esta consola não tem porta para esta unidade.", "No expansion port for this unit.");
        else if (!m.cpumate_unit && row == 3)
            hint = T("CPU MATE precisa de uma unidade Mega CD reconhecida.",
                     "CPU MATE needs a recognized Mega CD unit.");
    }
    if (status)
        hint = status;
    label(484, 552, 17, PINK, 719, hint);
    label(484, 599, 17, WHITE, 720,
          T("Q / E ou LB / RB  separador     ↑ ↓  opção     ← →  alterar     Enter  confirmar",
            "Q / E or LB / RB  tab     ↑ ↓  option     ← →  change     Enter  confirm"));
}

static int adjust(SDL_Window *w, int step, bool select) {
    int n;
    const Option *o = options(tab, &n) + row;
    if (!o->value) {
        if (select && (in_game || !o->count))
            return o->count;
        return -1;
    }
    int old = *o->value;
    if (o->value == &local.volume)
        local.volume = ((old / 25 - 1 + step + 4) % 4 + 1) * 25;
    else
        *o->value = (old + step + o->count) % o->count;
    if ((o->value == &local.fullscreen && !SDL_SetWindowFullscreen(w, local.fullscreen)) ||
        (o->value == &settings.vsync && !SDL_SetRenderVSync(r, settings.vsync))) {
        *o->value = old;
        status = T("Opção indisponível neste renderizador.", "Unavailable with this renderer.");
    }
    preferences_store();
    return -1;
}

static void panel(SDL_AudioStream *audio) {
    char buf[192];
    box(448, 94, 784, 552, 0x110e1c, 237);
    if (page == 1) {
        settings_panel(audio);
    } else if (page == 2) {
        int count = local.profile.def_count, total = 0;
        for (int i = 0; i < count; i++)
            total += unlocked(i);
        snprintf(buf, sizeof buf, "%s    %d / %d", T("Conquistas", "Achievements"), total, count);
        label(484, 123, 30, WHITE, 650, buf);
        for (int i = 0; i < 6; i++) {
            int k = row * 6 + i;
            if (k >= count)
                break;
            int y = 185 + i * 66;
            draw(icon(k), 484, y, 56, 56);
            label(560, y + 12, 21, unlocked(k) ? WHITE : MUTED, 530, local.profile.defs[k].title);
            label(1100, y + 14, 16, unlocked(k) ? PINK : MUTED, 115, unlocked(k) ? "✓" : "—");
        }
        snprintf(buf, sizeof buf, "←  %d / %d  →      •      Esc  %s", row + 1, (count + 5) / 6,
                 T("voltar", "back"));
        label(484, 596, 18, WHITE, 650, buf);
    } else {
        label(490, 140, 30, WHITE, 700, "PapriumPC-Achievements");
        label(490, 215, 22, PINK, 700, "Linux   /   Vulkan   /   SDL3");
        label(490, 288, 21, WHITE, 700, "Paprium on PC  •  Marsupial Solutions LLC");
        label(490, 331, 19, MUTED, 700, "bJam, Freya, Isa, Spec & Koalakoa");
        label(490, 403, 21, WHITE, 700,
              T("Launcher e conquistas  •  Cappuccin0PT", "Launcher and achievements  •  Cappuccin0PT"));
        label(490, 461, 18, MUTED, 700, "GPL-3.0-or-later");
        label(490, 585, 18, WHITE, 700, T("Esc  voltar", "Esc  back"));
    }
}
static void render(bool paused, SDL_AudioStream *audio) {
    SDL_SetRenderDrawColor(r, 10, 7, 18, 255);
    SDL_RenderClear(r);
    if (!paused && !page) {
        int index = SDL_GetTicks() * 15 / 1000 % 900;
        if (index != video_index) {
            char file[48];
            snprintf(file, sizeof file, "demo/frame_%04d.jpg", index + 1);
            SDL_Texture *next = image(file);
            if (next) {
                if (video)
                    SDL_DestroyTexture(video);
                video = next;
            }
            video_index = index;
        }
    }
    draw(video ? video : wall, 0, 0, 1280, 720);
    box(0, 0, 1280, 720, 0x090414, page ? 164 : 52);
    for (int x = 0; x < 850; x += 5)
        box(x, 0, 5, 720, 0x080311, 226 * (850 - x) / 850);
    draw(logo, 44, 43, page ? 348 : 484, page ? 114 : 159);
    label(1100, 38, 19, local.english ? MUTED : WHITE, 48, "PT");
    label(1164, 38, 19, local.english ? WHITE : MUTED, 48, "EN");
    box(local.english ? 1164 : 1100, 68, 31, 3, PINK, 255);
    const char *items[] = {paused ? T("Continuar", "Continue") : T("Jogar", "Play"), T("Opções", "Options"),
                           T("Conquistas", "Achievements"), T("Sobre", "About"), T("Sair", "Exit")};
    for (int i = 0; i < 5; i++) {
        int y = 256 + i * 76;
        if (chosen == i) {
            box(46, y, 366, 60, 0x67193c, 210);
            box(46, y, 6, 60, PINK, 255);
        }
        label(69, y + 8, 31, chosen == i ? WHITE : MUTED, 340, items[i]);
    }
    if (page)
        panel(audio);
    label(48, 660, 17, MUTED, 1160,
          T("Enter  selecionar     •     Esc  voltar     •     F10  menu",
            "Enter  select     •     Esc  back     •     F10  menu"));
    SDL_RenderPresent(r);
}

int launcher(SDL_Window *w, SDL_Renderer *renderer, SDL_AudioStream *audio, bool paused, int test) {
    r = renderer;
    if (audio) {
        SDL_PauseAudioStreamDevice(audio);
        SDL_ClearAudioStream(audio);
    }
    SDL_SetRenderLogicalPresentation(r, 1280, 720, SDL_LOGICAL_PRESENTATION_LETTERBOX);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    if (!logo)
        logo = image("logo.png");
    if (!wall)
        wall = image("background.jpg");
    page = chosen = row = tab = 0;
    in_game = paused;
    status = NULL;
    unsigned previous = devices_read(0) | devices_read(1) | devices_read(2);
    int play = 0, ticks = 0;
    while (!play) {
        int move = 0, change = 0, select = 0, back = 0, shift = 0;
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            devices_event(&e);
            if (e.type == SDL_EVENT_QUIT)
                return 0;
            if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) {
                switch (e.key.scancode) {
                case SDL_SCANCODE_Q:
                    shift = -1;
                    break;
                case SDL_SCANCODE_E:
                case SDL_SCANCODE_TAB:
                    shift = 1;
                    break;
                case SDL_SCANCODE_UP:
                    move = -1;
                    break;
                case SDL_SCANCODE_DOWN:
                    move = 1;
                    break;
                case SDL_SCANCODE_LEFT:
                    change = -1;
                    break;
                case SDL_SCANCODE_RIGHT:
                    change = 1;
                    break;
                case SDL_SCANCODE_ESCAPE:
                    back = 1;
                    break;
                case SDL_SCANCODE_F10:
                    if (paused)
                        play = 1;
                    break;
                case SDL_SCANCODE_RETURN:
                    select = 1;
                    break;
                default:
                    break;
                }
            }
            if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
                if (e.gbutton.button == SDL_GAMEPAD_BUTTON_LEFT_SHOULDER)
                    shift = -1;
                if (e.gbutton.button == SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER)
                    shift = 1;
                if (e.gbutton.button == SDL_GAMEPAD_BUTTON_BACK)
                    back = 1;
            }
            if (e.type == SDL_EVENT_MOUSE_WHEEL)
                move = e.wheel.y > 0 ? -1 : 1;
            if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && e.button.button == SDL_BUTTON_LEFT) {
                SDL_ConvertEventToRenderCoordinates(r, &e);
                float x = e.button.x, y = e.button.y;
                if (x >= 1080 && x < 1220 && y >= 22 && y < 84) {
                    local.english = x >= 1150;
                    preferences_store();
                }
                if (x >= 46 && x < 412 && y >= 256 && y < 636) {
                    page = 0;
                    chosen = (y - 256) / 76;
                    select = 1;
                }
                if (page == 1 && x >= 470 && x < 1210) {
                    int n;
                    options(tab, &n);
                    if (y >= 105 && y < 160) {
                        tab = (int)(x - 470) / 148;
                        row = 0;
                        status = NULL;
                    } else if (y >= 169 && y < 169 + n * row_height()) {
                        row = (int)(y - 169) / row_height();
                        change = x < 830 ? -1 : 1;
                        select = 1;
                    }
                }
                if (page == 2 && x >= 460 && y >= 580)
                    change = x < 560 ? -1 : 1;
            }
        }
        unsigned now = devices_read(0) | devices_read(1) | devices_read(2), pressed = now & ~previous;
        previous = now;
        if (pressed & PC_PAD_UP)
            move = -1;
        if (pressed & PC_PAD_DOWN)
            move = 1;
        if (pressed & PC_PAD_LEFT)
            change = -1;
        if (pressed & PC_PAD_RIGHT)
            change = 1;
        if (pressed & (PC_PAD_B | PC_PAD_START))
            select = 1;
        if (pressed & PC_PAD_C)
            back = 1;
        if (back) {
            if (page)
                page = 0;
            else if (paused)
                play = 1;
            else if (chosen == 4)
                return 0;
            else
                chosen = 4;
        } else if (!page) {
            chosen = (chosen + move + 5) % 5;
            if (select) {
                if (chosen == 4)
                    return 0;
                if (!chosen)
                    play = 1;
                else {
                    page = chosen;
                    row = 0;
                }
            }
        } else if (page == 1) {
            if (shift) {
                tab = (tab + shift + GROUPS) % GROUPS;
                row = 0;
            }
            int n;
            options(tab, &n);
            row = (row + move + n) % n;
            if (shift || move || change || select)
                status = NULL;
            if (change || select) {
                int request = adjust(w, change ? change : 1, select);
                if (request == 0)
                    return 0;
                if (request > 0)
                    play = request;
            }
        } else if (page == 2) {
            int n = (local.profile.def_count + 5) / 6;
            row = (row + (move ? move : change) + n) % n;
        } else if (select)
            page = 0;
        if (test) {
            page = chosen = (ticks / 3) % 4;
            if (++ticks == 12)
                play = 1;
        }
        render(paused, audio);
        SDL_Delay(32);
    }
    SDL_SetRenderLogicalPresentation(r, 960, 720, SDL_LOGICAL_PRESENTATION_STRETCH);
    if (audio) {
        SDL_SetAudioStreamGain(audio, local.muted ? 0 : local.volume / 100.f);
        SDL_ResumeAudioStreamDevice(audio);
    }
    return play;
}
void launcher_close(void) {
    for (unsigned i = 0; i < SDL_arraysize(labels); i++) {
        if (labels[i].texture)
            SDL_DestroyTexture(labels[i].texture);
        SDL_free(labels[i].text);
        labels[i] = (Label){0};
    }
    if (logo)
        SDL_DestroyTexture(logo);
    if (video)
        SDL_DestroyTexture(video);
    if (wall)
        SDL_DestroyTexture(wall);
    if (toast)
        SDL_DestroyTexture(toast);
    for (int i = 0; i < PC_ACH_MAX_RECORDS; i++)
        if (icons[i])
            SDL_DestroyTexture(icons[i]);
}

void pause_overlay(SDL_Renderer *renderer) {
    r = renderer;
    box(0, 0, 960, 720, 0x080311, 152);
    box(245, 286, 470, 148, 0x110e1c, 246);
    box(245, 286, 5, 148, PINK, 255);
    label(278, 305, 34, WHITE, 400, T("Pausa", "Paused"));
    label(278, 372, 18, MUTED, 418,
          T("Prime uma tecla ou botão para continuar.", "Press a key or button to continue."));
    SDL_RenderPresent(r);
}
