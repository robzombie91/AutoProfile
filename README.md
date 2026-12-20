# AutoProfile v4

A Windows x64 VODKA plugin that taps **Left Shift** once to select the default player. It starts a five-second timer when the game window gains focus and exits after the keypress.

## Install

1. Close VODKA. Download [AutoProfile.asi](AutoProfile.asi) using GitHub’s **Download raw file** button.
2. Copy it to `vodka\app\mods\plugins\`, replacing any older AutoProfile.asi. The tested setup uses VISE to load ASI plugins.
3. Launch normally. Keep the game focused and leave controller buttons and keyboard modifiers untouched until it selects your player.

Hold **F** during the countdown to pick a different profile. Pressing an XInput controller button, Shift, Enter, Ctrl or Alt, or switching windows also cancels the countdown.

## Timing and troubleshooting

The plugin uses a timer. It cannot tell when pipeline compilation finishes. If the prompt appears late, select the player manually and increase the delay for future launches. Create `AutoProfile.ini` beside the plugin with these two lines:

```ini
[AutoProfile]
DelayMs=10000
```

The default is 5000 milliseconds. Values outside 1000–30000 revert to the default. The plugin stops after 45 seconds total. A delay that is too long can send Shift after you have left the profile screen.

Check `AutoProfile.log` beside the plugin. “sent Shift once” means Windows accepted the keypress. It does not confirm the game selected a profile.

To uninstall, close the game and remove AutoProfile.asi. The optional INI and log can also be removed.

## Build from source

The included binary was built with TinyCC 0.9.27 for Windows x64 using its compiler library. Equivalent command from the repository root with 64-bit TinyCC on PATH:

```bat
tcc -shared AutoProfile.c -o AutoProfile.asi -luser32 -lgdi32
```

Tested binary SHA-256 is `5751cb2fa39bcecd25d25c2ca0ebc89f0dbaee97890ec6ef041a6c9096fd90c6`
