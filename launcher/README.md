# launcher/

The launcher is the small window you start first: **`Pokemon XD Launcher.exe`** in the player's folder (below), which
starts **`xd_launcher.exe`** (in `build\release\bin`, next to `xd.exe`; starting that directly works too).
Choose your disc, how you want to play, your controls and mods, then press **Play**.

## The pages

- **Disc**: "Choose..." opens a normal Windows file picker; pick your Pokemon XD disc image (.iso, .rvz...).
  It is checked the same way the game checks it (right version, complete, unchanged). The first check of a
  new file reads it all (a few seconds, with a progress bar); after that it's remembered. The launcher
  remembers the disc for next time (`system.disc_path` in settings.ini). Below: "Icon and shortcuts".
- **Extra assets**: discs of OTHER games the port can borrow assets from (below, "Extra assets"). Today one row, Pokemon Battle Revolution (USA): "Battle Revolution battle models".
- **Preset**: Original (the GameCube game, the default), Enhanced (the recommended improvements) or Custom
  (your own mix). Below it: everything that is different from the GameCube game right now.
  - *First start* (0.4.2): a new install (no settings.ini yet) is asked once, in a window over the launcher, "How do you want
    to play?": **Original** (exactly the GameCube game; a list "Not available in Original") and **Enhanced** (recommended).
    "Play Enhanced" is focused. Enhanced is the default of a new install: it is applied at once, so closing the window
    (Escape or the cross) without choosing leaves Enhanced, and the question comes again at the next start
    (`preset_pending=yes` in launcher.ini in the settings folder; a choice writes `preset_asked=yes` and settings.ini).
    A player who already has a settings.ini is never asked. The Preset page's "What's the difference?" opens it any time.
    It comes before the updates question. Scripted runs are not asked unless `XD_LAUNCHER_ASK_PRESET=1`; script steps
    `welcome`, `welcome:original|enhanced|close`. Test: `python tools/test_launcher_welcome.py --build <bin>`.
- **Settings**: every setting, in tabs (Video, Audio, Gameplay, System). Each says what it does; a purple
  "Changed" line means it's not as on the GameCube. Greyed-out settings don't do anything yet. "Back to
  Original on this page" undoes the page.
  - *Photo mode* (Video tab, on in Enhanced, off in Original; "Photo mode key", F8 at first): in the game, the key
    pauses the game and opens a small window over it. Move a free camera with W A S D (E/Q up and down, Shift
    faster, Ctrl slower), look around with the right mouse button held (wheel: speed), tilt with Z/C; or a
    controller (sticks, triggers up/down, shoulders tilt, A photo, Y reset, X hide 2D, B/Start back). The window
    has speed, field of view and tilt sliders, "Hide menus and text (2D)", the photo size (as the game draws, or
    640x480 up to 5120x3840) and **Take photo** (or P). Photos are PNG files of the picture itself (no window
    border, no black bars), in `%APPDATA%\Pokemon XD\photos`. H hides the window, R resets the camera, the key
    again (or Esc) goes back: the game carries on exactly where it was, as if no time had passed. The camera only
    sees what the game drew for that moment, so things outside the game's own view may be missing.
  - *Full screen* / *Borderless window* (Video tab, off in every preset: they are yours, like the volumes): full
    screen covers the monitor without changing its resolution or refresh rate (desktop full screen); borderless is
    a window without frame over the whole monitor. Both also on the game's SETTINGS page, and **Alt+Enter** in the
    game switches full screen; every change works at once and is kept.
  - *Pause in the background* (System tab, on in Enhanced, off in Original): the game and its sound stop while its
    window isn't in front and carry on when you come back, as if no time had passed.
  - *Controller in the background* (System tab, off in every preset): a controller keeps working while the game's window isn't in front (for a stream
    overlay); SDL's joystick background-events switch, so controllers only, never the keyboard. Needs *Pause in the background* off.
- **Controls**: a tab for each of the four GameCube controllers, each in cards:
  - *Controller N*: which PC controller plays as it (Automatic = the first free one, None = keyboard only, or one
    of those plugged in, listed by name; plugging one in or out shows at once). Controller presets: Auto (the
    standard buttons of whatever it reports itself as), GameCube controller (adapter: Nintendo's WUP-028, or a
    Mayflash in Wii U mode), Xbox, PlayStation, Switch Pro (by the letters printed on it). Keyboard default
    (Dolphin's keys for controller 1; none for 2-4, or "Copy controller 1's keys"). Rumble on/off and "Test rumble".
  - *Try it*: what the game reads from this controller right now, drawn as a GameCube controller: both sticks
    (with the deadzone ring), L and R (analog value, click point, click), every button, and the numbers PADRead
    returns. "Try the keyboard" lets the keys play it (meanwhile keys don't work on the page; Esc ends it).
  - *Buttons*: every GameCube button and stick direction with its keys and PC-controller buttons. Click one,
    then press the new key or button (Esc cancels); "..." adds a second one, sets none, or the standard one.
    Violet = changed. "Reset this controller to the defaults" (keeps which PC controller plays). Below them the
    port's own actions, which are not GameCube buttons: *Fast-forward* (Tab on controller 1's keyboard, the right
    stick pressed in on every PC controller; works only while Settings > Gameplay > Fast-forward key is on).
    Script: `key:fast_forward=43`, `padbutton:fast_forward=back`.
  - *Sticks and triggers*: deadzones, L/R click points (for triggers without a click), button layout, walk tilt.
  - *A controller the program cannot use yet* (0.7.5, branch pads-075; `engine/controls` pad_setup.h / pad_sdl.h /
    pad_windows.h): the card lists EVERY joystick SDL sees. One with no mapping (SDL has none for it: a cheap or new pad
    that is not in SDL's list, e.g. a "Switch 2" Horipad in its PC mode) shows by name as "(not recognised)" with its USB
    ID and counts, and a **Set it up...** button, instead of "No PC controller is plugged in". If SDL sees nothing but
    Windows lists a game controller (SetupAPI, HID class "game controller" / usage gamepad / joystick), the card says
    that and what to try (the PC / Switch mode switch, no hub, close Steam / DS4Windows / HidHide). Nothing for a pad SDL
    already knows, a Deck, a Steam virtual pad or the GameCube adapter.
    **Set it up...** opens a page (it replaces the Controls page until it ends; works with the mouse or the keyboard, the
    pad itself cannot be used yet): 16 steps (A, B, X, Y, Start, Z, L, R, D-pad up/down/left/right, main stick left + up,
    C stick left + up), each waiting for the press (`padsetup::Detector`: a button, a hat direction or an axis that moved
    0.6 from where it rested; things held at the start of a step are ignored). Skip, Back, Start over, Cancel. A control
    cannot be given to two steps; a stick step needs an axis. Triggers resting at -1 become `a4`, at 0 `+a4`, at +1 `a4~`,
    or a button; a D-pad may be a hat, buttons or two half axes; a stick that goes the wrong way gets `~`. When every step
    is answered the mapping string is put into SDL and the pad is TRIED LIVE (buttons light up, bars move; the pad does not
    move the launcher's focus meanwhile); **Save this set-up** writes it to `<data folder>\pad_mappings.txt` (one SDL
    mapping per controller MODEL = GUID, so a second identical pad is set up too). Unplugging in the middle waits for the
    same model to come back and goes on from the same step. A pad that was set up shows "set up by you" and **Forget this
    set-up** (removes the line; SDL has no call that takes a mapping back, so the launcher hides the pad for the rest of
    the run and it is gone at the next start). An optional `gamecontrollerdb.txt` (SDL's community list) in the data folder
    is read as well; the player's own set-ups win. The game (xd.exe) reads both files as SDL hints before SDL starts
    (`PortInput_PadSetupHints`, platform/input/gc_adapter_log.cpp) and again 2 seconds later; the launcher adds them with
    `SDL_AddGamepadMapping` at start. `XD_PAD_MAPPING_DIR=<folder>` moves both files (tests).
    **Log**: one `[pads]` block (SDL version, hints, then one line per joystick: name, VID/PID, version, GUID, buttons / axes /
    hats, type, "RECOGNISED as a gamepad (...)" or "NOT recognised (no mapping)", the path SDL gave it (the driver), the
    mapping; then Windows' own list) at launcher start, when the Controls page opens, when a controller comes or goes, after a
    set-up is saved or forgotten, and in the game at start, 2 seconds later and whenever a joystick comes or goes: so a
    Reports page export / F10 report carries it. Reading only: the game's input timing and recordings are unchanged.
    Tests: `pad_setup_test` (platform/tests: the builder, the file, SDL virtual joysticks of five layouts, two identical pads,
    unplug, forget, the hint path the game uses), `python tools/test_launcher_pad.py --only padsetup,padsetup_axes` (script
    steps `fakepad:add:hat|axes`, `fakepad:button|axis|hat:<n>:<v>`, `fakepad:remove`, `padsetup:start|skip|back|restart|
    save|cancel|forget`: a virtual joystick SDL has no mapping for). NOT seen: a real unrecognised pad.
  Remapping is a preference, not a gameplay setting: it is allowed in every preset, Original too, and never
  makes a run "not Original" (it decides how you press the GameCube's buttons, not what the game does). The
  defaults are the GameCube layout. xd.exe reads the same settings.ini (`[keyboardN]`, `[gamepadN]`, docs/SETTINGS.md)
  and follows changes and plugged-in controllers while it runs (platform/input/controls_apply.cpp).
- **Mods**: the mods in your mods folder, with on/off and order (lower in the list wins). "Mod list" switches
  between lists (for example one for a randomizer run); "Open the mods folder" shows where mods go.
  Each mod shows its kind (looks and sound: any time; read at start: restart; changes the world or the rules: new
  playthrough). New-playthrough mods are chosen for a new game on the game's New Game setup screen (after NEW GAME;
  setting "New Game setup screen", off in Original) and then stay with that save (docs/PLAY_SETUP.md).
  0.6.0: turning a mod on offers to turn on what it requires and puts the list in a working order ("Put in working
  order" does it on demand); a mod that can't be used says why (missing or too old requirement, conflict, another game,
  a compatibility patch without its mod); same table value / story room / script hook clashes are named with which mod
  wins. "Check for mod updates" asks first, then asks the mods' update links (https only), shows version, notes and
  permissions (an added one is named), downloads into a temp folder, checks size, sha256, the system's virus scan
  (Windows) and the full safety scan, installs after a second yes and keeps the old version ("Roll back to x"); updates
  must be signed by the author's key, pinned on first use; an update that changes what a playthrough uses is held back
  unless chosen. "Save this list to a file..." / "Use a list from a file..." share "these mods, these versions, this
  order". Code: launcher_modupdate.cpp, engine/modupdate; docs/modding/sharing.md, docs/UPDATER.md "0.6.0". Test:
  `python tools/test_modupdate.py --build <bin>`.
  0.7.0: under each mod, **Check this mod** (the checker library in the launcher: a report window in plain words with safety, permissions,
  problems, warnings, notes, the XD / XG tags and, with the disc chosen, what the game's own loader found) and **Pack for sharing...**
  (a save window, then the packer; refuses game data and anything unsafe); the first switch-on of a mod in a session is checked first (a window
  only for a problem, a warning or a safety finding: "Keep it off" is the default, B too). Controller: each finding is a focus row, so a long
  report scrolls by D-pad. Code: launcher_modtools.cpp (engine/modcheck); steps `modcheck:<id>`, `modpack:<id>=<zip>`, `modon:<id>`,
  `modtools:on|close`, `wait:modtools`. Tests: `launcher_modtools_test.exe` (no window), `python tools/test_launcher_pad.py --only modtools`.
- **Save**: **Saves**: the list of your saves (README section "Several saves" below). The circle at the left of
  a row marks the save the game loads. A click on a row opens that save right under it: trainer, play time,
  money, party (only shown), its playthrough setup, and **Backups**: one line ("4 kept, newest <when>") with
  "Show backups" for the copies the game keeps by itself (README section "Save backups" below), newest first,
  each with when it was taken, which save (its own comment line and save time), the card and the size;
  "Restore..." (asks first: "this replaces your current save; the current one is backed up first"; not while the
  game runs), "Open folder". The buttons for that one save (Rename, Duplicate, Export, Delete) are in the same box.
- **Reports**: the bug reports the game made (README section "Reports" below): F10 ones and the ones it makes by
  itself after a crash, a stop or a hang. Newest first, each with its kind, where in the game it was and its size;
  the selected one shows its screenshot, what's inside (every file, in plain words) and its info.txt. (Files: info.txt, screenshot.png, recording.txt, log.txt, settings.ini, mods.ini, textures.txt, tasks.txt = what the game was waiting for, crash dump; all described in plain words by launcher_reports.cpp's Describe.) "Export..."
  saves a copy as a zip, with a name and in a place the player picks; "Open folder" and "Delete..." (asks first).
  "Save my last play session..." saves the last time the game was played as one zip (log, button presses, card
  copies, settings) when the game made no report, e.g. it froze and was closed.

The Disc page ends with **Version and updates**: the version (from `version.txt` in the game folder, else the
build's own), and, in a build with an update address, the updater's switch, "Check now", what was found and "Go
back to the previous version" (below, "Updates").

At the bottom: the disc, the preset and the mods in use, "Keep this window open" (otherwise the launcher
closes when the game starts) and **Play**.

Everything is saved as you change it, into `%APPDATA%\Pokemon XD\settings.ini` and `mods.ini` (the same files
the game reads). You can still start `xd.exe` directly (drag the disc onto it); it uses the same settings.

## Reports

Reports stay in their folder (`%APPDATA%\Pokemon XD\reports`, or the portable folder): nothing is sent anywhere,
there is no upload, no email and no network code. To share one, the player exports it and sends the file themselves.

- The list: every `report_<date>_<time>[_crash|_stop|_stuck]` folder (games/xd/src/bug_report.cpp writes them),
  newest first: date and time, the kind in words (F10 report / Crash / Stopped / Stuck), the moment from info.txt
  (`map Phenac City (0x064)` and the game frame; the map line is new, from `PortXD_ReportMap` in warp.cpp, so
  older reports show only the frame) and the size. The page looks at the folder again every two seconds while it
  is open, so a report made meanwhile appears. Arrow keys move through the list (it follows the keyboard).
- **Export...** opens Windows' Save window (`SDL_ShowSaveFileDialog`) in Documents with the name
  `report_<date>_<time>.zip`. The zip is made fresh from the folder (`launcher::reports::Export`, compressed like the
  game's own zip: deflate for every file it makes smaller, pictures stored; `port_zip::Store` in platform/os), with
  two choices:
  - *Hide my Windows user name* (on): in every text file (info.txt, log.txt, settings.ini, mods.ini,
    recording.txt...) the profile folder (`C:\Users\<name>`, also with `/` or doubled `\\`) becomes
    `%USERPROFILE%`, a path segment that is exactly the name (and its short form `NAME~1`) becomes `%USERNAME%`,
    and so does a value word that is exactly the name in `key=value` / `key: value` lines. The name inside other
    words is left alone ("sam" in "sampling" or in `C:\Users\samuel`). Pictures and the crash dump are not text
    and are copied as they are.
  - *Include the crash dump* (off): crash.dmp / stop.dmp / stuck.dmp, a snapshot of the program's memory; it helps
    find a crash but may hold bits of anything that was in memory, so it is left out unless ticked.
  The screenshot and the recording are always included (the page says the screenshot shows only the game window).
  info.txt in the export ends with a line saying which choices were made. The report folder itself is never changed.
- **Delete...** removes the folder and the zip the game made next to it (exported copies stay).
- **Save my last play session...** (top of the page, there even when there are no reports): for a game that
  stalled, froze or was closed without a report. A window lists the play sessions, newest first (when it
  started, how long it ran, size, how it ended: closed normally / not closed normally / never started playing /
  very short, and how many reports it made); the newest is chosen, any older one can be picked. Below: "Hide my
  Windows user name" (the same switch and the same scrubbing as Export), what's inside (every file, its size, in
  plain words), "Save..." (Windows' Save window in Documents, name `session_<date>_<time>.zip`).
  - A **session** is one run of xd.exe started as play (not test runs): its log `logs\play_<date>_<time>_p<pid>.log`
    with the recording `recordings\play_<date>_<time>_p<pid>.txt` of the same process started up to 10 minutes after
    it (and before the next log), plus that recording's `.cards\` folder (the card at the start and after each save),
    and every report folder whose time falls between its start and two minutes after its files were last written.
    A recording without a log is a session of its own. Length = last write of its files minus its start, so a
    crashed or killed run (half-written log, no END line in the recording) works, and so does one still running
    (the zip is made from what is on disk at the moment of saving).
  - **Which files**: info.txt (made fresh: launcher version, the recording's port commit and decomp snapshot lines,
    start, length, last game frame, whether it ended normally, the reports, the choice below, every file with what
    it is), the log (its last 16 MB if longer), the recording, the card copies, each report's files (crash dumps
    left out: the window says to use Export on the report for one), settings.ini and mods.ini as they are now.
  - **Short sessions**: when the chosen session recorded under 600 game frames (10 s) or has no recording at all
    (a start that never got to play, or the game opened again after the problem only to close it), the session
    before it is put in too, under `previous session/`, and info.txt and the window say so.
  - **Kept small** (0.2.2; tester exports were 28 MB and got re-compressed by hand): every file deflated where that
    helps; each report's screenshot saved as JPEG (quality 90; Windows' image codecs, `port_zip::AsJpeg`; a report's
    own Export keeps the PNG); a file byte for byte the same as another left out (the copy nearest the top stays:
    settings.ini, mods.ini, identical screenshots/recordings); a report's recording.txt, which is the session's
    recording up to the report plus a few lines, kept only as those lines (`recording.rest.txt`). `shortened.txt`
    in the zip lists each (tab-separated `jpeg` / `same` / `prefix` lines) and info.txt says so;
    `python tools/unpack_export.py <zip> <folder>` unpacks and puts every left-out file back, byte for byte (the
    PNGs stay JPEG). Tester 1's session (23 reports): 27.9 MB -> 3.6 MB, exported in 0.7 s; all 123 other files came
    back identical. Measure one: `launcher_reports_test.exe --export-session <data folder> <out.zip>`.
  - Nothing is sent: the player saves the file and gives it to the developer. The game's own files are only read.
- **On a phone (Android, 0.8.7)**: the first page has a "Save a report..." button (card "Something went wrong?") that writes ONE zip through
  the system's Save window (the same hand-over as Export): `info.txt` (app version, build commit and decomp snapshot, device
  and Android version, free / used memory, the Extra assets state, which pack-making logs finished), the newest 2 launcher logs and 2
  game logs (each at most its last 4 MB), every pack-making log (`pack_making/<id>.log`), `settings.ini`, `mods.ini`. Personal paths are
  hidden as on a PC (`launcher::reports::ScrubPhone`: the shared storage's folder is `%USERPROFILE%`, a picked file's `content://`
  address is cut to its file name; no checkbox, always on). Nothing is sent. A pack maker (Extra assets page) keeps its log
  `extra_assets/<id>.log` after a run that failed or was cut off (the app ended); at the next start a log without a `done` or `error`
  line (`extra::LogFinished` / `UnfinishedLogs`) shows the note "The last pack making did not finish. You can save its log for a bug
  report." at the top of the first page ("Save the log..." / "Not now"; Not now writes `<id>.log.seen` with the log's size, so only a
  newer or longer log asks again). The same log can be saved as a zip with "Save the pack-making log..." on the Extra assets page (shown
  while a log exists). Script steps: `phonereport:<file.zip>`, `packlog:<file.zip>`, `packnote:look`. Tests: `launcher_reports_test`
  (TestPhoneReport), `launcher_extra_test` (TestUnfinishedLogs); docs/ANDROID.md 34.
- Code: `launcher/launcher_reports.cpp` (game-neutral: folders, info.txt lines, scrubbing, the export zip, play
  sessions: `ListSessions`, `BundleFor`, `ExportSession`) and `DrawReportsPage` / `DrawSessionWindow` in
  launcher_app.cpp; the folders come from `GameInfo::reportsFolder`, `logsFolder`, `recordingsFolder` (XD: the
  user folder's `reports`, `logs`, `recordings`). Test: `launcher_reports_test.exe [temp folder]` (scrubbing
  cases, listing, export read back, delete; sessions: matching log/recording/cards/reports, a killed run's
  half-written recording, the short-session rule, the session zip read back and scrubbed; a shortened session zip:
  JPEG screenshots, copies left out, recording rests, put back from shortened.txt).

## Extra assets

**Export packs for a phone (0.8.1; Windows, Linux, Mac).** A card at the top of the page lists the packs installed in `<data folder>/extra_assets`
(each source's folder, its second and third folder, e.g. `pbr`, `pbr_gen4`, `usum`, `usum_gen57`, `colosseum`) with a tick each (all ticked at
first). "Export packs for a phone..." asks where to save the zip, then writes it on a thread of its own with a progress bar. The zip holds each
ticked pack's folder and its `<folder>_version.txt` / `<source>_version.txt` files at the top level, so the phone app's "Use a pack from a PC (.zip)"
(`engine::update::ExtractZip` into its `extra_assets`) puts them where the game looks. Refused with a plain message: over 4 GB or 65534 files in one zip
(export fewer packs at a time), a file over 1 GB. Not shown on the phone.

The page is in tabs, like Settings: **Models** (Ultra Sun / Ultra Moon first, then Battle Revolution, then Colosseum), **Languages** (the European and Japanese packs) and **Other** (HD texture packs; the tab only exists when there is something for it). A line above the tabs says what is installed. With a controller LT / RT switch tabs. A source says which tab it is on with `ExtraSource::tab` and `tabOrder`. Script: `extratab:<models|languages|other>`.

A page for the discs of other games (not the game the port plays) whose pictures or models the port can use. The list
of sources is a small table (`GameInfo::ExtraSource`, XD's rows in `games/xd/launcher/xd_extra_sources.cpp`): id, the
disc's name, the game IDs it accepts, what it provides, how it is made, the setting that remembers the disc's path, the
description file's id, and the converter program. Two rows: Battle Revolution and Colosseum.

Extra assets are a **built-in feature of the port, not mods** (mods are things other people make and add through the
Mods page). What is made goes in `<data folder>\extra_assets\<source id>\` (e.g. `extra_assets\pbr`), never in the
mods folder, and it never appears in the Mods page, in mods.ini, in the bottom bar's MODS line or in a playthrough's
mod list.

- **Pokemon Battle Revolution (USA, RPBE01)** gives "Battle Revolution battle models": the Pokemon models of that disc
  (a Wii disc) turned into XD's model format, in `extra_assets\pbr`. XD keeps its own model for any Pokemon the
  converter couldn't convert.
- **Pokemon Colosseum (USA, GC6E01)** (2026-11-13, docs/COLOSSEUM_MODELS.md) gives "Colosseum characters": the trainer models of that disc
  (Wes, Rui and 72 others; a GameCube disc, .ciso works) in XD's model format, in `extra_assets\colosseum` (`models\<id>.pkx`,
  `characters.json`). Its converter is `pbr_models\colo_models` (same folder as pbr_models; `XD_COLO_MODELS_EXE` overrides it),
  it needs only the Colosseum disc (`ExtraSource::needsGameDisc = false`), the status counts `models\` (`modelsFolder`), and the
  page lists the names in `characters.json` (`contentsFile`). No switch: nothing in the game reads it yet (the online battle's
  trainer card will). Script: `extradisc:colosseum=<disc>`, `extramake:colosseum`; `tools/colo_models/proof_launcher.py`.
- **Pokemon Ultra Sun / Ultra Moon** (2026-11-18, `usum` row; docs/USUM_MODELS.md): the one row whose input is a FILE, not a disc image
  (`ExtraSource::dump = true`, `identify` = `xd::IdentifyN3dsDump` in games/xd/launcher/xd_n3ds_dump.cpp: reads the NCSD / NCCH headers
  only). Accepted: a DECRYPTED cartridge dump, `.3ds` or `.cci`, or a DECRYPTED digital copy, `.cia` (0.7.1), of Ultra Sun or Ultra Moon
  (product code CTR-P-A2A / A2B, any region). A `.cia` is told by its content (header size 0x2020, no NCSD mark), not its extension: the CIA
  header and the TMD give where content 0 starts (header, certificates, ticket, TMD, meta, each padded to 0x40; contents present by the
  index bits; content 0 = the game's NCCH, the same one a .cci holds as partition 0), and the converter (`tools/n3ds/ncch.py`) reads it in
  place at that offset, no copy. Refused with their own plain sentences (translated): an update `.cia` (title id high word 0004000E), a DLC
  `.cia` (0004008C), another title kind, an encrypted `.cia` (the TMD says the content is encrypted, or the NCCH is not NoCrypto: "export it
  decrypted with your own dumping tool"; the port never decrypts and never asks for keys). Also refused: a folder, another file, a cut-short file, another 3DS game (Sun / Moon / X / Y
  are named but not taken: untested / not supported). Make runs `usum_models --rom <dump> --xd-disc <your XD disc> --out extra_assets\usum`
  (progress per model, `done` line, exit 2 + `error` line for a wrong dump; `--version` feeds "Out of date: make again"). The result's
  mod.json carries `count` so the page says "Ready: 385 models". No switch: the model source is chosen per playthrough in the New Game setup
  (rule "Models: Ultra Sun / Ultra Moon"). The converter is the C++ program `usum_models_cpp` (docs/N3DS_CONVERTER_CPP.md; since 0.7.4 the only one: the frozen
  Python one is gone, and XD_USUM_CPP no longer exists), shipped as `game\usum_models\usum_models_cpp(.exe)` + its number lists by package_release.py,
  package_linux.py and package_mac.sh. Setting `system.extra_disc.usum` remembers the path.
  Script: `extradisc:usum=<dump>`, `extramake:usum`.
- **The Gen 5-7 pack from the same Make** (0.7.0; the `usum` row's third output `thirdFolder` = extra_assets\usum_gen57, docs/GEN57.md section 15): before it starts the page asks
  "This takes a while" (`thirdWarning`, Start making / Not now); the bar then names the stage ("Converting models 120/314", "Rendering faces"; the converter's `stage <id> <from %> <to %>`
  lines, `StageText`) and fills one bar for the whole run. The job keeps running while the player uses the launcher; Play starts the game but the launcher stays open until the job is done
  (`ExtraRunning`). Cancel (or closing the window) keeps `usum_gen57.work`; the card says "It was started and stopped" and the button says "Continue". Script: `extraconfirm:<id>`
  (Make with the question answered Yes; `extramake` opens the question only), `wait:extrastage=<stage>`. Controller: the question is a modal with `BackPressed()` and the focus on "Not now"
  (`test_launcher_pad.py --only extragen57`).
- **Mods' "Make ..." rows while another make runs** (0.9.13): the rows of the mods that are on (Safari Zone, Battle Tower...) are added to the page
  right away, also while a make job runs (`ExtraAddLateModRows`; rows are only appended into room reserved by `ExtraStart`, so the running job and
  the look threads keep their rows). Such a row says "Waits for the current make to finish." instead of its Make button (`ExtraState::late`,
  `OtherExtraJobRunning`; also no automatic make for it meanwhile). When the job ends, the rows are rebuilt as always. Test: `tools/test_launcher_polish0913.py`.
- **Remove what was made** (every row, 2026-11-18): a small button under the card when a result exists, a question window (Remove it / Keep it;
  B = keep) and then `extra_assets\<id>` (and the second output, and any `.tmp` / `.old`) is deleted; the status goes back to "Not set up".
- Per source: **Choose disc...** (the Disc page's file picker; .iso .rvz .wbfs .ciso .gcz), a quick check that the file
  really is that game (its header, through the same disc reader as the Disc page; a wrong game says which game it is
  and which one is needed), the path remembered in settings.ini as `system.extra_disc.pbr` (hidden from the Settings
  page), and **Make models**.
- **Gen 4 pack in the same Make** (2026-11-12): the source row has a second output (`ExtraSource::secondFolder`, `{out2}` in the
  arguments, `extra_assets\pbr_gen4`), so Make runs `pbr_models ... --out <extra_assets\pbr> --gen4-pack <extra_assets\pbr_gen4>`: the
  388 models and the Gen 4 pack (docs/GEN4.md, docs/PBR_CONVERTER_CPP.md) with no Python. The progress bar fills twice (the models,
  then the 106 Gen 4 models; `progress` lines both times), then one `done` line. The page shows a second status line, "Gen 4 Pokemon:
  ready (107 species) / not made yet / out of date" (`ComputeSecondStatus`: `gen4.json` has the right id and the version the game
  wants, `secondVersion`; also "out of date" while the models are). Cancel / a failed run also remove `<out2>.tmp`. The game looks
  in `<data folder>\extra_assets\pbr_gen4` (games/xd/src/gen4_pack.cpp: no change needed there).
- **Make models** runs the converter program shipped next to the game, `<game folder>\pbr_models\pbr_models.exe`, on a
  thread (the window never freezes): `pbr_models.exe --pbr-disc <that disc> --xd-disc <your XD disc> --out <data
  folder>\extra_assets\pbr` (`--out` is just a folder to make). It prints `progress <done> <total> <model name>` lines (the progress bar), then
  `done <converted> <kept_xd> <total_bytes>` (exit 0) or `error <message>` (exit 1; a wrong disc exits 2). The converter
  writes `<out>.tmp` and renames it at the end. **Cancel** ends the program and everything it started (a job object on
  Windows) and removes a leftover `<out>.tmp`: nothing half-made stays. Errors are shown in the converter's own words.
  The folder holds `files\`/`fsys\` in the layout the game loads, `conversion_log.txt` and `mod.json`, which is only the
  folder's description file (its version is what the status compares); it stays named `mod.json` because mods code
  only ever looks inside the mods folder, never in `extra_assets`.
- **Where the program is, per system** (always `<program folder>/pbr_models/pbr_models[.exe]`, `<program folder>` =
  the folder of the launcher's own file): Windows `game\pbr_models\pbr_models.exe` (tools/package_release.py); Linux
  `game/pbr_models/pbr_models` + `libnod.so` (tools/package_linux.py, the C++ program from the Linux build); Mac: the launcher's folder is `Pokemon XD.app/Contents/MacOS`, where
  `pbr_models` is a link to `Contents/Resources/pbr_models` (games/xd/mac/package_mac.sh; built by the Mac workflow;
  the Mac launcher is built and packaged by the workflow since 2026-11-12, docs/MAC.md "Launcher on the Mac"; none of it has run on a Mac). The Linux run of the real program on the real discs
  (docs/LINUX.md "pbr_models on Linux") also needs the POSIX half of `launcher_sys` for Cancel: the converter leads a
  process group of its own (`killTree`), so its worker processes end with it.
- **Status** on the page: "Not set up" / "Ready: N models" / "Out of date: make again" (the description file's version
  is older than `pbr_models.exe --version`, which prints e.g. `version 1.0.0`; unknown version: never out of date) /
  "Converter missing" (no pbr_models.exe next to the game; a folder that is already there still counts as Ready).
  It reads `extra_assets\pbr`.
- **Using the result**: the setting `video.battle_revolution_models` ("Battle Revolution models", Enhanced, off unless
  turned on; an improvement, so Original/Faithful holds it off). When it is on and the folder is there, the game puts
  the folder's files in the disc overlay as a built-in layer: **above the disc, below every real mod** (a mod that
  replaces the same file wins, quietly), through the same overlay code mods use (`engine::mods::LoadOptions::extraLayers`,
  set in `games/xd/src/mods_boot.cpp`). Off, or no folder: nothing. The start-up log says
  `[extra assets] Battle Revolution models: on, 388 files` (or `off`, or why not), and the same sentence is the
  `extra assets` line of recordings and F10's info.txt; the setting itself is also in their `settings` line like every
  other change from the GameCube game. The Extra assets page has the tick, the Settings page (Video) the row, and the
  game's own SETTINGS page shows the row when the folder is there. It is read when the game starts, so it acts from the
  next start (or soft reset); the row says so. It only changes how the Pokemon look, so it works for every save.
- **An old test build's mod folder**: `<data folder>\mods\battle-revolution-models` (made when this was a mod) is moved to
  `extra_assets\pbr` by the launcher when it starts, if `extra_assets\pbr` isn't there yet, and taken out of mods.ini;
  if both exist the old one is left alone (delete it).
- Testing: `XD_PBR_MODELS_EXE=<program>` names another converter (it must keep to the command line above);
  `pbr_models_standin.exe` (launcher/tests/pbr_models_standin.cpp; XD_STANDIN_SOURCE=<work folder with pairs.tsv and
  out\*.pkx>, XD_STANDIN_COUNT, XD_STANDIN_DELAY_MS, XD_STANDIN_VERSION, XD_STANDIN_FAIL) does. Script steps
  `page:extra`, `extradisc:pbr=<disc>`, `wait:extradisc`, `extramake`, `extracancel`, `wait:extra`. Unit tests:
  `launcher_extra_test.exe` (the converter's lines, status words, disc check, the stand-in run for real: done, wrong disc,
  error, Cancel, leftover .tmp), `xd_extra_sources_test.exe` (the table agrees with the settings list), `mods_test.exe`
  (the switch in the loader).

## The playthrough on the Save page

Under the save's facts and party, "Playthrough" shows the setup the playthrough was started with (docs/PLAY_SETUP.md
"Saves"): the file `<card root>\playthroughs\Card A\pt_*.json`, matched to the save by its trainer's name and ID
numbers (games/xd/src/xd_playthrough_files.cpp, the same file xd.exe uses; read in games/xd/launcher/xd_launcher.cpp
ReadSetup, drawn by App::DrawSetup):
- Game engine (Faithful / Enhanced), Mods (the ones that change the world; looks-and-sound ones on their own row),
  Randomizer (off, or its style Light / Classic / Chaos / Custom, read from the code) and the Randomizer code, Started.
- **Copy code** puts the code on the clipboard, to give to a friend: on the New Game setup screen they choose "Use a
  friend's code" (it reads the clipboard) and get the same changes.
- **Show spoilers...** (only when the spoiler log is there: `<card root>\playthroughs\randomizer\<code>\spoiler.txt`)
  first asks "Show spoilers?" (it tells everything the randomizer changed), then opens the file.
- No setup file: "Faithful, no mods (no setup file)" and why (started before the port kept setups, or copied in from
  Dolphin or a GameCube). A setup written quietly because no setup screen ran (Original preset, tests; the file says
  `"chosen_by": "run"`): a line says nobody chose it. "Carried on without its full setup" lines for each change.
  A playthrough whose engine was switched at Continue (the "Faithful or Enhanced?" question): "Game engine: Enhanced
  (started as Faithful)", a line per switch with its date, and that it is not Faithful from start to end.
Script steps (tests): `wait:save`, `copycode` (prints what the clipboard holds), `spoilers` / `spoilers:close` (the
question only; never opens the file). Note: `copycode` really sets the PC's clipboard.

## Several saves

The game itself knows one memory card with one save. The launcher lets a player keep several saves side by side
and choose which one the game loads; the game is not changed.

- **For the player** (Save page, "Saves"): a list with one row per save: its name, the trainer, the play time and
  the playthrough (Faithful / Enhanced and "was ..." when it was switched, randomizer style and code, challenge
  rules, world mods; "no setup file" for a save from Dolphin or from before setups).
  - **The circle at the left of a row = the save the game loads** (CONTINUE, or New Game when it is empty), also
    when the game is started without the launcher. Clicking another row's circle ticks it and unticks the other;
    exactly one is always ticked. Only the circle changes which save loads. The bottom bar shows that save's name
    next to disc, preset and mods.
  - **A click anywhere else on a row opens that save in place**: a box right under the row (the small arrow points
    down). A second click closes it; opening another save closes the first. Opening a save never changes which
    one the game loads, so a save can be looked at without choosing it. When the launcher starts, the save the
    game loads is the open one.
  - **The box** holds everything about that one save: its name, whether the game loads it, trainer, play time,
    money, the party, the Playthrough block (engine and its history, randomizer style and code with Copy code /
    Show spoilers, challenge rules, mods), where its memory card file is, and its backups: one line ("4 kept,
    newest <when>") with **Show backups**, which shows the list with Restore... and Open folder (README section
    "Save backups"). An empty save's box says "No save yet: the game offers New Game" and its folder.
    Not shown: the place in the game where the save is (the save reader only gives the map's number, not its
    name).
  - **In the game** (0.5.0): with two or more saves that hold a game, CONTINUE on the title menu shows the saves to
    choose from (a picture of the screen at the last save, trainer, play time, and the save's rules under the list);
    choosing another one than the circle's makes it the save the game loads and starts the game again straight into it.
    The pictures are made on this PC each time the game saves (`playthroughs\Card A\<key>.png` in the save's folder);
    docs/PLAY_SETUP.md "Choosing a save at CONTINUE". The launcher shows them too (0.7.2): a small picture in each save's row
    (column "Picture"), a larger one at the top of the open save's box, and a plain "no picture yet" frame until the game has
    saved once (`GameInfo::SaveRow::thumbnail`, `SaveSummary::thumbnail`; the file is looked at again every 1.5 s, so a save the
    game makes meanwhile shows up). Same on Windows, Linux and Mac.
  - **Above the list**: **New...**: a new, empty save (asks for a name; "Save 2" is offered). It is chosen and
    opened, and the game offers New Game. **Import from Dolphin / GameCube...** opens a panel (README section "Importing a
    save from Dolphin or a GameCube" below). Only a USA Pokemon XD save the game's own save reader accepts can come in.
  - **In the box** (they act on the open save, whether the game loads it or not):
    **Rename...**: another name. Only the name in the list changes.
    **Duplicate**: a copy called "<name> (copy)" (the save and its setup, not its backups). The copy is not chosen.
    **Export...**: a copy of the save's `.gci` file where the player says (Windows' Save window, Documents).
    **Delete...**: asks first, then moves the save's folder (save, setup, backups) to Windows' recycle bin, so it
    can be taken back out. The first save's place stays in the list, empty. Deleting the save the game loads
    makes the first save the one it loads; deleting another one changes nothing about that.
    An empty save's box has Rename... and Delete... only.
  - While this launcher runs the game, ticking another circle and every change are refused ("Close the game
    first: it has the memory card open"); opening saves and Export still work.
  - Script steps (tests; the list at the top of include/launcher.h): `slot:<n|name>` ticks a circle,
    `openslot:<n|name|none>` is the click on a row, `renameslot` / `dupslot` / `deleteslot` / `exportslot` act on
    the open save, `showbackups`, `backup:<n>` (the open save's list).
## Colosseum import (Save page)

An open save's box has **Colosseum import...** (docs/SAVE_TRANSFERS.md "5"): choose a Pokemon Colosseum (USA) save (`.gci` or a
memory card image), every Pokemon in it is listed with what it would lose on the way (Colosseum-only items, the place it was
met, a purified Pokemon's Shadow record) or why it stays behind (an unpurified Shadow Pokemon, an egg, anything the legality
check refuses); tick some and "Copy the ticked Pokemon into the PC boxes". One way: the Colosseum save is only read. A backup
of the XD save goes to `<card root>\save_backups\colosseum_import_<time>\`. Hooks `GameInfo::Saves::monsOpen / monsDo`; XD's
code `games/xd/launcher/xd_colosseum_page.cpp`. Script steps `monsfile:<file>`, `monspick:<n,n|all>`, `monsconfirm`.
Tests: `python tools/test_colosseum_import.py`. Never tried on a real Colosseum save.

## Edit save (Save page)

An open save's box has **Edit save...** when the game offers a save editor (`GameInfo::Saves::editOpen`; XD: docs/SAVE_EDITOR.md). It
replaces the Save page with a page of its own: the save's picture and trainer on top, a line about the changes waiting (and whether saving
marks the playthrough), tabs (XD: Pokemon / Trainer / Bag / Careful), and at the bottom **Back**, **Undo all changes** and **Save changes...**.

The launcher knows nothing of what a row means: the game describes TABS of SECTIONS of ROWS (`GameInfo::Saves::EditView`: info lines, numbers,
text, choices picked from a searchable list, tick boxes, buttons, selectable list entries) and takes every change back through `editSet(row id,
value)`, which answers "" or the plain reason it was refused; the view is made again after each call. Changed rows get an amber frame. Two
column tabs (`EditSection::column`) put a list on the left and the chosen entry's fields on the right.

**Save changes...** opens a window with every change (those that change the game in amber), the mark line, the hard-block problems in red,
the "good to know" lines, and, when the changes mark the playthrough, a tick box "I understand: mark this playthrough as cheats used" that
must be ticked before **Save changes** works. The game writes (backup first); the page then shows the new save. The page is greyed out while the
game runs ("Close the game first").

Controller: every list is a `NavFlattened` child, number / text fields are `pad::InputText`, numbers also have - / + buttons, and B (`BackPressed`)
closes the windows, then the page (a question first when changes are waiting).

Script steps: `editopen:<n|name>` (the save's row), `editset:<row id>=<value>`, `edittab:<n>`, `editsave` (the window), `editconfirm` (writes),
`editrevert`, `editclose`, `editdump:<file>` (every row of the view as text: tab, section, row id, label, value, choices). Test: `python tools/test_save_editor.py --build <bin>`.

## The pictures on the Save page

Each save's row has a small **Picture** (the screenshot the game keeps at every save, `playthroughs\Card A\<key>.png`, docs/PLAY_SETUP.md
"Thumbnails"), the open save's box and the Edit save page show it larger, and a plain "no picture yet" frame stands in until the game has saved
once (`GameInfo::SaveRow::thumbnail`, `SaveSummary::thumbnail`; the file is looked at again every 1.5 s).

## GBA trade (Save page)

An open save's box has **GBA trade...** (docs/SAVE_TRANSFERS.md "4"): choose a Game Boy Advance save (Ruby, Sapphire, Emerald,
FireRed, LeafGreen), both parties are listed with the reason for every Pokemon that can't go (the game's own link-trade rules,
Generation 4 Pokemon, and the legality check), pick one on each side, "Trade these two". Backups of both saves go to
`<card root>\save_backups\gba_trade_<time>\`; the GBA save is never changed (a new `<name>.traded.sav` is made next to it); the
XD side is written into that save. Hooks: `GameInfo::Saves::tradeOpen / tradeDo`; XD's code `games/xd/launcher/xd_gba_page.cpp`.
Script steps `tradefile:<file>`, `tradepick:<yours>,<theirs>`, `tradeconfirm`. Test: `python tools/test_gba_trade_page.py`.

## Importing a save from Dolphin or a GameCube

Save page > "Import from Dolphin / GameCube..." (docs/SAVE_TRANSFERS.md has the design). Same on Windows, Linux and Mac.
- The panel **looks by itself** in Dolphin's folders (USA, European and Japanese cards): Windows `%APPDATA%\Dolphin Emulator` and the older
  `Documents\Dolphin Emulator`, Linux `~/.local/share/dolphin-emu`, `~/.dolphin-emu` and the Flatpak's folder, Mac
  `~/Library/Application Support/Dolphin`; inside, the GCI folders (`GC/USA|EUR|JAP/Card A|B/*.gci`) and the memory card files
  (`GC/*.raw`), and the paths Dolphin.ini names (`MemcardAPath`, `GCIFolderAPath`...). Only files that hold a Pokemon XD
  save (USA, European or Japanese) are listed (other games' files and damaged ones are left out), newest first. Each row:
  trainer, play time, where it is. A click shows what is in it (trainer, ID, play time, money, party, with the disc's
  names) before anything is added.
- **Choose a file...** opens the system's file window for anything else: a `.gci`, a whole memory card image (`.raw`,
  `.gcp`, `.mcd`; the Pokemon XD file is taken out of it), or a cheat device's `.gcs` / `.sav` wrapper. A file that isn't
  one is refused in plain words (a Game Boy Advance save says so).
- **Import a Japanese save...** (next to the Dolphin button) opens the same panel and the file window at once. A Japanese
  save (`GXXJ`) is converted to the USA game's layout on the way in: trainer, party, PC boxes, bag, Pokedex, story flags
  and Shadow Pokemon list are kept, names stay in Japanese characters (they show as kana), and the game continues at
  the entrance of the map you saved in (the 'save anywhere' room state is dropped). A **European** save (`GXXP`) is
  added as it is (same layout); the preview says which language it was played in and whether the language pack
  (Extra assets page) has it: with the Language setting on that language the game reads as it was played, otherwise
  the game shows English text. Which layout a file has is decided from the save's own section table, not its name.
- **Add as a new save** makes a NEW save named after the trainer, chosen and opened. It never replaces a save; the file
  chosen is only copied (a save taken out of a card image is written as a `.gci`). The card always holds the GameCube
  byte order (the game's own view is made at the card, `GameViewOf`), so a GameCube / Dolphin save needs no conversion;
  a save found in the PC byte order is put into the GameCube one on the way in.
- Code: `engine/memcard/card_sources.cpp` (game-neutral: Dolphin's folders per system, the file kinds),
  `sl::ImportBytes` (save_slots.cpp), `GameInfo::Saves::findImportable` / `checkImport` (games/xd/launcher/xd_launcher.cpp:
  `CheckImport`, `FindImportable`, `SummaryOf` = the facts and party the Save page shows), `DrawImport` / `ImportPick` /
  `ImportConfirm` (launcher_app.cpp).
- Script steps: `importfind` (open the panel and look), `wait:import`, `importpick:<n|file>` (the n-th found save from 1,
  or a file as if chosen with Choose a file...), `importconfirm`, `importcancel`; `importslot:<file>` still adds a file at once.
  `XD_DOLPHIN_USER_DIR=<folder>[;<folder>]` names Dolphin folders outright (tests).
- Tests: `card_sources_test.exe` (Dolphin's folders on made-up Windows / Linux / Mac trees, file kinds);
  `python tools/test_save_import.py --build <bin>` (the scripted launcher on a made-up Dolphin folder: finds the saves,
  shows them, adds them, refuses a GBA file; Japanese and European saves: tools/test_save_import_regions.py; Save 1 and Dolphin's folder byte for byte unchanged).

- **The player's existing save is "Save 1" and nothing of it moves**: the first save's folder is the data folder
  itself, where the save has always been.
- **Where things are**:
  - `%APPDATA%\Pokemon XD\` = the first save ("main"): `USA\Card A\*.gci`, `playthroughs\`, `save_backups\`;
  - `%APPDATA%\Pokemon XD\saves\s2\`, `s3\`... = every other save, each with its own `USA\Card A`, `playthroughs\`
    and `save_backups\` (so each save has its own setup files and backups);
  - `%APPDATA%\Pokemon XD\saves\slots.json` = the list: `{"version": 1, "active": "s2", "slots": [{"id": "main",
    "name": "Save 1"}, {"id": "s2", "name": "Nuzlocke run"}]}`. Folder names are made by the program (`s2`,
    `s3`...), never from the name the player types. No file = only Save 1. A file that can't be read = Save 1 plus
    every `saves\s<number>` folder found ("Save 3 (found again)"), and the unreadable file is kept as
    `slots.json.damaged` when the list is next written.
- **The game program**: `xd::CardRoot()` (games/xd/src/xd_user_folder.h, xd_card_root.cpp) is `XD_CARD_DIR` when a
  test sets it (then there is no list at all, in the launcher too), else the chosen save's folder. xd.exe prints
  `[card] save: <name> (<folder>)` at start. For a save other than the first only the memory card goes to its
  folder (`PortCARD_SetRoot`, platform/sdk/card_root.cpp, Aurora's `CARDSetBasePath`): Aurora's own files
  (`input.json`: which controller is in which port; `imgui.ini`) stay in the data folder for all saves. After the
  card is opened the game checks it really is in that folder; if not it plays without a memory card rather than
  on another save's.
- **Code**: `engine/memcard/save_slots.cpp` (game-neutral: list, chosen one, create, rename, duplicate, delete with
  the caller's "bin", import/export of one `.gci`), `DrawSlots` (the list), `DrawSlotBox` (the open save's box) and
  the `...Slot` functions in launcher_app.cpp, `GameInfo::Saves` (XD's rows, import check, save file, and `read` /
  `cardFolder` for the box of a save that is not the chosen one: games/xd/launcher/xd_launcher.cpp; saves that are
  not the chosen one are read through `xd::CardRootScope`, the open one's contents on a thread of its own,
  `App::OpenSummary`).
- **Script steps** (tests): `slot:<n|name>`, `newslot:<name>`, `renameslot:<name>`, `dupslot`, `deleteslot`,
  `importslot:<file>`, `exportslot:<file.gci>` (+ the import panel's steps, next section). `XD_SAVE_BIN_DIR=<folder>`: deleted saves are moved there
  instead of into the recycle bin (tests). A scripted launcher without `XD_SETTINGS_DIR` (a test on the player's own
  files) refuses every change to the saves.
- **Tests**: `save_slots_test.exe` (the engine part: 72 checks, also damaged lists and names that aren't ASCII);
  `python tools/test_save_slots.py --build <bin>` (a scratch data folder: new / import / rename / duplicate /
  export / delete in the scripted launcher, xd.exe loads the chosen save, changes refused while the game runs, and
  Save 1's files byte for byte unchanged at the end; about 2 minutes).
- **Not built**: choosing between saves inside the game (a far-future idea); the map a save is on in its row.

## Save backups

- **Made by the game program**, not the launcher: just before the game writes to a memory-card file,
  `platform/sdk/card_backup.cpp` (called by `PortCARD_WriteAsync`) copies the file as it is on disk to
  `<card root>\save_backups\<card>\<date>_<time>\<file>.gci` (card root = the data folder, or `XD_CARD_DIR` in
  tests, so a test card keeps its own). Only when it differs from the newest backup of that file; the newest 10
  per card are kept (`engine::memcard::backups::kKeep`, a constant). One save can be several writes (a new file,
  XD's GBA part): only the first write of a burst counts (writes of one file less than 600 video fields apart),
  and a file still all zeros (just created) isn't kept. The copies are real `.gci` files (GameCube format, as the
  card holds them), so they also work in Dolphin.
- **Never changes the game**: the card operation's result and the frame it completes on (`system.card_timing`) are
  decided as before; on the game's thread only the file is read into memory (well under a millisecond), the
  comparing, writing and deleting happen on a worker thread (finished at exit). `XD_SAVE_BACKUPS=0` turns it off.
- **Restore** (`engine::memcard::backups::Restore`): reads the backup, backs up the current file (the same rule, so
  nothing is lost), writes the backup next to the card file and renames it over it. The launcher refuses while it
  runs the game (the game has the card open); then reads the save again for the page.
- xd_save_convert `--install`'s copies (`save_backups\<name>.<stamp>.gci`, loose files at the top) are left alone.
- **A mod's own mode: "Start a new save"** (0.9.13; the Save page's card "Saves of mods' own modes", `DrawModeSaves`; `GameInfo::Saves::modeSaves`
  = XD's `ModeSavesOf` in games/xd/launcher): a mod with `modes` keeps ONE save in `<data folder>\mod_modes\<mod>`. The card lists each such mod whose
  folder holds something, with **Start a new save...**; a question follows (**Start a new save** / **Keep the old save**, B = keep), then the folder is
  MOVED (never deleted) to `<data folder>\save_backups\mode_saves\<mod>_<date>_<time>` (a name the backups list does not read as a backup) and the
  mode begins fresh the next time its row is chosen. It refuses while the game runs (`SlotsLocked`); a failed move says so and changes nothing.
  Controller: the button is an ordinary button on the Save page, the question is a modal (`BackPressed()` = keep). Script: `modesave:ask:<mod id>` (opens the question), `modesave:new:<mod id>` (answers it). Test:
  `python tools/test_launcher_polish0913.py --build <bin>` (scenarios laterows, modesave, modesave_pad, storylabel; the pad one walks the page with controller buttons only).
  The recorder's card copies and the launcher's card search skip the `save_backups` folder.
- Code: `engine/memcard/save_backups.cpp` (game-neutral: list, add, prune, restore), `DrawBackups` in launcher_app.cpp,
  the folder from `GameInfo::saveBackupsFolder` / `cardFolder` (XD: `xd::CardRoot()\save_backups`). Script steps
  `backup:<n>` (1 = newest), `restorebackup`. Tests: `save_backups_test.exe` (rotation, only-when-changed, restore),
  `python tools/test_save_backups.py --build <bin>` (two saves in the game, restore in the launcher, CONTINUE loads it).

## Icon and shortcuts

- **The program icon** (`games/xd/resources/xd_icon.ico`, `.png`): original art, a violet "XD" monogram, drawn by
  `python tools/make_icon.py` (Pillow; `--preview sheet.png` shows every size). Each size is drawn on its own, so
  16x16 still reads. It is built into every XD program (`resources/xd.rc`), so Explorer, the taskbar and the
  windows show it. No game art in it. Four other styles of it (`--style shadow|minimal|swirl|light`,
  `xd_icon_<style>.ico`; `--gallery sheet.png` shows all) are built into the launcher only (`resources/xd_launcher.rc`)
  as icon choices.
- **Icons from the player's disc, and the choice.** After a disc passes the check, the launcher makes a set of
  icons from the disc's own pictures, once per game ID, into the user folder (`%APPDATA%\Pokemon XD\icons\`, or
  the portable folder): `GXXE01_<choice>.ico/.png` for each, `GXXE01_icons_v2.txt` listing them,
  `GXXE01_disc_banner.png`. XD offers (games/xd/launcher/xd_launcher.cpp, `ReadDiscPictures`): the game's logo
  from the end credits (staffroll.fsys, 640x480, sharp): "Full logo" (the default; its "XD" letters for the 32/24/16 sizes) and "XD logo" (its XD on black);
  the disc banner (opening.bnr; its "XD" letters alone for the 32/24/16 sizes, as the full logo); the icon the game
  puts on the memory card with its save (main.dol, 32x32, an animated Eevee; frame 1), Shadow Lugia's face and
  party icon, Lugia, Eevee's face and party icon, Espeon, Umbreon, the hero's face (poke_face / poke_dance /
  poke_body / chara_small.fsys, by entry name). Each is enlarged with an edge-aware Scale3x/Scale2x (own code
  after the published rules; colours compared with a tolerance) and then shrunk a little to fit, inside a dark
  violet rounded tile like the program icon's, so it reads as an app icon. Any PNG in `icons\rendered\` (e.g.
  pictures the game renders from its own models later) is offered too, as `rendered_<name>`. The Disc page shows
  them all as tiles, the program's own styles first; the choice is the setting `system.app_icon` (an id, or
  empty = the disc's first, before a disc the program's own). Styles other than the program's own are written
  out of the launcher to `icons\<style>.ico` when chosen. The chosen one is copied to
  `GXXE01.ico` (removed for "original"): the launcher's window, xd.exe's window (read at start; `[window] icon:`
  in its log) and the shortcuts use that file, else the program icon. Nothing from the disc is ever in the
  repository, the build or the player's folder: it is made on the player's PC. Delete the `icons` folder to make
  them again.
- **The taskbar button** follows the chosen icon too, also when the launcher or the game was started from a
  shortcut (that would otherwise show the shortcut's icon): both give their window the app id `PokemonXD.PCPort`
  (`PortWindowIcon_SetAppId`), and the launcher sets the icon chosen last time before its window is shown.
- **Launcher background** (setting `system.launcher_background`: "none", an id, or empty = the first): pictures
  behind the pages, scaled to cover the window, darkened by 40%; the panels are 76% opaque and the margins wider,
  so the picture shows around and through them. Any PNG in `%APPDATA%\Pokemon XD\backgrounds\rendered\` (e.g. the
  scenes rendered from the game's models) comes first, so a render is the default when there is one. From the disc
  XD offers the map of Orre (world_map.fsys menu_039; the default without a render), the menus' Poke Ball pattern
  (title.fsys menu_042), kept as PNGs in `backgrounds\`
  (`GXXE01_backgrounds.txt` lists them). Chosen on the Disc page.
- **Icons and backgrounds drawn by the game itself (3D renders).** After the disc's icons, the launcher has the
  game draw sharper ones from its own 3D models: it starts `xd.exe` hidden with `XD_RENDER_ICON=all` (no window,
  no sound, about a minute, below-normal priority; the Disc page says so meanwhile and stays usable). xd.exe boots
  to the title screen and writes, from the player's disc:
  `icons\rendered\shadow_lugia.png`, `eevee.png`, `michael.png` (1024x1024, transparent, 3/4 view, drawn at
  2048x2048 and shrunk: smooth edges), `logo.png` (the title screen's logo taken from the game's own picture at
  2560 pixels wide) and `backgrounds\rendered\title_scene.png` (the title's sky without logo and menu, 2560x1440),
  `lugia_sky.png` (Shadow Lugia in that sky), `duel_sky.png` (Shadow Lugia and Eevee facing each other). The icon
  choices offer them as "... (3D render)"; their 32/24/16 sizes show the top of the figure closer
  (`icon::FocusTop`: a head and shoulders), so they still read. Once per game ID: `icons\rendered\render_GXXE01.done`
  (with xd.exe's exit code; `render_icon.txt` lists what was made); delete it to draw them again. Testing:
  `XD_LAUNCHER_RENDER=0` leaves this out; script step `wait:pictures`.
  How xd.exe draws them (games/xd/src/render_icon.cpp): a `GSeffect` of the game's graphics engine (its render
  module slots are all taken) records, inside the title screen's 3D layer, an offscreen pass (Aurora's
  `GXCreateFrameBuffer`) with the model drawn by the game's own `GSmodelDrawModel` through a camera and lights of
  ours, then a colour capture at that point of the command stream (Aurora patch 0019); once over black and once
  over white, which gives the transparency. Models are loaded the way the summary screen does
  (`Sequence_LoadPokemon` 417 = XD001, 133; `Sequence_LoadTrainer` 1) and posed by their sequence's idle
  animation. A first picture finds the model, a second is framed tightly. Normal play never runs any of it.
  Michael uses his model's animation 2 (battle stance; the sequence's idle is a bare T pose). Limits: no Shadow aura
  (particles aren't drawn); models are drawn early on the title screen (later the title turns them grey: not
  understood yet); the logo is the title's 2D texture art, so it is only as sharp as that texture.
- **Shaders prepared for this PC** (`GameInfo::prepareShaders`, since 0.2.2). Every draw needs a compiled shader
  (pipeline); compiling one the first time takes a moment. The game waits for it (never draws a place with a piece
  missing, as 0.2.1 did), so the launcher compiles all the game's shaders beforehand: after the disc check and the
  icons, the Disc page shows "Preparing the game's shaders for this PC..." with a progress bar; the page stays usable,
  and Play pressed meanwhile starts the game as soon as it is done ("Starting..."). Once per PC: the fingerprint
  (version, the shipped list's hash, every graphics adapter with its driver version) is kept in
  `<shader cache>\shaders_prepared.txt`; a driver or game update or a new list prepares again (quick when most are
  still in the cache). The shader cache folder is Aurora's: `XD_CACHE_DIR`, else `%APPDATA%\Pokemon XD`.
  How: xd.exe with `XD_PREPARE_SHADERS=<stamp file>` (games/xd/src/shader_prep.cpp) starts hidden, lets Aurora
  compile every pipeline it knows (the shipped list `initial_pipeline_cache.db` next to xd.exe + what this PC met
  before), writes `<built> <total>` to `<stamp>.progress` and exits; no game code runs. The list is made from test
  runs with `tools/pipeline_list.py` (games/xd/shaders/pipelines.txt: drawing settings only, no game data).
  Testing: `XD_LAUNCHER_SHADERS=0` leaves it out (so does `XD_LAUNCHER_RENDER=0`, unless `XD_LAUNCHER_SHADERS=1`);
  script step `wait:shaders`; `python tools/test_shader_prep.py --build <bin>` (below).
- **Shortcuts**: the Disc page's "Create Start menu shortcut" / "Create desktop shortcut" make a `Pokemon XD.lnk`
  to `Pokemon XD Launcher.exe` (the top of the player's folder) with the disc's icon. If Windows refuses (a desktop kept
  in OneDrive, folder protection), the page says so and how to make one by hand.
- Shared code: `launcher/launcher_icon.cpp` (GameCube picture formats, Scale2x, .ico writing),
  `platform/os/window_icon.cpp` (a window's icon from a file or the program's own). XD's part: which pictures
  (`ReadDiscPictures` in games/xd/launcher/xd_launcher.cpp).

## The player's folder

`python tools/package_release.py` (after `build.bat release`) makes `dist\Pokemon XD PC\`:

    Pokemon XD PC\
      Pokemon XD Launcher.exe   the only program on top: starts game\xd_launcher.exe (games/xd/launcher/starter.cpp;
                       C library built in, needs no DLL next to it), or the folder game_folder.txt names
      Read me.txt      for players
      game\            xd_launcher.exe, xd.exe, SDL3, Dawn, nod, DXC, zlib, libpng, the Microsoft C++
                       runtime DLLs, fonts\ (Inter + licence), licenses\, version.txt (--version; default the
                       top CMakeLists.txt's project() VERSION)
      game-<version>\  later, an update installed by the launcher (with game_folder.txt; docs/UPDATER.md)

No test tools, no .pdb/.ilk, nothing from the user folder or a disc (the script stops if anything else is in it).
`--build <bin folder>` / `--out <folder>` for other builds. It doesn't make shortcuts.

Why a small starter instead of the launcher itself on top: the launcher needs SDL3.dll, webgpu_dawn.dll, nod.dll,
libpng and the C++ runtime next to it, which would put a dozen files beside it. The starter needs nothing.

The launcher finds the game next to itself (`xd.exe`), else in `game\` (a launcher copied to the top). The data
folder is unchanged: `%APPDATA%\Pokemon XD`, or portable mode with Borealis's `data_location.json`
(`{"version": 1, "mode": "portable"}`). That file works in either place: next to `Pokemon XD Launcher.exe` (data in
`Pokemon XD PC\portable`) or in `game\` next to the programs (data in `game\portable`); the one in `game\` wins
when both exist (platform/os/user_folder.cpp). Read me.txt tells players the first.

## Where your data is kept, and the command-line options

Player guide: `docs/COMMAND_LINE.md`. The launcher takes the same options as `xd.exe` (`--disc`, `--fullscreen`, `--windowed`,
`--data-folder`, `--preset`, `--save`, `--no-launcher`, `--help`, `--version`; parsed by `games/xd/src/cli_options.h`, which has no
dependencies and is tested by `xd_cli_options_test.exe`). `main` in `games/xd/launcher/xd_launcher.cpp` applies them before
anything looks for the data folder: they become the run-only environment switches the programs already read (`XD_PRESET`,
`XD_SETTINGS=video.fullscreen=...`, `XD_DATA_FOLDER`, `XD_SAVE_NAME`), so the game the launcher starts inherits them. `--disc` is
`GameInfo::discOverride` (the disc setting at start; remembered like a chosen disc). `--no-launcher` starts `xd` with the same
command line and waits for it (`RunGameNow`; on a Mac the old `XD_NO_LAUNCHER=1` exec path is the same thing); the Windows
starter (`starter.cpp`) waits too for `--no-launcher`, `--help` and `--version`, the Linux start script `exec`s the game.

**The Save page's card "Where your data is kept"** (`DrawDataCard`, windows in `DrawDataWindows`; the careful work is in
`launcher_data.cpp`, tested by `launcher_data_test.exe`):

- *Open data folder*.
- *Move my data next to the game... / to my user folder...*: the question (from, to, size), then on a thread of its own: copy
  (`datafolder::Copy`: the target must be empty or missing, never mixes), check (`Verify`: every file, same size; `.gci`,
  `.ini`, `.json` byte for byte), switch (`PortUser_SwitchLocation` writes or removes `data_location.json`), and on the main thread
  the old folder goes to the recycle bin (`BinFolder`: `XD_SAVE_BIN_DIR` in tests). A failure before the switch removes the copy
  and changes nothing else. The launcher then starts again (`RestartLauncher`; a scripted launcher only ends).
- *Remove all game data...*: names the folder and the number of saves, *Export my saves first...* (every save as `<name>.gci` in a
  folder; XG's too, prefixed `XG - `), *Delete everything* (contents only; the launcher then closes). Safe button focused
  (`SetItemDefaultFocus`), B = keep. Not offered for `--data-folder` or a hand-written custom path.
- Disabled with the reason while the game runs, for `--data-folder` runs, and when portable is impossible (a folder that can't be
  written; a Mac app still in its read-only "translocated" copy).

**The first-start question** ("Where should your data be kept?", `MaybeAskDataFolder`): only a player with a new, empty data folder
and only where the choice is possible; it comes before the preset question; the answer is remembered in `launcher.ini`
(`data_asked=yes`, also written into the new portable folder). Scripted runs only with `XD_LAUNCHER_ASK_DATA=1`.

Script steps (`launcher.h`): `data:first[=user|portable]`, `data:move[=yes]`, `data:remove[=yes]`, `data:export=<folder>`,
`data:open`, `data:restart`, `data:close`, `wait:data`. Tests: `python tools/test_data_folder.py --build <bin>` (scratch APPDATA with
`XD_LOCATION_FILE=1` so the location file counts there; a copy of the programs laid out like the player's folder), and the pad test
scenario `datafolder` in `tools/test_launcher_pad.py`.

How the folder is found (`platform/os/user_folder.cpp`): `--data-folder` (`XD_DATA_FOLDER`), else (a test) the APPDATA of its
own, else a `data_location.json` next to the program, in the folder above it (Windows, Linux) or next to the Mac app, else the
system's per-user folder. A run whose data is not in the per-user folder also keeps the shader cache in `<data>\cache`
(`XD_CACHE_DIR`, set there unless already set).

## Places on the Mods page (2026-12-04)

Each mod row says "Applies: ..." (Any time / On restart / New playthrough only / Add a place any time; the game's checks decide, with the reason
when a mod says more than it is). A mod of kind **place** (Safari Zone, Battle Tower) can be ticked on for a game that is already going. Un-ticking
a place the active save was played with opens a box, "Take this place out of your game?": it says plainly that this can break the save and that
a copy of the save is made first (**Keep the place** / **Take it out**). `Game::placesInSave` and `Game::takePlacesOut` (launcher.h) carry it;
XD's are in games/xd/launcher/xd_launcher.cpp (xd_playthrough_files.cpp `PlacesInActiveSave`, `TakePlacesOut`). docs/PLAY_SETUP.md "Places".

## Browse mods (Mods page, 0.9.0)

**Installing a mod that has to make its pieces (2026-12-02, maintainer).** "Add a mod (.zip)..." (or a .zip dropped on the window) takes a mod's
DOWNLOAD as well as a plain mod zip: a download holds `Mods/<id>/` (the mod, through the usual checks), `game/` (its maker program, of which only
the one the mod's make step names is copied, next to the game, and only after the mod passed) and a Read me. A mod with a make step is then made
AS PART OF THE INSTALL: the Mods page shows an "Installing <mod>" card (the make step's row: progress bar; if the step reads another disc and none
is set up, the card asks for it there with Choose disc; a disc already set up on the Extra assets page is used), and ends with "Installed <mod>.
Tick it in the list to use it." (the mod is made while still switched off). The same on a mod update (the new folder has no made/ yet). A launcher
script: `modzip:<file>` then `wait:install` (`wait:extra` for a mod waiting for a disc). Test run (scratch APPDATA): buildgent_integ090e\inst.ps1.
The game also makes a switched-on mod by itself at start when its pieces are missing or were made by an older maker (`LoadOptions::makeStale`).

The Mods page has two tabs: **Installed** (the list above, plus "Add a mod (.zip)..." on every system now, not only on a phone) and
**Browse**: the mods of the port's own section on GameBanana (gamebanana.com), a site the port's makers don't run. Decided by the maintainer
(2026-11-30): GameBanana first, ONLY the "Pokemon XD PC Port" section, mods with content ratings shown after a warning, a safety-only
block list in the signed update file, Discord links to GameBanana only.

- **Nothing online before the yes**: the tab first shows what it reads (the section's list, pictures, the files the player installs;
  the port's own update information for the block list) and what the sites see (the PC's internet address, the launcher asking; no
  account, name, mod list or saves). "Show the mods" (this time) / "Show them, and don't ask again" (`<data folder>\mod_browser\browse.ini`).
  Never online from the Installed tab or at start.
- **Which section**: `games/xd/launcher/xd_launcher.cpp` `kModBrowserSection` (0 until the section exists on the site) or, without a new
  launcher, the signed update file: `"mod_browser": {"gamebanana_game": N}` (`tools/publish/sign_update.py pack ... --mod-browser
  <json>`). None: the tab says the section isn't open yet and asks the site nothing.
- **What is offered** (`engine/modbrowse`, `Judge`): per file, from GameBanana's own list of the names inside the archive (read before any
  download, `File/<id>/RawFileList`): a **port mod** (a mod.json at the top or one folder down; kinds from its folders: data/, scripts/,
  rooms/ = maps, models / pkx_ / glTF, textures/) or a **texture pack** (Dolphin-named `tex1_` pictures, no mod.json). Left out: memory
  card saves, disc images and programs, patch files, Riivolution patches, cheat lists, emulator-style replaced disc files, archives
  inside archives, anything with a program; files GameBanana's virus scan or file analysis didn't pass ("contains_exe" too); files
  uploaded before the port was public (2026-11-11); .7z / .rar (the details say "get it from its page"); withheld, private, trashed or
  obsolete mods; anything on the block list. A mod is listed when one of its files is offered.
- **List**: picture, name, author, version, updated, one-line text, kinds, downloads, likes, "Installed" / "Update available". Search
  (all words, name / author / text / kinds), kind (texture packs, data mods, script mods, models, maps), order (newest, recently updated,
  most downloaded, most liked, name), "Look again", "Open GameBanana".
- **Content ratings**: such a mod's row says so in place of its text and its picture box says "Rated"; choosing it opens a warning
  ("Show it" / "Go back"); its pictures are not fetched before "Show it" (remembered for this launcher session only).
- **Details**: pictures (arrows), facts, the files (each with what it is, or why it isn't offered) with **Install** / **Update**, the
  description as plain text (no web page inside the launcher), credits, the author's licence checklist, "Open on GameBanana".
- **Install** (downloads only when pressed): GameBanana's address only (https; redirects only to https), at most 512 MB for a mod /
  6 GB for a pack, free space checked, size and GameBanana's MD5 compared, the system's virus scanner (Windows, as mod updates), then a
  mod: the full safety scan and checker (`CheckAndExtractArchive`, as "Add a mod (.zip)"), a signing key kept for that mod must match,
  installed through `engine/modupdate Install` (the version it replaces kept for "Roll back"), added **off**; a texture pack: the pack
  installer (`engine/hdtex/pack_install.h`: pictures only), added **on**. An update that changes what saves depend on asks first ("Install
  it anyway" / "Keep the version I have"). Where each came from: `<data folder>\mod_browser\installed.json`.
- **Installed tab notes** (never online: the last list seen, from the cache): "From GameBanana (file, date)", "Newer on GameBanana: ...",
  "No longer on GameBanana", and in red "On the port's safety block list: <reason>. Switch it off and remove it." Nothing is deleted
  by itself.
- **Polite to the site**: lists at most two requests a second, pictures four, a list kept 15 minutes, a mod's details 6 hours, file
  lists for good (they never change), pictures in `<data folder>\mod_browser\cache\pic` (the newest 400), a User-Agent
  `PokemonXDPC/<version> (launcher mod browser)`. Without internet: the cached list, greyed line, installing needs the internet.
- **Pictures**: JPEG (what GameBanana serves) and PNG through SDL's own decoders, the same on every system (`DecodePicture`); WebP is not
  decoded (the box stays plain).
- **Controller**: LT / RT switch the two tabs, rows are buttons (D-pad, A opens), B goes back from the details, the search field takes
  the on-screen keyboard, the windows' B is their safe answer.
- **Block list** (maintainer: safety only, never taste): `"mod_browser": {"blocked": [{"file": N, "reason": "..."}, {"mod": N, "reason": "..."}]}`
  in the signed update.json, read with the same signature check as updates; the last genuine copy is kept
  (`mod_browser\update_info.json`) and checked again when read.
- Testing: `XD_MODBROWSE_API=http://127.0.0.1:<port>/apiv11` (a site on this PC only), `XD_MODBROWSE_SECTION=<n>`, `XD_MODBROWSE_ANY_DATE=1` (files from before the port listed too: a look at an older section, e.g. 8519); script steps
  `browse:open|yes|always|refresh|search=<w>|kind=<k>|sort=<s>|mod=<n>|back|show|hide|install=<file>|cancel|replace|keep|done|picture=<n>`,
  `modstab:installed|browse`, `installedupdate:<mod id>` (0.9.5: the Update button under a mod's "Update on ..." note on the Installed tab;
  `wait:browse` waits for the press, then the install), `modzip:<file>`, `drop:<file>` (a real SDL drop event, the player's drop path), `wait:browse`.
- Code: `launcher/launcher_browse.cpp` (+ `include/launcher_browse.h`), `engine/modbrowse` (GameBanana's answers, the rules, block list,
  where installed mods came from, MD5). Tests: `modbrowse_test.exe`, `launcher_browse_test.exe` (pictures), `python tools/test_mod_browser.py
  --build <bin>` (a fake GameBanana on 127.0.0.1: consent, filter, rated, install, update, blocked, offline, nosection, pad, addzip).
  Not built yet: GameBanana's 1-Click button (needs GameBanana's staff), reading a mod's mod.json before download.

### Thunderstore source (0.9.0, thunder090; maintainer: Thunderstore first, GameBanana later / maybe)

The same tab, a second source (`engine/modbrowse` `thunderstore::`, `launcher_browse.cpp` `thunderstore_`). Everything above holds (nothing online
before the yes, rated mods after a warning, the signed block list, install through `CheckAndExtractArchive`, added off, Installed-tab notes).

- **Which community**: `kModBrowserThunderstoreCommunity` in `games/xd/launcher/xd_launcher.cpp` (`pokemon-xd-gale-of-darkness-pc-port`, live since
  2026-12-08; empty = "not open yet") or, without a new
  launcher, the signed update.json: `"mod_browser": {"thunderstore_community": "<slug>"}` (the slug in `thunderstore.io/c/<slug>/`; `sign_update.py
  pack --mod-browser <json>` checks it). The signed one wins. Neither named: "The PC port's community isn't open on Thunderstore yet", nothing asked
  of the site. Which source shows first: Thunderstore, unless only GameBanana is named; when BOTH are named a "Source" choice shows above the search.
- **What is read** (Thunderstore's public community interface, no account): `GET https://thunderstore.io/c/<slug>/api/v1/package/` = ONE JSON
  array (no pages) of packages: owner, name, full_name, package_url, date_created / date_updated, rating_score (shown as likes),
  is_deprecated (left out), has_nsfw_content (shown after the warning, like GameBanana's ratings), categories, versions[] newest first
  (version_number, full_name, description, icon, download_url, downloads, date_created, file_size, is_active). The newest version is the
  file offered (Install / Update); older ones are "archived" (an installed older one gets "Update available"). Downloads go to
  `https://thunderstore.io/package/download/<owner>/<name>/<version>/` (a redirect to its CDN; the launcher may follow it, only https). Only
  thunderstore.io and its subdomains (icons: gcdn.thunderstore.io) are ever used for this source (`SiteUrlAllowed(url, local, Site::Thunderstore)`).
- **Differences from GameBanana**: Thunderstore gives no file list before a download and no checksum, so a package is offered as a port mod by
  being in the port's community and what is inside is judged AT INSTALL (a zip without mod.json, with a program, or of another size than listed is
  refused, nothing left behind). No date rule, no views, one "page". A package's numbers are made from its name (`StableId`); `installed.json` keeps
  `"source": "thunderstore"` and `"key": "Owner-Name"`. The block list may name `{"package": "Owner-Name"}` or `{"version": "Owner-Name-1.0.0"}`.
- **The zip** (tools/mods/make_store_files.py `--build-packages <xd_mod_pack> --team <name>`): manifest.json, icon.png (256), README.md, CHANGELOG.md
  at the root and the mod's own files beside them (mod.json at the root; the installer also takes it one folder down). The mod's own mod.json
  version is what the Mods page shows; the manifest's version_number is made equal to it (a difference is logged).
- Testing: `XD_MODBROWSE_THUNDERSTORE_API=http://127.0.0.1:<port>` (a site on this PC only), `XD_MODBROWSE_THUNDERSTORE_COMMUNITY=<slug>` (`-` = none: the "not open yet" page); script steps
  as above plus `browse:source=thunderstore|gamebanana`, `browse:mod=<Owner-Name>`, `browse:install=<Owner-Name-1.0.0>`. `python tools/test_thunderstore_browser.py
  --build <bin with xd_launcher + xd_mod_pack>` (a fake Thunderstore on 127.0.0.1 serving the five real mod zips: consent, filter, rated, install,
  update, blocked, offline, nosection, pad). Handoff: build\handoff	hunder090.md.

### Mods installed another way, and the check at start (0.9.3, modupdates)

Before 0.9.3 the browser only knew mods it installed itself (`installed.json`); a mod unzipped by hand, put there by a Thunderstore mod
manager or an older launcher showed as "not installed", with no update offer.

- **Recognised however it got there** (`engine/modbrowse` `MatchInstalled` / `Compare`, `launcher_browse.cpp` `StandingOf`): a listed mod is an
  installed port mod (not a texture pack) when (strong) Thunderstore's own `manifest.json` lies beside its mod.json and names the same package, or
  its folder is named `Owner-Name` (as mod managers name them); else (weak) its mod.json id or name, letters and digits only, any case, equals the
  package's name (GameBanana: the mod's name; at least 3 letters). A store mod whose categories name only the other game (`XG` / `XD`) is never the
  match of a mod made for one game only. A mod installed from the browser keeps its `installed.json` record as before (that record wins).
- **States** (list row, details, Installed tab note): `Installed (up to date)` / `Update available` (button "Update" on the newest file) /
  `Update needs port X.Y.Z` (the store's description starts "Needs Pokemon XD PC X.Y.Z", as make_store_files writes it from mod.json `needs_port`;
  no Update button; the checker would refuse it anyway) / `Installed (newer than the store)` / `Installed (not from the store)` (the store says no
  version). Versions compared with `engine::mods::CompareVersions` ("1.2" = "1.2.0").
- **Updating one** (`StartInstall` sets `expectId` / `expectKey` / `expectGames`): downloaded and checked exactly like every install; then the
  download must be that mod: **another mod id** = it is only name-alike: added beside it as a mod of its own (switched off), the player's mod
  untouched, said in the result; **same id, another author key** (when the installed one has one) or **made for the other game only** = refused,
  nothing changed. Otherwise `modupdate::Install` replaces it IN ITS OWN FOLDER (whatever its name), the old version goes to
  `<data>/mod_updates/previous/<id>` ("Roll back" on the Installed tab), and the old version's `made/` (what the player's PC made from their discs,
  also `made/choices/`) is COPIED into the new one when the new one brings none (`InstallResult::keptMade`; this also holds for the browser's own
  updates and the mod.json-link updater now). The launcher's automatic make step makes it again when it is out of date (a make script: made by an
  older mod version). Afterwards the mod has an `installed.json` record like any browser install.
- **The check at start** (the rule: nothing online before the player says yes; it always asks): the question "Check for mod updates when the
  launcher starts?" (Yes, check at start / Not now / Never) comes once some port mod is installed and the build has a store, after the launcher's
  other first questions (`Host::quietMoment`). Not now = asked again next start; the answer is `startcheck=yes|never` in
  `<data>/mod_browser/browse.ini`. With yes: one quiet look per start (`Browser::OnStart` -> `StartQuiet`): the signed update file (block list,
  community), then the store's list (a list younger than 15 minutes comes from the cache); no pictures, and on GameBanana only the installed mods'
  details. It never installs anything. The Installed tab then shows "N mod updates available on Thunderstore: <names>" with "See the updates"
  (to the Browse tab), the box "Look for updates on Thunderstore when the launcher starts" and "Look now" (the player's own press is the yes for
  that one look). The Browse tab itself still asks its own question before browsing (pictures, details). The quiet check uses the source shown
  first (Thunderstore). Test runs on the player's own files (`playerFilesReadOnly`) neither ask nor check; scripted runs are not asked unless
  `XD_LAUNCHER_ASK_MODUPDATES=1` (a saved yes still checks).
- Script steps: `browse:startyes|startnotnow|startnever` (the question), `browse:checknow`, `browse:status=<Owner-Name or number>` (what the
  browser says about it, in the log). Tests: `modbrowse_test.exe` (matching, states, needs port, XG), `modupdate_test.exe` (made/ kept, own
  folder), `python tools/test_thunderstore_browser.py --build <bin> --only handinstalled,startcheck`.

## Updates

Plain-language guide, signing and publishing: `docs/UPDATER.md`. In short: completely opt-in, and even when on it
always asks before downloading.

- **Inactive until published**: `games/xd/updates.txt` (the feed address and the public key, compiled into the
  launcher) is empty, so there is no updater at all: nothing shown, asked or sent.
- **With an address**: the first start asks once, "Check for updates when the launcher starts?" (no network before
  the answer; remembered in `<data folder>\updates\updater.ini`). Setting `system.update_check` (off in every preset,
  a preference). "Check now" on the Disc page works with it off.
- **A newer version**: a window with the version, date, notes and size: "Update now" / "Not now" / "Skip this
  version" (that version is never asked about again at start; "Check now" still shows it).
- **Update now**: downloaded into `<data folder>\updates`, size and SHA-256 checked against the Ed25519-signed
  manifest, unpacked into `game-<version>.partial` next to `game\`, renamed to `game-<version>` when complete, then
  `game_folder.txt` (next to "Pokemon XD Launcher.exe") says to start it. The starter opens it the next time ("Restart now").
  Any failure: nothing changes, a plain message. The data folder is never touched.
- **Go back**: switches `game_folder.txt` back to the previous folder (kept); the version left is then skipped.
- Only in the player's folder (a launcher in `game\` or `game-<version>\` under "Pokemon XD Launcher.exe"); a build folder
  can check but not install. Data kept inside the game folder (portable mode in `game\`) is refused with a message.
- Same on Linux and the Mac since 0.4.1 (docs/UPDATER.md "On each system"): Linux installs `game-<version>/` from a
  tar.gz exactly as Windows does (the start script reads `game_folder.txt`); the Mac unpacks the new `Pokemon XD.app`
  beside the old one and a small helper swaps it in when the launcher closes. One signed `update.json` lists all
  three systems' files and keeps the old top fields for 0.4.0.
- Code: `engine/update` (manifest, Monocypher Ed25519, WinHTTP or curl, SHA-256, zip via zlib, tar.gz, folders),
  `launcher_app.cpp` (`DrawUpdateCard`, `DrawUpdateWindows`), XD's names in `xd_launcher.cpp` (`SetUpUpdates`), the
  starter (`starter.cpp`). Tests: `update_test.exe`, `python tools/test_updater.py --build <bin>` (local feed).

## Controller (Steam Deck and every pad)

Every page, window and question can be used with only a gamepad. On a Steam Deck the built-in controls are a
gamepad to SDL, so this is the Deck's Game Mode way of using the launcher; it is the same code on Windows, Linux and
Mac (docs/ROADMAP.md "Planned: 0.5.0").

**Controller mode** turns on by itself: the first button press (or stick push) of any controller, a Steam Deck
start (`SteamDeck=1`, gamescope), or `XD_LAUNCHER_PAD=on`. It turns off when the mouse, a finger or a keyboard key is
used (`XD_LAUNCHER_PAD=off` / `on` fixes it). Only while the launcher is the window in front: a pad playing the game
(the launcher kept open) never moves the launcher's focus. In controller mode:

- everything is 20% bigger (fonts, buttons, rows: the Deck's 7-inch screen at 1280x800), the pages keep their layout;
- a bar at the bottom shows the buttons with the **device's own names and pictures** (A B X Y on an Xbox pad, the four
  symbols on a PlayStation pad, Switch letters, LB/RB, L1/R1, L/R, ZL/ZR: `engine/controls` names, the same ones the
  Controls page uses). The pad used last decides; a Switch pad's "A" is its right-hand button, the one labelled A;
- the file windows are the built-in browser (below), and text fields get the on-screen keyboard (below).

| Button | What it does |
|---|---|
| D-pad / left stick | move the focus (a violet outline; the page scrolls to follow it) |
| A (the button labelled A) | choose: press a button, tick a box, open a list, enter a slider / text field |
| B | back: closes a window or list; on a page, back to the list of pages. Windows with a "Cancel / No / Keep it" button treat B as that button |
| LB / RB | the previous / next page (the page list wraps) |
| LT / RT | the previous / next tab: the Settings page's categories, the Controls page's controller 1-4 |
| Start | the menu: Play, Quit the launcher (Play is also at the end of every page by D-pad). The page list also ends with "Quit..." |

Focus rules a page must follow: every `BeginChild` holding controls carries `ImGuiChildFlags_NavFlattened`, and every
`InvisibleButton` that should take the focus gets `ImGuiButtonFlags_EnableNav` (ImGui leaves it out otherwise). In controller
mode the launcher logs `pad: child window "..." ... not NavFlattened` once for a child it can't reach (the test checks that
no such line appears). While the focus is on the page, the page list is skipped by the D-pad (its entries would be
nearer than the page's own); B or LB / RB put the focus back on the open page's entry, Right or A on it goes in. Tooltips follow the focus too (`Hot()` instead of
`ImGui::IsItemHovered`); Play's "why not" is a line under the bar instead of a tooltip. Windows that start with the
destructive button first (Delete it, Restore it) put the focus on the safe one (`SetItemDefaultFocus`).

**Text** (`launcher_pad.h`, `Keyboard`): while a text field is being edited in controller mode, an on-screen keyboard
opens over the bottom of the window. It does not belong to a field: it types into the field that is being edited by
feeding Dear ImGui key and character events, so every `InputText`, now and later (a room code), works and keeps its own
rules (length, characters, Enter). A types the key, X Delete, Y Space, LB / RB cursor, LT Shift, RT 123 / abc, Start
Done (Enter), B Cancel (Esc: the field gives its old text back). A pad starts editing a field with A when the field is
made with `pad::InputText` (the launcher's own fields and the Text settings, `Options::textInput`); a plain
`ImGui::InputText` is not started by A (ImGui wants Enter or Y for that, which a pad doesn't send). The keyboard shows what is typed so far, since
the field may be behind it. The Deck's own keyboard: not used; SDL starts text input whenever a field is edited, so a
system that has a keyboard of its own for that may show it too (not seen on a Deck yet, see the questions).

**Files** (`launcher_pad.h`, `FileBrowser`): the system's file window is mouse-only on a Deck in Game Mode, so while
controller mode is on, `ShowOpenDialog` / `ShowSaveDialog` (the five places that called SDL's dialogs before) open the
browser instead. Mouse users keep the system's window. Left: recent folders (the last 8 used, kept in
`launcher_recent_folders.txt` in the launcher's data folder) and places (home, Desktop, Documents, Downloads, drives
on Windows, memory cards under `/run/media` and `/media` on Linux, `/Volumes` on the Mac). Right: the folder,
folders first, files of the chosen kind only (the SDL filters of the call; Y goes round them). A opens a folder /
picks a file, B goes up a folder (closes at the top), X cancels. Saving: a "File name" field (the keyboard) and "Save
here". It calls the same callback SDL's window would, so no page knows the difference. While the "Save a play session"
window is open the browser is drawn inside it (a window opened from outside would close it).

**Controls page**: "Change" waits for a controller button as before and gives up after 8 seconds in controller mode (a
pad has no Esc). Keyboard keys can't be set with a pad; that needs a keyboard.
While it waits, the controllers are the capture's only (0.9.6, a tester: Z being assigned also turned the page, the first press
zoomed into controller mode): `pad::Input::Mute()` (asked at the top of every pass while it waits) makes every controller count
for nothing - no press, no Activity (controller mode does not switch on), no page / tab / menu, no ImGui navigation - until a pass
where nothing at all is held, so the taken button does not act on the pass the wait ends either. A taken KEY is kept from Dear
ImGui until it is let go (`swallowKeys_`: its repeats are no Enter / Tab / Esc press after the wait ended).
Script steps for it: `change:[key:]<id>` (as "Change", only waiting), `padcap:<control>` (a press as a real controller's arrives:
"Change" gets it first, then the navigation sees it held; no controller mode forced), `keyevent:<scancode>:down|repeat|up` (a real
key event into the queue), `listening`, `mark:<text>`. Proof: `tools/test_launcher_pad.py --only padassign` (fails without the fix).

**Script steps** (launcher.h): `padmode:on|off`, `pad:<button>[+<button>][:<times>]`, `padtype:xbox|ps|switch`,
`type:<text>`, `padwhere`. A pad step also turns controller mode on, as a real press does. `tools/test_launcher_pad.py`
drives every page that way and writes 1280x800 screenshots.
A script's press is always ONE press (0.9.1): it is held for two passes, never repeats (launcher_pad.cpp), and Dear ImGui counts
those passes as short ones (io.DeltaTime capped), so a slow machine does not turn it into two (the 0.9.0 Mac run: "defaults" moved
two rows in the Looks list). `XD_LAUNCHER_SLOW_PASS=<ms>` (script runs only, also passed through by test_launcher_pad.py) makes every
pass that much longer: with 400 the old code failed defaults and preset on Windows too, the new one passes.

**State (2026-11-13).** Tested on Windows with `tools/test_launcher_pad.py` (scripted launcher, virtual button
presses, 1280x800 screenshots; scenarios tour, pages, preset, settings, controls, keyboard, modalb, browser, play, reach,
quit, names). NOT yet seen: a real controller (the SDL reading in `Input::Update` and the Switch / PlayStation button
swap run only on a real pad), a real Steam Deck in Game Mode (gamescope, the Deck's keyboard), Linux and Mac builds
(same code; Linux places in the browser untested), the updater question by pad (the same window kind as the others: the
test answers it with the D-pad each run), Reports / Extra assets pages beyond reaching them.

For developers: `launcher_pad.cpp` is game-neutral and knows no page. The only per-app pieces are in
`launcher_app.cpp`: the mode switch (`SetController`, `ApplyScale`: fonts and style are made again at 1.2x), the
loop's input step (`padIn_.Update`, `osk_.Update`, `padIn_.Feed` before `ImGui::NewFrame`), `PadShortcuts`,
`DrawPadUi`. Input goes to Dear ImGui's gamepad navigation (`NavEnableGamepad`, with its own button mapping instead of
the backend's, so that Confirm is the button labelled A and the shoulders stay free). A page added later needs nothing
if it uses ordinary widgets; check that its `BeginChild` calls are `NavFlattened`.

## Discord presence

While the launcher is open (and the Discord app runs on the same PC) it shows "In the launcher" in the Discord status,
with the elapsed time; when Play starts the game it goes quiet and the game shows its own line. Setting
`system.discord_presence` ("Discord presence", Settings > System; on by default, a preference that is not part of the
presets, so it is on in Original too). It talks only to the Discord app on this PC over its local pipe / socket; nothing
goes over the internet and no save or trainer name is sent. Never active in scripted (test) runs unless
`XD_DISCORD_TEST=<pipe / socket name>` points at a fake chat program. Details: docs/PRESENCE.md. The shared launcher knows
nothing of Discord's id or the pictures: the game's layer fills `GameInfo::presence`.

## Original means nothing extra

With the Original preset the game runs exactly as on the GameCube, and nothing extra appears in the game.
An in-game settings overlay is planned only for the other presets; it will use
the same settings code as the launcher (`engine/settings_ui`).

## On Linux

The launcher builds and runs on Linux since 2026-11-11 (`xd_launcher` next to `xd`; docs/LINUX.md "Ninth pass").
**It has only ever run inside WSL, driven by its test script, and been looked at in the screenshots it takes of
itself: never on a real Linux desktop, never with a mouse.** The Linux package's start script opens it
(tools/package_linux.py); with a disc image on the command line, or `XD_NO_LAUNCHER=1`, the game starts
without it as before.

What is the same as on Windows: the Disc page (file window through SDL: the desktop's file chooser service, else
zenity), Play (starts `xd` with the disc, waits for it, reads the save again afterwards), Preset, Settings,
Controls, Mods, Save (several saves, backups, import / export), Reports (list, Export, play sessions, Delete).

What is different, and what the player sees:

| Windows | Linux |
|---|---|
| Updates card: check, install, go back | as on Windows since 0.4.1 (download through the system's `curl`; tar.gz; `tools/test_updater_posix.py --system linux`) |
| Icon chooser (program's styles, pictures from the disc) | one line: choosing another icon "isn't there on this system yet"; window and shortcuts show `icon.png` next to the program (the program's own icon) |
| Backgrounds: from the disc's pictures + drawn by the game | from the disc's pictures only (the game has no hidden render mode on Linux) |
| Shaders prepared before the first Play | done as on Windows since 0.4.1 (WSL, software Vulkan: 5363 pipelines in 113 s; never on a real GPU); `XD_LAUNCHER_SHADERS=0` leaves it out |
| "Open folder" opens Explorer | `xdg-open`; a desktop without it gets a small window with the folder's path and "Copy the path" |
| Deleted saves go to the recycle bin | to the desktop's trash (freedesktop.org: `~/.local/share/Trash`, with its info file so the file manager can put it back); on another drive than the saves: refused with a message, never deleted |
| Start menu / desktop shortcut (.lnk) | "applications menu" (`~/.local/share/applications`) / desktop shortcut: a `.desktop` file starting `Pokemon XD Launcher.sh`; some desktops ask to "Allow launching" first |
| "Hide my Windows user name" in exports | "Hide my user name": `$USER` and `$HOME` are taken out the same way |
| Screenshots in exports as JPEG | kept as PNG (no JPEG writer on Linux yet) |

Scripted runs: `tools/linux/launcher_run.sh <run folder> <script file>` (own HOME, data folder, settings; the game
started by `play` is muted and off screen).

## On the Mac

Built (x86_64, Rosetta 2) and packaged as the main program of `Pokemon XD.app`, which starts the game
(`Contents/MacOS/xd`) when Play is pressed; never run on a Mac yet. Differences from Linux: `open` for folders, the
Finder (osascript, else `~/.Trash`) for deleted saves, Arial as the fall-back font, no shortcut buttons (the Icon
page says the app is its own shortcut). The updater is there since 0.4.1 (the app is swapped by a helper;
docs/UPDATER.md; never run on a real Mac). Since 0.4.1 the game on the Mac also writes F10 / F12 / crash
bundles (docs/PARITY.md).
`XD_NO_LAUNCHER=1` starts the game directly. docs/MAC.md "Launcher on the Mac": what the workflow checks, what is
untested.

## On Android (the phone launcher, 0.8.0; docs/ANDROID.md "The phone launcher")

The same launcher, drawn as the first screen of the app, before the game, in the game's own process (`XdAndroidLauncherMain` in
`games/xd/launcher/xd_launcher.cpp`, called by `games/xd/src/boot.c` at the start of the game's `main`; Play ends the launcher and the game
starts from the settings and mod list it wrote; there is no second program). Everything Android-only is under `__ANDROID__`: the other
systems' launcher programs are the ones they were (checked object by object, docs/ANDROID.md).
- **First start**, one question at a time: the disc (Android's own file window; the file stays where it is), its check (a minute the first
  time), how to play (the buttons, controllers, where saves live), then the usual "Original or Enhanced?".
- **Touch**: a finger drag scrolls (ImGui has none; `TouchDrag`), rows and buttons are bigger (`TouchStyle`), the Android back gesture closes the
  window on top (the Escape key), the system's file window is used for every file (a controller does not switch to the built-in browser).
- **Files**: Android's file window answers with `content://` addresses. A disc keeps its address (read in place, `platform/disc/disc_open.h`).
  Everything else (a save to import, a mod zip) is copied into the app's cache first; **Export** writes the file in the app's cache and hands it to
  the document the player chose when it is complete (`AndroidFlush`).
- **Mods**: "Add a mod (.zip)..." runs the downloaded-mod safety scan and the mod checker on the zip (`engine/modcheck`), then puts the mod's folder in
  the mods list, switched off. There is no "Open the mods folder".
- **Browse tab** (0.9.5; it was left out before: "a phone has no source"): the same tab as a PC's (Thunderstore first, GameBanana when named), the
  same question before anything goes online, the same checked install, "Look for updates on ... when the launcher starts", and the Installed tab's
  Update button. Every request (the signed update file, the list, the pictures, the zips) goes through `engine::update::FetchToString/FetchToFile`,
  which on Android is `HttpFetch.java` through JNI (the phone's own HTTPS client; plain http only to 127.0.0.1 for tests); since 0.9.5 every download
  has its own number, so Cancel on an install stops that download only (the list and pictures run on the browser's thread at the same time).
  Downloads go to `<data folder>/mod_browser/tmp` (the app's private storage), small reads through the app's cache. A mod with a make step installed
  from the tab is made right after the install (`Host::installedMakes` -> the same `installing_` row as "Add a mod (.zip)"; the game can't start the
  make program on a phone, so it must not wait for Play). A make script ends in well under a second: `Convert.java` (the converters'
  foreground service) used to be stopped before Android had called its `onStartCommand`, and Android then ended the app
  (`ForegroundServiceDidNotStartInTimeException`, seen on the emulator); since 0.9.5 `end()` stops only a service that is in the foreground,
  else the service stops itself right after `startForeground`. Upright: the list's pictures are smaller and a mod's picture sits above its facts
  (`Ui::narrow`); popups are never wider than the screen (`Ui::maxWidth`). Test: `python tools/android/browse_test.py` (the fake Thunderstore of
  `tools/test_thunderstore_browser.py` reached through `adb reverse`).
- **HD texture packs** (0.8.11): "Add a texture pack (.zip)..." (Extra assets HD card; on a phone also on the Mods page) unpacks a pack's zip into
  `textures/GXXE01/<name>`: the picked document is read where it is (`pickKeepUri_`, never copied), streamed file by file with a progress bar and
  Cancel, ZIP64 too, free space checked, pictures only; the pack is then ON in the list. Each pack row has "Remove this pack..." on a phone. The
  "Make HD textures" card is a plain "make it on a PC" card there (docs/HD_TEXTURES.md step 6). Script steps: `texpack:<zip>`, `wait:texpack`,
  `texpackcancel`, `packremove:<folder name>`.
- **Saves**: the Save page's list, Export... / Import..., backups and Restore work as on a PC; "Open folder" buttons, desktop shortcuts, window icons,
  "Where your data is kept" (user or portable), "Keep this window open", shader preparation and the picture-drawing run are left out.
- **Controls**: a "Touch buttons" card (layout, show, size, see-through, stick, fast-forward button); moving the buttons is in the game's pause menu.
- **Extra assets**: the converters are separate programs and a phone app cannot start those; the page says "make it on a PC and copy" and the packs are
  taken from a folder the same way as on a PC (not built yet: docs/ANDROID.md "What is left").
- **Updates**: the signed update.json's "android" entry (an APK), downloaded through the phone's own HTTPS client, checked (size, SHA-256) and handed to Android's installer, which asks the player (docs/UPDATER.md "0.8.0: Android").
- Tests: `XD_LAUNCHER_SCRIPT` runs the usual steps; `XD_LAUNCHER_WIZARD=1` asks the first-start questions in a scripted run;
  `XD_NO_LAUNCHER=1` skips the launcher (every test run does); `XD_ANDROID_INSTALL_TEST=<apk>` hands that file to Android's installer.

## How it is built (for developers)

- Everything the launcher asks of the system it runs on is behind `include/launcher_sys.h` (the program's folder,
  starting a program and waiting for it, opening a folder, Documents / desktop, the recycle bin, shortcuts, .ico
  reading): `launcher_sys_win.cpp` holds the Win32 calls, `launcher_sys_posix.cpp` the Linux half (plain POSIX
  where there is a choice: a Mac half can start from it). launcher_app.cpp itself includes no system header.

- `launcher/` is shared by every game (it never names one): the window (SDL3 with SDL's own 2D renderer)
  and the pages (Dear ImGui, the same version Aurora uses). The look (colours, spacing, the header, the page
  list's line-drawn glyphs, the Play button) is `ApplyStyle`, `DrawHeader`, `DrawNav`, `PlayButton` in
  launcher_app.cpp; the font is Inter (third_party/fonts, copied as `fonts\` next to the program), sized by the
  display's scale. **The letters are checked before they are shown** (`launcher_text_check.cpp`, `App::MakeRenderer` /
  `App::FontCheck`; docs/ANDROID.md 35): every letter is drawn from one texture (ImGui's font atlas); a driver that cannot
  make it (too big: a phone's GPU takes 8192 px a side, the atlas was 4096 x 16384 at a phone's 2.75x density) or samples
  it wrongly draws every letter as a block. So: SDL's renderer draws a test texture into a render target and reads it back
  (else the next renderer SDL has; not on Android, where a window can't change renderer in one run); then the fonts are made at the first "font level" whose atlas fits the driver (and, on
  Android, 16 M pixels), is made, and draws a letter-less spot dark and a solid spot white (on Android again 5 frames
  after the window shows: the check can not draw before). Levels: 0 normal; 1 Japanese
  letters only while the language is Japanese (same look otherwise); 2 letters' pictures at half size
  (`RasterizerDensity`: same layout, softer); 3 ImGui's built-in font. Each step is in the launcher log ("renderer:",
  "fonts:" lines). Test switches: `XD_LAUNCHER_TEXT_TEST=maxtexture:<px>,notexture:<n>,noatlas:<n>,nosample:<renderer>`,
  `XD_LAUNCHER_RENDERER=<SDL renderer name>`; unit test `launcher_text_check_test` (every renderer of the PC, a texture
  that draws blocks on purpose). The game fills in a `launcher::GameInfo`
  (`include/launcher.h`): names, folders, its settings, its disc check and save reader.
- `engine/settings_ui/` draws presets, settings and controls from the settings registry
  (engine/settings). It only needs Dear ImGui, so the in-game overlay can reuse it.
- `games/xd/launcher/xd_launcher.cpp` is XD's part: `xd_settings::Register`, `PortXD_JudgeDisc`
  (src/disc_verify.c, the game's own check), the folders (src/xd_user_folder.h), the save reader (save/).
- Settings are written only through `engine::settings::Registry` and the mod list through
  `engine::mods` (`ReadModListFile`, `AddNewMods`, `WriteModListFile`), never by hand.

A separate program rather than a mode of xd.exe: xd.exe reserves the GameCube's memory and starts the
graphics engine before anything else, which is heavy and can fail; the launcher must open at once, also when
the game can't start (no disc yet, a wrong disc, a graphics problem), and never touch game state.

## Testing

    set XD_SETTINGS_DIR=%TEMP%\launcher_test\settings   (settings.ini, mods.ini and mods\ from there)
    set XD_CARD_DIR=%TEMP%\launcher_test\card           (the memory card from there)
    set XD_WINDOW_OFFSCREEN=1
    set APPDATA=F:\some\test\appdata                    (the user folder, so the disc's icon goes there)
    set XD_SHORTCUT_DIR=F:\some\test\shortcuts          (the shortcut buttons write there, not to the Start menu)
    set XD_LAUNCHER_SCRIPT=disc:<iso>|wait:disc|page:settings|set:system.disc_timing=fast|shot:<png>|play|wait:game|quit
    xd_launcher.exe

**A test never writes the player's own settings.ini / mods.ini.** Give every test run its own `XD_SETTINGS_DIR`
(Python tools: `savepoints.private_settings(env, folder)`: an Original settings.ini of the run's own, no mods.ini;
not a copy of the player's files, so a test's result never changes with his settings). If one is forgotten,
the programs refuse by themselves: a scripted launcher (`XD_LAUNCHER_SCRIPT`), the game it starts, and any xd.exe
test run (scripted, replayed, off screen...; the one definition is `games/xd/src/xd_test_run.h`) read the player's
files but skip every write and print `test run: not saved to the player's settings (XD_SETTINGS_DIR not set)`
(`GameInfo::playerFilesReadOnly` here). A launcher a player starts saves as always. The proof, on a scratch APPDATA:
`python tools/test_settings_guard.py`.

The steps are listed at the top of `include/launcher.h`. Reports page: `page:reports`, `report:<n>` (1 = newest),
`exportoption:name=on|off`, `exportoption:dump=on|off`, `export:<file.zip>` (as if chosen in the Save window),
`deletereport`, `session:<n>` (the play-session window on session n, 1 = newest), `savesession:<file.zip>`. Make test reports with xd.exe's `XD_BUG_REPORT_AT` / `XD_TEST_CRASH` under a test APPDATA. xd.exe started by Play inherits the environment
(so the same test settings and card, and XD_INPUT_SCRIPT if set).

Stream overlay (Settings > System): under the switches `system.stream_overlay`, `system.stream_overlay_moving` ("Moving pictures") and
`system.stream_overlay_look` come two buttons (drawn by `App::DrawOverlayHelpRow` through `settings_ui::Options::afterRow`): "Open overlay folder"
(`<data folder>/stream_overlay`; not there yet = a sentence saying to start the game once with the overlay on) and "How to use it in OBS" (opens
`Stream overlay guide.txt` from the program's folder; `docs/STREAM_OVERLAY_GUIDE.md` made into text by `tools/stream_overlay/make_guide.py`,
packed by package_release.py / package_linux.py / package_mac.sh). Script steps `overlay:folder|guide` (a script run opens nothing, it logs the path);
test: `python tools/test_launcher_pad.py --build <bin> --only overlay`.

## Mods made for a newer port (mod.json "needs_port", 0.9.0)

A mod may say `"needs_port": "0.9.0"` (docs/MODDING.md). Adding such a zip to an older launcher (Installed tab, Add a mod; the Browse tab installs through the same path) is refused with
"This mod needs Pokemon XD PC 0.9.0 or newer; you have X. It was not added."; a folder put into the mods folder by hand is listed by the game as not usable with the same sentence. The Thunderstore
details show the warning before the install when the description starts with "Needs Pokemon XD PC <version> or newer." and this launcher is older. Tests: `XD_PORT_VERSION_FOR_MODS=<version>`.

**Update only what changed** (docs/MODEL_UPDATES.md): an out-of-date Ultra Sun / Ultra Moon or Battle Revolution copy whose converter versions all have a file list in `usum_changes.json` / `pbr_changes.json` shows "Update N models (about M minutes)" next to "Make everything again"; the converter is run with `--update-files`. Script verb: `extraupdate:<id>`.
