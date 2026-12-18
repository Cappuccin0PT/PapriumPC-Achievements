#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
ulimit -c 0
gcc -O2 -ffunction-sections -Wl,--gc-sections -Itargets/pc -Itargets/linux -Iruntime tests/linux_menu.c targets/linux/settings.c targets/linux/video.c targets/pc/pc_scum.c targets/linux/devices.c targets/pc/pc_achievements.c targets/pc/pc_achievements_game.c $(pkg-config --cflags --libs sdl3 pangocairo libturbojpeg) -lm -o out/linux/menu_test
out/linux/menu_test
gcc -O2 -DPT_PC_BUILD -Itargets/pc -Iruntime -Dmain=player_main -c targets/linux/main.c -o out/linux/test-main.o
gcc -O2 -DPT_PC_BUILD -Itargets/pc -Itargets/linux -Iruntime tests/linux_session.c out/linux/test-main.o targets/linux/devices.c targets/linux/profile.c targets/linux/menu.c targets/linux/video.c targets/linux/settings.c targets/linux/fiber.c out/linux/fw/*.o out/linux/machine/*.o out/linux/machine/recomp/*.o out/linux/cores/*.o out/linux/rt/*.o -Wl,--wrap=SDL_CreateWindow,--wrap=SDL_CreateRenderer,--wrap=SDL_RenderPresent,--gc-sections,--export-dynamic-symbol=pt_* -Lout/linux '-Wl,-rpath,$ORIGIN' -l:pc_game.so $(pkg-config --cflags --libs sdl3 pangocairo libturbojpeg) -lcrypto -lm -o out/linux/session_test
if [ "${BUILD_ONLY:-0}" = "1" ]; then exit 0; fi
SDL_AUDIO_DRIVER=dummy timeout 75 out/linux/session_test
