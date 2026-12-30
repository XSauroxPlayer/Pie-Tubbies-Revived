# Pie Tubbies: technical notes

Freeware game for Windows 95/98/NT by Grey Olltwit, floppy 063, installer dated 2000-09-25. English only.

## Installer

- `tubbies.exe`: Clickteam Install Creator, 1999 stub, data appended at offset 61440. Not run: `tools/extract.py` unpacks it.
- Records: id (u16, u16 0), size (u32), then unpacked size (u32) and data. `0x1243` file list, `0x7f7f` file data
  (the streams follow one another, in the order of the list).
- Compression (`tools/clickteam.py`): deflate with another block header, 3 bits of type (5 fixed, 6 dynamic, 7 stored)
  and then 1 bit "last"; the code lengths order starts 18, 17, 16, 0, 1, 2...; stored blocks have no length complement.
- It installs four files in `C:\Olltwit\Tubbies\`: `Pie Tubbies.exe` (473,523), `cncs232.dll` (281,088),
  `Tubbies.html` (6,364), `Tubbies Uninstal.exe` (37,384, not needed). Sizes match the list, no bytes left over.

## Game

- Made with Click & Create / Multimedia Fusion (runtime built 1999-01-29). `Pie Tubbies.exe` is the 32-bit runtime with, from offset
  277504, two extensions (id `0x222c`, size, name, PE file) and the game data (`PAME`, chunks with the installer's
  compression).
- 520x340 play area, three frames (menu, game, hall of fame), mouse only as far as the instructions say.
  The instructions advise 16 or 24 bit colour.
- Libraries: only Windows ones besides `cncs232.dll`. DirectDraw and DirectSound are loaded on demand by `cncs232.dll`.
- No CD check, and the registry is only read to find the program that opens `.wri` files.

## Problems found by reading the code (all solved by our DLL, below)

- High scores: `kchisc.cox` uses the relative name `cncscore.ini`, so Windows puts it in the Windows folder. For a normal user
  that is redirected to `AppData\Local\VirtualStore\Windows`. It must go next to the game.
- The extensions are unpacked in `%TEMP%` at every start. This must go next to the game too.
- `cncs232.dll` reads `flags` from `cnc.ini` (Windows folder), normally missing.
- The help command opens `C:\OLLTWIT\Tubbies\Tubbies.html`, an absolute path.

## First runs (2026-12-30, hidden desktop, muted, low integrity: `tools/deskrun.c`)

The original exe runs unmodified in logic on Windows 11: title, game, end of time, name dialog, hall of fame, exit.
Those runs used a test copy: waveOutOpen and mciSendCommandA return an error, DSOUND.DLL renamed, scores in `.\cncsco.ini`.
Not tested in these runs: sound, music, Help, the Options menu, level 2 and up.

- Window: 520x340 client area, opened in the middle of the screen. The maximise command only centres it (code at the
  `0xf030` case): there is no enlargement, so on a large monitor the game is tiny.
- X button and Alt+F4: the program handles WM_SYSCOMMAND/SC_CLOSE (posts command 0x3f0) and exits with code 0 from
  title, game and hall of fame. A bare WM_CLOSE, which Windows does not send for the X, crashes it (null surface in
  cncs232.dll): use the `sysclose` action in tests, not `close`.
- Scores: the ini section is the **full path of the exe** (`[E:\...\Pie Tubbies.exe]`, keys N0..N9, S0..S9): moving
  the folder loses them. A fix must also give a fixed section name.
- `%TEMP%\Crt????.tmp\` holds the two .cox files and `Mid0.mid`; deleted at a normal exit, left behind if killed.
- Nothing written in VirtualStore or C:\Windows in these runs.
- Clicks in client coordinates: Play 86,323; High Scores / Exit 430,323; purple 257,112; yellow 260,218; orange 90,145.

## Our DLL (`wrapper/`, loaded as `winmm.dll` by the unchanged exe)

- Forwards winmm; hooks by import table, only if the timestamps are those of this exe and this `cncs232.dll`.
- Files: `%TEMP%` becomes `temp\` next to the game (removed at exit when empty); scores go to `PieTubbies-scores.ini`, fixed
  section `[Scores]`; `cnc.ini` is not read; Help opens the local `Tubbies.html`. Help pauses the game until "Continue": original.
- Window: the engine can stretch its picture and convert the mouse back. The author left it off; we set flag 0x10 of the
  application header (`0x0043D8E8`) and flag 2 of the surface (`cncs232.dll` ordinals 16 get, 58 set, **stdcall**).
  Then: first size from the screen, resizing in proportion, maximize, Alt+Enter borderless full screen, black bands.
  `kcbutton.cox` moves the buttons by itself, we only scale their font (from its real height: bitmap fonts round up).
- Settings: `PieTubbies.ini`. Tests: `PIETUB_LOG_LEVEL`, `PIETUB_NOSOUND` (1 no devices, 2 real devices but silent), `PIETUB_NOHELP`.
- Build: `build.bat`, then `python tools/build.py` makes `game/` (keeps settings and scores).

Checked on 2026-12-30, hidden and muted: window at 100%, 200%, automatic size, maximized and full screen (aiming: see below); score saved and
read back; sizes, maximize, full screen and back; Help, About, hiding the menu; exit code 0 and `temp` removed; sound
devices and MIDI file open. The user then played it with the
real mouse and it works. **Not tested: levels after the second, resizing by dragging the border.**

## Mouse when enlarged (bug found by the user, 2026-12-30)

The engine reads the real cursor (GetCursorPos), not the click message, and converts it only if flag 0x10 is also in the running
game's copy of the header flags (`0x0043E1A4`), remade at every frame. The first DLL set only the header: every click missed. Now our
GetCursorPos hook sets the copy just before it is read. The hidden tests above had not caught it (the scores in them prove
nothing about aiming): use `PIETUB_TESTMOUSE=1` (cursor = last posted mouse move; `tools/run_test.sh` sets it) and the log line
"click at x,y: the game sees x,y". With it: 1400-1600 points and level 2 at the automatic size and in full screen;
deliberately wrong clicks 100 points.
