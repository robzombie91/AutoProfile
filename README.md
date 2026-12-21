# AutoProfile v7

A Windows x64 VODKA plugin (loaded by VISE) that presses **Left Shift** the moment the profile screen appears, instead of after a fixed delay.

## Install

Close VODKA and copy `AutoProfile.asi` to `vodka\app\mods\plugins\`, replacing the old one.

## First launch: teach it the screen

1. Launch the game and wait for the profile screen.
2. Press **F9**. You'll hear a beep, and the plugin saves `AutoProfile.fp` (the fingerprint) and `AutoProfile_capture.bmp` (what it saw) next to the plugin.
3. Press Shift yourself this once.

Open `AutoProfile_capture.bmp` to check it shows the profile screen. If it's black, switch the game to borderless or windowed mode and teach it again.

## Every launch after that

The plugin checks the game window 10 times a second. Once it matches the fingerprint for about 0.3 s, it presses Shift. If the screen is still there 2 s later, it presses once more.

Hold **F** (or press a controller button, Shift, Enter, Ctrl or Alt) to cancel, for example to pick a different profile.

To teach it again, delete `AutoProfile.fp`.

## Options (`AutoProfile.ini` beside the plugin)

```ini
[AutoProfile]
Mode=detect          ; timer = old v4 behaviour (press after DelayMs)
MatchTolerance=12    ; raise if it never matches, lower if it fires on the wrong screen
TimeoutMs=120000     ; how long to watch for the screen
LearnKey=120         ; virtual-key code, 120 = F9
DelayMs=5000         ; timer mode only
```

## Log (`AutoProfile.log`)

- `closest so far: N (match needs 12 or less)`: written every 5 s while it watches. If N stays a little above the tolerance on the profile screen, raise `MatchTolerance` to just above N.
- `profile screen detected …, sent Shift #1` then `screen passed`: it worked.

## Build

```bat
tcc -shared AutoProfile.c -o AutoProfile.asi -luser32 -lgdi32
```
