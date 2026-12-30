# Pie Tubbies Revived

*[Italiano](README.it.md)*

[![Support me on Ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/xsauroxplayer)

**Pie Tubbies**, a little freeware game by Grey Olltwit (2000), on Windows 10 and 11: throw custard pies at the Tubbies
that pop up from behind the hills. In a large window or full screen, with no installation.

![Title screen and game](docs/screenshot.png)

## Play

1. Download `Pie-Tubbies-Revived.zip` from the [releases](../../releases) and unzip it anywhere, but not in
   `Program Files` (scores and settings are saved in the folder).
2. Run `Pie Tubbies.exe` and press **Play**.
3. Move the hand onto a Tubby when it pops up and click. Use up all your pies (the pile on the left) before the grey
   pipe on the right sinks behind the hill, and you reach the next level.

**Alt+Enter** is full screen. The game is in English.

## What it fixes

The game is the original program, unchanged. It loads our `winmm.dll` from its own folder, which:

- opens a large window instead of the original 520x340 one, tiny on today's screens; it can be resized, maximized
  or full screen, always with the right proportions, and the mouse follows;
- keeps the high scores in the game folder: the original wrote them in the Windows folder, and lost them when the game
  was moved;
- keeps the temporary files in the game folder too, and removes them at exit;
- makes the Help command open the instructions next to the game, not in a fixed folder of drive C:.

The original installer is not needed.

## Settings

`PieTubbies.ini`, next to the game:

| Key | Values |
| --- | --- |
| `[Window] Enlarge` | `1` (default), `0` = the original small window |
| `[Window] Smooth` | `1` (default) smooth picture, `0` sharp pixels |
| `[Window] Zoom` | size in percent (100 = 520x340), `0` (default) = chosen from the screen; updated when you resize the window |
| `[Debug] LogLevel` | `0` (default), `1` or `2` = writes `PieTubbies_log.txt` |

## Building

Visual Studio 2022 with the C++ tools, Python 3 and the original installer as `original\tubbies.exe`:

```
build.bat                    :: wrapper\bin\winmm.dll
python tools\build.py        :: game\, unpacked from the installer without running it
tools\make_dist.ps1          :: dist\Pie-Tubbies-Revived.zip (7-Zip)
```

## Testing

`tools/run_test.sh` runs the game on a hidden desktop, muted and contained (`tools/deskrun.c`), sends it clicks and takes
screenshots. `NOTES.md` has the installer's format, the engine's internals and the pitfalls.

## License

The code in this repository is under the MIT license (see `LICENSE`).
Pie Tubbies and its data belong to their rights holders.

## Support

This project is free. If it is useful to you, you can [buy me a coffee on Ko-fi](https://ko-fi.com/xsauroxplayer).
