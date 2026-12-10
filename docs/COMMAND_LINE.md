# Command-line options and the data folder

For players who start the game from another launcher (RecompLauncher), a Steam shortcut, a Steam Deck / Bazzite
setup or a script. Windows, Linux and Mac work the same way.

## The options

Write them after the program's name. The same options work on the launcher ("Pokemon XD Launcher.exe", the Linux start
script, the Mac app) and on the game itself (`xd.exe`, `xd`); the launcher hands them on to the game it starts.

| Option | What it does |
|---|---|
| `--disc <file>` | Use this disc image. A disc that loads is remembered, as always. Writing just the file (`xd.exe "C:\games\xd.iso"`) still works. |
| `--fullscreen` / `--windowed` | Full screen, or a window, for this start. |
| `--data-folder <folder>` | Keep saves, settings, logs, the shader cache and mods in this folder for this start. A new folder starts empty: a clean copy of the game. |
| `--preset original` / `--preset enhanced` | Play with this preset for this start (Original is exactly the GameCube game). |
| `--save <name>` | Load the save with this name (the names on the launcher's Save page, or its id such as `s2`). A name that does not exist is reported, with the names there are, and the game does not start. |
| `--replay <file>` / `--turn <number>` | (`xd.exe` only) Watch a saved battle replay file; `--turn` starts it at that turn. See docs/REPLAYS.md. |
| `--no-launcher` | The launcher, the Linux start script and the Mac app go straight into the game with the remembered disc (or `--disc`). The program you started stays open until the game ends and gives back the game's exit code, so a Steam shortcut follows the game itself. |
| `--help`, `--version` | Print the options / the version and stop. |

Rules:

- An option is for that start only and is never saved. (Settings you change inside the game or the launcher are saved as
  always, and a disc that loads is remembered.)
- A start with options is an ordinary player start. Nothing here makes it a "test run" (`games/xd/src/xd_test_run.h`).
- `--preset original` is the same as the `XD_PRESET=original` switch: the pure GameCube game. The comparison-run switch
  `XD_REQUIRE_ORIGINAL=1` is not an option and works as before.
- A mistake (an unknown option, a missing value, a preset that does not exist) is said in a window and in the console, and
  the program ends with exit code 2.

Examples:

    Windows   "Pokemon XD Launcher.exe" --no-launcher --fullscreen --preset enhanced
    Linux     ./"Pokemon XD Launcher.sh" --no-launcher --disc "/games/Pokemon XD.iso" --windowed
    Mac       open -a "Pokemon XD" --args --fullscreen
              "Pokemon XD.app/Contents/MacOS/xd_launcher" --no-launcher --save "Nuzlocke run"
    A second set of saves, kept apart:   --data-folder D:\xd-test

## Where your data is kept

Saves, settings, mods, logs, bug reports and the shader cache are in one data folder:

| System | The "user folder" (recommended) | "Portable" |
|---|---|---|
| Windows | `%APPDATA%\Pokemon XD` | the folder `portable` next to `Pokemon XD Launcher.exe` |
| Linux | `~/.local/share/Pokemon XD` (or `$XDG_DATA_HOME`) | the folder `portable` next to `Pokemon XD Launcher.sh` |
| Mac | `~/Library/Application Support/Pokemon XD` | the folder `portable` next to the app (the app must sit in a folder you can write to; a freshly downloaded app that macOS runs from a read-only copy must be moved first) |

The user folder survives deleting or updating the game folder. Portable is for a USB stick or one self-contained folder.

- **First start.** On a new install the launcher asks once which of the two you want ("Where should your data be kept?").
  Closing the window without choosing uses the user folder and asks again next time.
- **Launcher, Save page, "Where your data is kept"**: *Open data folder*; *Move my data...* (user folder <-> portable);
  *Remove all game data...*.
- **Move my data** copies everything into the other place, checks the copy (every file is there with the same size; saves, settings
  and lists are compared byte for byte), only then writes the small file `data_location.json` that makes the switch, puts the
  old folder in the recycle bin / trash (never deletes it), and starts the launcher again. If anything is wrong it stops
  before the switch and your data stays where it was. It will not copy into a folder that already has something in it.
  It needs the game closed.
- **Remove all game data** names the folder, says how many saves will be deleted, and offers *Export my saves first...* (a copy
  of every save as `.gci` in a folder you choose). It deletes the contents of the data folder (not the game or the launcher)
  and closes the launcher. It is not offered for a folder you gave with `--data-folder` or set by hand, which could hold other things.
- The switch is the file `data_location.json` (`{"version": 1, "mode": "portable"}`). In the player's folder layout
  (`Pokemon XD PC\` with `game\` under it) the launcher writes it next to the starter program, above `game\`, so an update's new
  `game-<version>\` folder finds it too. Writing it by hand still works, next to the starter or inside `game\`.
- `--data-folder` wins over everything for that start. With it the shader cache lives in `<folder>\cache` (in portable mode
  too), so "everything in one folder" is true.
- Testing: with an `APPDATA` of the test's own, the file is ignored unless `XD_LOCATION_FILE=1` is set.
