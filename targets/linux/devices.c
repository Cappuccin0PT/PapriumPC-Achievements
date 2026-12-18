// SPDX-License-Identifier: GPL-3.0-or-later
#include "frontend.h"
static SDL_Gamepad *pads[3];

void devices_event(const SDL_Event *e) {
    if (e->type != SDL_EVENT_GAMEPAD_ADDED && e->type != SDL_EVENT_GAMEPAD_REMOVED)
        return;
    for (int i = 0; i < 3; ++i) {
        if (pads[i] && SDL_GetGamepadID(pads[i]) == e->gdevice.which) {
            if (e->type == SDL_EVENT_GAMEPAD_REMOVED) {
                SDL_CloseGamepad(pads[i]);
                pads[i] = NULL;
            }
            return;
        }
    }
    if (e->type == SDL_EVENT_GAMEPAD_ADDED)
        for (int i = 0; i < 3; ++i)
            if (!pads[i]) {
                pads[i] = SDL_OpenGamepad(e->gdevice.which);
                if (pads[i])
                    printf("P%d: %s\n", i + 1, SDL_GetGamepadName(pads[i]));
                return;
            }
}

const char *device_name(int i) { return pads[i] ? SDL_GetGamepadName(pads[i]) : NULL; }

unsigned devices_read(int i) {
    unsigned mask = 0;
    if (i == 0) {
        static const SDL_Scancode keys[] = {SDL_SCANCODE_UP,    SDL_SCANCODE_DOWN,   SDL_SCANCODE_LEFT,
                                            SDL_SCANCODE_RIGHT, SDL_SCANCODE_X,      SDL_SCANCODE_C,
                                            SDL_SCANCODE_Z,     SDL_SCANCODE_RETURN, SDL_SCANCODE_D,
                                            SDL_SCANCODE_S,     SDL_SCANCODE_A,      SDL_SCANCODE_RSHIFT};
        const bool *state = SDL_GetKeyboardState(NULL);
        for (unsigned k = 0; k < SDL_arraysize(keys); ++k)
            if (state[keys[k]])
                mask |= 1u << k;
    }
    SDL_Gamepad *p = pads[i];
    if (!p)
        return mask;
    static const SDL_GamepadButton buttons[] = {
        SDL_GAMEPAD_BUTTON_DPAD_UP,    SDL_GAMEPAD_BUTTON_DPAD_DOWN,     SDL_GAMEPAD_BUTTON_DPAD_LEFT,
        SDL_GAMEPAD_BUTTON_DPAD_RIGHT, SDL_GAMEPAD_BUTTON_SOUTH,         SDL_GAMEPAD_BUTTON_EAST,
        SDL_GAMEPAD_BUTTON_WEST,       SDL_GAMEPAD_BUTTON_START,         SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER,
        SDL_GAMEPAD_BUTTON_NORTH,      SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, SDL_GAMEPAD_BUTTON_RIGHT_STICK};
    for (unsigned k = 0; k < SDL_arraysize(buttons); ++k)
        if (SDL_GetGamepadButton(p, buttons[k]))
            mask |= 1u << k;
    int x = SDL_GetGamepadAxis(p, SDL_GAMEPAD_AXIS_LEFTX);
    int y = SDL_GetGamepadAxis(p, SDL_GAMEPAD_AXIS_LEFTY);
    if (x < -15000)
        mask |= PC_PAD_LEFT;
    if (x > 15000)
        mask |= PC_PAD_RIGHT;
    if (y < -15000)
        mask |= PC_PAD_UP;
    if (y > 15000)
        mask |= PC_PAD_DOWN;
    return mask;
}

void devices_close(void) {
    for (int i = 0; i < 3; ++i) {
        if (pads[i])
            SDL_CloseGamepad(pads[i]);
        pads[i] = NULL;
    }
}
