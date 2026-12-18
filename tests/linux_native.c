// SPDX-License-Identifier: GPL-3.0-or-later
#include "frontend.h"
#include "pc_recomp.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static void poll_devices(void) {
    SDL_Event e;
    while (SDL_PollEvent(&e))
        if (e.type != SDL_EVENT_GAMEPAD_ADDED || SDL_IsJoystickVirtual(e.gdevice.which))
            devices_event(&e);
}
static void gamepads(void) {
    assert(SDL_Init(SDL_INIT_GAMEPAD));
    SDL_VirtualJoystickDesc d;
    SDL_INIT_INTERFACE(&d);
    d.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    d.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
    d.naxes = SDL_GAMEPAD_AXIS_COUNT;
    d.name = "Linux test";
    SDL_JoystickID a = SDL_AttachVirtualJoystick(&d), b = SDL_AttachVirtualJoystick(&d);
    assert(a && b);
    SDL_JoystickID third = SDL_AttachVirtualJoystick(&d);
    assert(third);
    poll_devices();
    assert(device_name(0) && device_name(1));
    SDL_Joystick *p = SDL_GetJoystickFromID(a), *q = SDL_GetJoystickFromID(b);
    assert(p && q);
    assert(device_name(2));
    assert(SDL_SetJoystickVirtualButton(SDL_GetJoystickFromID(third), SDL_GAMEPAD_BUTTON_NORTH, true));
    assert(SDL_SetJoystickVirtualButton(p, SDL_GAMEPAD_BUTTON_SOUTH, true));
    assert(SDL_SetJoystickVirtualButton(q, SDL_GAMEPAD_BUTTON_START, true));
    assert(SDL_SetJoystickVirtualAxis(q, SDL_GAMEPAD_AXIS_LEFTX, -28000));
    poll_devices();
    assert(devices_read(0) == PC_PAD_B);
    assert(devices_read(2) == PC_PAD_Y);
    SDL_DetachVirtualJoystick(third);
    assert(devices_read(1) == (PC_PAD_START | PC_PAD_LEFT));
    SDL_DetachVirtualJoystick(a);
    poll_devices();
    assert(!devices_read(0) && devices_read(1));
    SDL_DetachVirtualJoystick(b);
    poll_devices();
    devices_close();
    SDL_Quit();
    puts("PASS SDL3 hotplug, analog input and three players");
}
int main(int argc, char **argv) {
    assert(argc == 3);
    gamepads();
    if (!strcmp(argv[1], "--pads"))
        return 0;
    uint8_t bytes[PC_SAVE_BYTES] = {0}, copy[PC_SAVE_BYTES];
    assert(pc_save_load(argv[1], bytes) == PC_SAVE_NO_FILE);
    bytes[341] = 89;
    assert(!pc_save_replace(argv[1], bytes));
    assert(pc_save_load(argv[1], copy) == PC_SAVE_BYTES);
    assert(!memcmp(bytes, copy, sizeof bytes));
    puts("PASS 8 KiB save round trip");
    PcAchievements a;
    size_t count;
    const PcAchievementDef *defs = pc_achievements_definitions(&count);
    assert(count == 51 && !pc_achievements_open(&a, defs, count, argv[2], NULL, NULL));
    assert(pc_achievements_event(&a, defs[0].event, 0, 1) == 1);
    pc_recomp_start(&a, 1);
    for (int i = 0; i < 60; i++) {
        pc_recomp_frame();
        usleep(3000);
    }
    assert(pc_recomp_quiet());
    for (size_t i = 0; i < count; i++)
        assert(pc_achievements_event(&a, defs[i].event, 0, 2) == (i != 0));
    pc_recomp_assisted();
    pc_recomp_shutdown();
    pc_achievements_close(&a);
}
