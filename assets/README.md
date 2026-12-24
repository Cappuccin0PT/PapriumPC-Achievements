# Optional local media

This source repository contains no game artwork, logo, screenshots, sprite portraits or unlock audio.
Those media files are not GPL source and are not uploaded to this repository.
ALPHA 7.2's portable package can include the user-supplied logo, first-launch background,
silent preview frames and executable icon. Their original rights are preserved in the
package's media notices; no GPL or CC0 grant over those media is claimed.

For a complete local UI, supply media you are entitled to use under `assets/local/ui/`.
Copy that `ui` folder beside the built `pc_port.exe`:

```text
ui/
  logo.png                     transparent launcher logo
  background.jpg               first-launch background
  side-overlay.png             original 1920x1080 side-art reference
  achievement-unlock.wav       48000 Hz, stereo, signed 16-bit PCM
  demo/frame_0001.jpg           silent background loop: up to 900 frames at 15 fps
  ...
  demo/frame_0900.jpg
  icons/locked/<id>.png         locked icons, 256x256 recommended
  icons/unlocked/<id>.png       unlocked icons, same stable IDs
```

The Windows packager includes side-overlay.png when present in the supplied --menu-media directory. The side-art renderer samples only `[0,0,239,1080]` and `[1677,0,243,1080]` from the reference.
The grey TV frame, central screenshot and central CRT effect are never drawn.
The option is off by default and stored as `side_overlay=on/off` in the user's `frontend_ui.cfg`.

The WAV is preloaded before the audio device starts. New unlock notices trigger it once;
it is mixed through the game's output volume/mute. Gallery browsing and the launcher preview do not trigger it.
Missing optional media is tolerated; text menus still work, with empty image areas/black background and no chime.

The source scripts in `achievements/` can generate original symbolic SVG badges without game assets.
Windows GDI+ can render those to PNG; see [ICONS_README.txt](../achievements/ICONS_README.txt).
Their CC0 geometry notice does not cover local game portraits or third-party media.

Do not force-add `assets/local`, `ui`, game captures, third-party sound or the generated media pack to Git.

BETA 8.0 includes a 60-second silent gameplay loop: 900 consecutive JPEGs at
15 frames per second. Playback starts when the prepared Play menu first draws.
Legacy shorter contiguous packs still loop at their original 15 fps; missing
media falls back to the static background. Only one video texture is retained.
The longer footage was recorded locally from the game; game/art rights remain
with their respective owners. It is not GPL source or CC0 badge artwork.
