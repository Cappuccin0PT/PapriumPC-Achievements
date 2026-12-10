PAPRIUM PC - LOCAL LAUNCHER r7
10 December 2026

CREDITS
Made by Marsupial Solutions LLC: bJam, Freya, Isa, Spec and Koalakoa.
Copyright (C) 2026 Marsupial Solutions LLC. GPL-3.0-or-later.
Launcher and achievements by Cappuccin0PT.
Original game and artwork: WaterMelon. Unofficial local extension.

STARTING
1. Extract the complete ZIP to a writable folder.
2. Open pc_port.exe. Keep this filename: the generated DLL imports from it.
3. On the first launch, click Select ROM and choose your Paprium ROM.
   Dropping the ROM onto the selection window also works.
   The ROM does not have to be in the program's root folder.
4. Wait for the initial preparation. The original builder works in the
   background without opening another game window. No ROM is included.
5. When Play appears, a silent background video loops. Press Play to start.
   The preview does not run your session or award achievements.

MENU
- F10 opens/closes the menu during gameplay; Continue returns to the game.
- Options contains game, video, sound, controls, extras and console settings.
- Options > Video > Enable side overlay toggles artwork in the side margins.
  It defaults to off, with black padding, and the choice is saved.
  Only the side art is shown: no grey frame or central CRT reference effect.
  Game filters are selected separately and are not changed by this option.
- Achievements displays icons, short conditions and your local progress.
- New unlocks play the supplied achievement sound, using the game's volume
  and mute. The file is ui/achievement-unlock.wav; gallery browsing is silent.
- About identifies the authors and licence.
- PT / EN at the top right changes the interface. L also toggles the language
  while the menu is open. The language is saved.
- Mouse: click items. Keyboard: Up/Down and Enter; Esc goes back.
- In Options, Left/Right moves between categories and settings.
  Page Up/Page Down scrolls long lists.
- In Achievements, Left/Right changes pages. The game menu also accepts
  D-pad and A/B on compatible SDL gamepads.
- F11 toggles fullscreen. The original game retains its own language options.

LOCAL FILES
Stored in %LOCALAPPDATA%\Paprium PC Local:
  paprium.sav          game save
  paprium_pc.cfg       settings and controls
  conquistas.dat       achievements
  frontend_ui.cfg      launcher language and side overlay
  cache\Paprium PC     normalized ROM and locally generated code
  prepare.log          ROM preparation log
This package does not delete or replace the original installation's files or
the previous r4 test data. No personal saves or progress are bundled.
To continue r4 progress, close both versions, make a backup, then copy
paprium.sav and conquistas.dat from r4's test-data folder into
%LOCALAPPDATA%\Paprium PC Local. Do not overwrite your original installation.

ACHIEVEMENTS
51 local objectives. Read ACHIEVEMENTS_GUIDE_EN.txt for the unlock guide.
Use Original Mode without cheats or forced stages. Natural new unlocks count;
old save flags do not award objectives retroactively.
Rondo requires the natural Arena unlock; the Arcade code does not count.
The menu's video cannot change your save or achievement progress.
This is experimental: several bosses, routes and recruitments still need a
complete live playtest. Automated checks are not a completed campaign.
Four boss portraits still use stage symbols; see UI_ASSET_SOURCES.txt.
There is no RecompLauncher or RetroAchievements synchronization in this build.

FILES
Keep ui, builder, SDL2.dll and the other package files beside pc_port.exe.
The original builder and its notices/licences are preserved in builder.
Licences are in licences. Modified source is in source.zip, with a separate
patch included too. Neither the ROM nor the generated game DLL is distributed.
