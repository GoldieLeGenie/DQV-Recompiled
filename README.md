<p align="center"><img src="icon/DragonQuestV.png" width="200" alt="Dragon Quest V PC icon"></p>

<p align="center"><a href="https://ko-fi.com/goldiie"><img src="https://ko-fi.com/img/githubbutton_sm.svg" alt="Support me on Ko-fi"></a></p>

# Dragon Quest V: native PC version

*Dragon Quest V: Hand of the Heavenly Bride*, the Nintendo DS game, runs natively on Windows without an emulator. It is built from the game's decompilation: the game's own code compiled for the PC, with a PC layer for the window, HD rendering, sound, files and controls.

**No game data is included**: you need your own European Dragon Quest V ROM. This is a fan project, not affiliated with Square Enix.

The whole story has not been played through yet. Errors are written to `saves\journal.txt`; a message box says when the game has to stop.

## Installing

Run **`DQV-PC-Setup.exe`** and drop your files onto its window (or click the drop area to browse): your European Dragon Quest V ROM (`YV5P`, a `.nds` file or a `.zip` that contains one) and, for the HD sound, the Android version's `main.*.obb` and `patch.*.obb` (optional). Choose the folder, then **Install and play**: the installer builds `DragonQuestV.exe` with your data inside, checks it and starts it.

To update, close the game, run the new installer on the same folder without a ROM and click **Update and play**: the packed data and the `saves` folder are kept. To uninstall, delete `DragonQuestV.exe` and its shortcut (and `saves` if you no longer want your progress).

The installer contains no game data: it is the only file to share. Reading a `.zip` uses Windows PowerShell.

## Playing

Double-click `dist\DragonQuestV.exe`. Every game resource is packed inside it, so it can be moved on its own.

The game keeps its files in a `saves` folder next to the executable:

| File | Contents |
| --- | --- |
| `dqv_eur.sav` | the game save |
| `settings.ini` | the PC settings |
| `achievements.ini` | the achievements unlocked |
| `journal.txt` | the log (details of an error, if the game stops); `journal-precedent.txt` is the previous session's |

Moving the game together with its `saves` folder keeps your progress.

### Achievements

The 74 achievements of [RetroAchievements' set](https://retroachievements.org/game/4655) are earned in the game itself: when one is unlocked, a notification with its badge, its title and its description slides in at the bottom right of the screen. **Misc > Achievements** during a game, or "Achievements" in the adventure log menu, lists them on two pages (L / R): unlocked and missing. They are kept in `saves\achievements.ini`, for every adventure log. An adventure already under way earns at once what its save shows as done; battles with a condition have to be fought again.

### Default controls

| Action | Keyboard | Gamepad |
| --- | --- | --- |
| Move / choose | Arrow keys | D-pad or left stick |
| A (confirm) | Z or Space | A |
| B (cancel) | X, Backspace or Escape | B |
| X / Y | S / A | Y / X |
| L / R | Q / W | LB / RB |
| Start / Select | Enter / Right Shift | Start / Back |
| DS touch screen | Left click on the bottom view | |

Letters follow the active keyboard layout (AZERTY included). Keys and buttons are stored in `saves\settings.ini`.

Function keys:
- **F8**: 16:9 picture or the DS screens' width.
- **F9**: window size.
- **F10**: stretch or keep proportions.
- **F11**: fullscreen.
- **F12**: PNG screenshot, saved in `%APPDATA%\DQV-PC`.

## What's new

- **16:9 picture**: both DS screens are joined into one in towns, dungeons, battles and on the world map. "DS screens" in the settings keeps the original layout. Scenes that need two screens (casino, for one) place them side by side.
- **HD rendering**: the 3D is drawn by the graphics card at the window's resolution, with supersampling, and smoothed textures and characters (both can be turned off to keep the DS pixels). Frame rates above 60 are interpolated.
- **Zoom**: mouse wheel, numpad or right stick, for the camera and for the monsters in battle.
- **Battles**: names, targets and damage follow the monsters; battle speed up to x4, the music keeps its tempo.
- **DS sound**: the game's sequences, instruments and samples are played by a reimplementation of the DS sound hardware, mixed at 48 kHz.
- **HD sound (optional)**: with the Android version's data file, the smartphone version's music and sound effects replace the DS synthesizer. The setting **Sound: DS / HD** is offered only when the `.obb` was given.
- **PC settings**: in the game's own style, from **Misc > Settings** or the adventure log menu: display, sound, language, text and battle speed, keyboard and gamepad.
- **74 achievements** (see [Achievements](#achievements)).

## Building

Only needed to compile the game yourself: with `DQV-PC-Setup.exe`, playing needs neither Visual Studio nor CMake.

The project contains no game data: it comes from your own copies of the game. Put them in the `ROMandOBBfileHere` folder:

| File | |
| --- | --- |
| Your **European Dragon Quest V ROM** for Nintendo DS (game code `YV5P`): the `.nds` file, or a `.zip` that contains it | required |
| The **Android version's data file** (`main.xxxxx.com.square_enix.android_googleplay.dq5.obb`, and its `patch` file if there is one) | optional: HD music and sound effects; without it, the game uses the DS sound |

You also need:
- Visual Studio 2026 or 2022 (the free Community edition is enough) with the **Desktop development with C++** workload, which brings the Windows SDK and CMake (with Visual Studio 2026, CMake 4.2 or later: the one it comes with is);
- Internet access on the first build: SDL3 and stb_vorbis are downloaded and checked.

Then double-click **`build.bat`**, or run in a terminal:

```bash
powershell -ExecutionPolicy Bypass -File .\build.ps1
```

The window stays open at the end: it shows `Created dist\DragonQuestV.exe`, or an `ERROR:` line saying what is missing (Visual Studio's C++ workload, CMake, the ROM). The first build takes a few minutes.

The script:
1. compiles the game;
2. if the `assets` folder is missing the game's data, extracts it from the ROM (the ROM's own file system, unchanged); another ROM than the European Dragon Quest V is refused;
3. if it is missing the HD sound and an `.obb` is there, extracts its sounds (an `.obb` without sounds only gives a warning: the game keeps the DS sound);
4. packs everything into `dist\DragonQuestV.exe`;
5. copies the installer to `dist\DQV-PC-Setup.exe`.

The extraction is done only once: later builds reuse `assets`. To redo it, delete `assets` (or only `assets\data\SOUND\MOBILE` for the HD sound).

The build is 32-bit (Win32), because the original game resources contain 32-bit pointers; it runs on 64-bit Windows. Intermediate files go to `build32`, which can be deleted afterwards: only `dist\DragonQuestV.exe` matters.

### Project contents

| Folder / file | Contents |
| --- | --- |
| `game\` | the game's sources (decompilation) and the parts of the DS SDKs it uses |
| `native\` | the PC layer: window, OpenGL rendering, sound, files, settings, and the installer |
| `ROMandOBBfileHere\` | where you put your ROM and `.obb` (never added to git) |
| `assets\` | created by `build.ps1`: the game's data extracted from your ROM and `.obb` (never added to git) |
| `icon\` | the game's icon (`DragonQuestV.ico`, built into the executable) |
| `addons\` | the PC version's additions: the achievements' badges |
| `cmake\` | placement of the game's modules (DS overlays), the installer's embedded engine |
| `build.bat` | double-click to run `build.ps1` |
| `build.ps1` | builds the game and creates `dist\DragonQuestV.exe` and `dist\DQV-PC-Setup.exe` |

### Diagnostics

Environment variables read by the game, for development:

| Variable | Effect |
| --- | --- |
| `DQV_AUDIO_DUMP=file.raw` | writes everything heard (48 kHz, 16-bit stereo, raw) |
| `DQV_PRESS=frame:mask[:frames],...` | holds DS buttons at given game frames (A=1 B=2 Select=4 Start=8 Right=16 Left=32 Up=64 Down=128 R=256 L=512 X=1024 Y=2048) |
| `DQV_ACHIEVEMENT=frame:index` | unlocks an achievement (its place in the list) |
| `DQV_PARTY=frame:index[@level],...` | replaces the party |
| `DQV_WEAK=1` | leaves the monsters a single HP |
| `DQV_PROFILE=n` | timing of the game's stages every *n* frames (`gpu` for the graphics card) |
