# Player guide

How to do things with Pokemon XD PC, step by step. What the port can do is listed in [FEATURES.md](FEATURES.md), and what
changed in each version in [CHANGELOG.md](CHANGELOG.md).

Everything here is done in the launcher (it opens first) unless it says "in the game". Your own discs are only read, never
changed, and nothing from any disc comes with this program: what you make from them is kept in your data folder
(`%APPDATA%\Pokemon XD` on Windows), on your PC.

## Contents

- [The first start](#the-first-start)
- [Controls](#controls)
- [Settings and the launcher](#settings-and-the-launcher)
- [Optional mods](#optional-mods)
- [Play with two players on one PC](#play-with-two-players-on-one-pc)
- [Everything else, step by step](#play-pokemon-xg-from-your-own-xg-disc): Pokemon XG, other languages, Battle Revolution models and
  the Gen 4 pack, online, bringing a save in, randomizer and challenges, Discord presence, start options, where your data is kept
- [Saves](#saves)
- [Icon and launcher background](#icon-and-launcher-background)
- [Mac: what to expect](#mac-what-to-expect)
- [Android: what to expect](#android-what-to-expect)
- [Reporting a bug](#reporting-a-bug)

## The first start

1. Download your system's file from the [Releases page](https://github.com/imyourhuckleberryponcho/Pokemon-XD-PC-Port/releases)
   and unpack it. On Windows the folder looks like this:

   ```
   Pokemon XD PC\
     Pokemon XD Launcher.exe    <- start here
     Read me.txt
     game\             the launcher, the game and their libraries (keep them together)
   ```

2. Start `Pokemon XD Launcher.exe` (Linux: `Pokemon XD Launcher.sh`; Mac and Android: the app). The launcher asks once where your
   data should be kept, then shows the Disc page: choose your disc image (Pokemon XD, USA: `.iso`, `.gcm`, `.rvz`, `.wia`, `.gcz` or
   `.ciso`). After it has been checked, later starts use it again without asking.
3. Pick a preset (the launcher asks the first time): **Original** is exactly the GameCube game, **Enhanced** adds the port's
   improvements, **Custom** is your own mix. Then press **Play**.

The first time, and once after each update, the launcher prepares the game's graphics for your PC before the game starts (a
progress bar on the Disc page, usually under a minute). After that the first visits to new places don't stutter.

The Disc page can also make a Start menu or desktop shortcut. (`game\xd.exe` can be run directly too, or you can drag the disc
image onto it.)

## Controls

A GameCube-style controller (any controller SDL supports), Nintendo's GameCube controller adapter, the keyboard, or touch buttons
(they show once you touch the screen). Default keys: arrows = main stick, `X` = A, `Z` = B, `C` = X, `S` = Y, `D` = Z, `Q`/`W` = L/R,
`Enter` = Start. Keys and controller buttons can be changed on the launcher's Controls page.

In the game: F10 = bug report, F11 = a mark in the recording, F12 = screenshot, F8 = photo mode (when it is switched on), Tab or
the right stick's click = fast-forward (Enhanced).

## Settings and the launcher

The launcher has a page for each part: Disc, Preset, Settings, Controls, Mods, Save, Extra assets and Reports, with the Play bar at
the bottom. Choose a preset (**Original**, the GameCube game exactly; **Enhanced**, the recommended improvements; or **Custom**),
then change single settings if you like: anything that differs from the GameCube is marked. Everything is stored in
`settings.ini` in your data folder.

The **Original** preset behaves like the GameCube; enhancements are off unless you turn them on. The Preset page also has
"Best looks (fast PC)" and "Smooth on a weak PC". The full list of what you can turn on is in [FEATURES.md](FEATURES.md).
Some rows are marked "doesn't work yet": they are planned and do nothing so far.

The same settings can be changed inside the game: SETTINGS after EXIT in the field menu, or left of OPTIONS on the title screen
(the game is paused completely while that page is open).

## Optional mods

Some extras are mods you add yourself. They are not part of the game's download or its updates.

- Launcher, **Mods** page, **Add a mod (.zip)...**: choose the mod's zip (or drop the zip on the launcher window). The launcher
  checks it and adds it **switched off**. A mod that builds pieces from your own disc (Battle Tower, Safari Zone, More Player Models) does
  that while it is added; one that needs another disc asks for it.
- Tick the mod in the list to switch it on. Most mods are chosen on the New Game setup screen; a mod that only adds a place can also
  be added to a playthrough you have already started. The mod's row says which.
- The port's own optional mods: **Battle Tower** (next to Mt. Battle: Singles or Doubles at level 50 with your own Pokemon or rentals
  picked in the Tower's PC; your Pokemon are never changed), **Safari Zone** (next to Agate Village; it opens when you reach Agate),
  **Pokemon Follow** (a Pokemon from your party walks behind you; face it and press A to talk; FOLLOW in the party menu picks who follows),
  **More Player Models** (Wes, Brendan, Rui or May; needs your Colosseum disc) and **Co-op: Player 2** (needs a New Game). Each zip has a
  Read me that says more.
- The **Browse** tab (Windows, Linux, Mac) lists the mods of the port's community on Thunderstore. It asks before it goes online.
- Only install mods from people you trust: the checks lower the risk, they cannot prove a mod harmless.
- Making mods yourself: the [Modding guide](modding/README.md).

## Play with two players on one PC

Two players can battle each other at one game, each with their own controller.

- Plug in two controllers. On the title screen choose VS MODE, then ONLINE BATTLE (the same pages as an online room).
- On the first row, **Connect**, choose **On this PC** with left / right. Then set up the room as for an online battle (rules, teams).
- While one player chooses, a card hides the choice from the other. Rematch or Leave at the end, as online.

Everything here is done in the launcher (it opens first) unless it says "in the game". Your own discs are only read, never
changed, and nothing from any disc comes with this program: what you make from them is kept in your data folder
(`%APPDATA%\Pokemon XD`), on your PC.

## Play Pokemon XG (from your own XG disc)
- You need a disc image of Pokemon XG version 1.2.1 (the fan game) that you made yourself; this program does not
  include it.
- Launcher, Disc page: choose that image the way you would choose the XD one. It says "XG mode"; press Play.
- XG keeps its own saves, apart from XD's (in the folder "xg" inside your data folder), so your XD saves are never touched.
  A save only loads in its own game; the Save page marks every save XD or XG.
- Works in XG: the randomizer (also the starter), the challenge rules, and online battles and trades with other XG
  players (XD and XG players cannot play each other).
- Not in XG (greyed with a reason): Gen 4 Pokemon and rules, the Fairy / modern types (XG has its own), and language
  packs (they would replace XG's own text).
- To play XD again, choose your XD disc on the Disc page.

## Play in Japanese or another language (Extra assets, Language)
- The game stays your USA copy (keep it on the Disc page: the game's code comes from it); a language pack only
  changes its text, menus and pictures. You make a pack from a disc of that version.
- Japanese: launcher, Extra assets page, "Pokemon XD (Japanese)": choose your Japanese disc (game ID GXXJ01) and
  press "Make the Japanese pack". It copies a few hundred MB and takes a few minutes.
- German, French, Italian and Spanish: the same page, "Pokemon XD (European, PAL)": choose your European disc
  (GXXP01) and press "Make the language pack".
- When it says Done, choose the language in the "Language" row of the Play bar at the bottom of the launcher (or in
  the game: SETTINGS, Language). It applies the next time the game starts; in the game the "Restart now" row
  does that for you. Choose English (US) to go back.
- The port's own screens in these languages are machine-made translations: corrections are welcome.

## Battle Revolution models and the Gen 4 pack (Extra assets; needs your own Pokemon Battle Revolution disc)
- You need a disc image of Pokemon Battle Revolution (Wii, USA) as well as your XD disc.
- Launcher, Extra assets page, "Pokemon Battle Revolution (USA)": choose the disc and press "Make models and Gen 4
  pack". It usually takes a minute or two and is done once.
- Models: tick "Use them in the game" (the setting "Battle Revolution models", also in Settings and in the game's
  SETTINGS). Pokemon in battle then look like Battle Revolution's. It is an improvement, so it makes the preset
  Custom; it applies the next time the game starts. Without it the game looks as before.
- Gen 4 Pokemon (107 of them, Turtwig to Arceus): start a NEW playthrough, and on the New Game setup screen choose
  "Gen 4 Pokemon and rules". A save made with it stays tied to the pack and says so if the pack is missing. Not in
  the Original preset, and not in XG.
- After a program update, "Look again" and, if it says out of date, "make again" on the Extra assets page.

## Play online (battles and trades with a friend)
- You both need your own copy of the game, the same version of this program, and the same game (XD with XD,
  XG with XG). It works in every preset.
- Make a room: on the title screen choose VS MODE, then ONLINE BATTLE (or EXTRAS, ONLINE, Battle a friend), then
  "Make a room". Choose the rules (rule set, single or double battles, teams, levels, items). The game shows a
  6-letter room code (like ABC-DEF) in big letters: tell it to your friend and wait on that screen (it keeps
  looking for about 3 minutes).
- Join a room: the same menu, "Join a room"; type the code (on-screen keyboard, or your keyboard). You see the host's
  rules in plain words and what you may be missing (for example the Gen 4 pack: the game offers to restart into
  the room). Press Accept, then both press Ready. The game presses its own menus for you while a loading
  screen is up: do not press buttons then. Afterwards: Rematch or Leave.
- Trade: title screen, EXTRAS, ONLINE, "Trade with a friend", or in the story at the Pokemon Center PC, "Trade with
  a friend online". Same room code. Every Pokemon is checked before it is offered, and both of you say Yes before
  anything changes; a dropped connection changes nothing.
- The two PCs connect directly. There is no server of ours: only the button presses travel, encrypted, between you
  two. Free public services are used just to introduce the two PCs to each other. Your friend can see your
  internet address (the game warns you): only share a code with people you trust.
- "Could not open a direct connection" means one of your networks blocks it (a VPN, a strict router, some mobile
  or company networks). Try: turn a VPN off; have one of you play on another network, for example a phone hotspot;
  check that the code is typed right and that you both have the same version. Still stuck: press F10 right
  then and send the report (see "Reporting a bug").
- Two PCs at home on one network: choose "Connect: On the same network" with left / right on the first row of the battle or trade
  page; no internet needed. Your firewall may ask once to let the game use the network.
- Rooms can be for two, up to 4 or up to 8 people (ROOM SETTINGS). A room's setup can be saved and shared as
  a code.

## Bring a save in (Save page: Dolphin / GameCube, Japanese, European, GBA, Colosseum)
Do these with the game closed. Nothing is ever replaced: you always get a NEW save, and the file you chose is only copied.
- Dolphin or a GameCube memory card: Save page, "Import from Dolphin / GameCube...". The launcher looks in Dolphin's
  folders by itself (USA, European and Japanese saves) and lists what it finds; click one to see what is in it, then
  "Add as a new save". Something elsewhere (a .gci, a whole memory card image, a cheat device's .gcs / .sav): "Choose a file...".
- Japanese save: "Import a Japanese save...". It is turned into the USA game's layout: trainer, Pokemon, PC boxes, bag,
  Pokedex and story are kept; names stay in Japanese characters, and the game goes on at the entrance of the place you
  saved in. The text stays English unless you made the Japanese pack and chose Japanese (see above).
- European save: added as it is. With the European language pack made and its language chosen, it reads as you played it;
  otherwise the text is English.
- Game Boy Advance trade: open a save on the Save page, press "GBA trade...", choose a GBA save (Ruby, Sapphire, Emerald,
  FireRed, LeafGreen), pick one Pokemon on each side (the list says why one cannot go) and press "Trade these two". Both saves
  are backed up first; the GBA save is not changed (a new copy named &lt;name&gt;.traded.sav is made beside it).
- Colosseum: open a save, press "Colosseum import...", choose a Pokemon Colosseum (USA) save, tick the Pokemon and press
  "Copy the ticked Pokemon into the PC boxes". Shadow Pokemon not purified yet and Eggs stay behind.
- Saves from XD and XG look alike: when the launcher cannot tell which game a save is from it asks you.

## Randomizer and challenges
- Start a NEW GAME (not in the Original preset). The New Game setup screen opens; there choose Randomizer: Light,
  Classic, Chaos or Custom (every switch its own row: wild Pokemon, trainers, Shadow Pokemon, items, TMs, the starter
  and more). Every randomized game has a code: the same code makes the same game, so you can share it; "Use a friend's
  code" types one in.
- Challenge rules on the same screen: No items in battle, Nuzlocke (a fainted Pokemon is lost to the last PC box, one
  catch per area) and level caps (no experience past the next boss's highest level).
- The choice is kept with the save. The game restarts once by itself to apply it, straight back into your New Game.
  Randomizer and the challenges also work in XG.
- Also on that screen: More Shadow Pokemon, the rule set (XD, Gen 4, Gen 5, 6 or 7), modern types, choosing your starter and the
  optional mods. Every row has a description box.
- Every randomizer option, with examples: the [Randomizer guide](RANDOMIZER_GUIDE.md) (also in the download).

## Discord presence
- If the Discord app is running on this PC, the launcher and the game show what you are doing ("In the launcher",
  "Story mode", "In a battle", "Online battle") and for how long, next to your name in Discord. It is on by default,
  talks only to the Discord app on this same PC, and shows no save name, trainer name or place.
- To turn it off: Settings page of the launcher, or SETTINGS in the game, "Discord presence".

## Start options (for other launchers, Steam shortcuts, scripts)
Another launcher (RecompLauncher, a Steam shortcut, Steam Deck / Bazzite) can start the game with options written after
the program's name. The launcher takes the same options and hands them to the game. Every option is for that one
start only and is never saved (a disc that loads is remembered, as always).
- `--disc <file>`: use this disc image. Just the file after the program's name still works too.
- `--fullscreen`, or `--windowed` for a window.
- `--data-folder <folder>`: keep saves, settings, logs, cache and mods in that folder for this start. A new folder starts
  empty, so your normal saves are not touched.
- `--preset original` or `--preset enhanced`: play with that preset (Original is exactly the GameCube game).
- `--save <name>`: load the save with that name (the names on the launcher's Save page). A name that does not exist is
  reported and the game does not start.
- `--no-launcher`: go straight into the game with the remembered disc (or `--disc`); the program you started stays open
  until the game ends, so a Steam shortcut follows the game itself.
- `--help` and `--version`.

Windows: `"Pokemon XD Launcher.exe" --no-launcher --fullscreen --preset enhanced`. Linux: `./"Pokemon XD Launcher.sh" --no-launcher --fullscreen`.
Mac: `open -a "Pokemon XD" --args --fullscreen`. More in [COMMAND_LINE.md](COMMAND_LINE.md).

## Where your data is kept
Saves, settings, mods, logs and bug reports live in one data folder (`%APPDATA%\Pokemon XD`, `~/.local/share/Pokemon XD`,
`~/Library/Application Support/Pokemon XD`).
- The first time the launcher starts it asks once where it should be: your user folder (recommended: it survives deleting or
  updating the game folder) or next to the game (portable: for a USB stick or one folder).
- Launcher, Save page, "Where your data is kept": "Open data folder"; "Move my data..." (user folder <-> portable: it
  copies everything, checks the copy, switches, and puts the old folder in the recycle bin / trash so nothing is lost; the
  launcher then starts again); "Remove all game data..." (asks first, names the folder, offers to export your saves first).

## Saves

Saves stay in the GameCube's own format, one `.gci` file per save, in `%APPDATA%\Pokemon XD\USA\Card A` (your first save) —
the same layout as Dolphin's "GCI folder" memory cards, so saves can be copied between Dolphin and the port. The launcher's
Save page keeps several saves side by side (every save after the first is in `%APPDATA%\Pokemon XD\saves\<id>`), makes
automatic backups (the newest 10, in a `save_backups` folder beside each save) and imports saves from Dolphin or a GameCube
card (USA, European and Japanese), trades with Game Boy Advance saves and copies Pokémon over from a Colosseum save.
Pokémon XG keeps its own saves (`%APPDATA%\Pokemon XD\xg`).
Open a save on the Save page to see what is in it; "Edit save..." changes Pokemon, trainer and bag (the save as it was goes into
the backups first, and a change that alters the game marks the playthrough as "cheats used").
Tools you can build: `xd_save_dump` (show what is in a save), `xd_save_convert` (GameCube/PC byte order) and
`xd_gba_trade` (trade with Game Boy Advance Pokémon saves the way the GameCube link cable does).

## Icon and launcher background

The program ships with its own original icon. After your disc has been checked, the launcher can use art from
**your own disc** instead: the game's logo (the default), its banner, Pokémon and trainer pictures, or 3D renders of
Shadow Lugia, Eevee and the hero that the game draws once in the background (about a minute, the first time). The
launcher background works the same way: a rendered scene, the map of Orre or the menus' pattern. All of it is made
on your PC from your disc and kept in `%APPDATA%\Pokemon XD\icons` and `backgrounds`; none of it is part of this
repository or of a build.

## Mac: what to expect

The Mac build is a test build. Players have run it on Apple M2 Macs (picture, sound, controllers, settings and saving work). If
you have a Mac and your own disc image: please tell us how far you get.

- It is an Intel (x86_64) program. Apple-silicon Macs run it through Rosetta 2 (macOS offers to install it). It needs macOS 13.3
  or newer.
- The app is not signed by Apple. macOS refuses to open it at first: right-click the app and choose Open, or allow it under System
  Settings > Privacy & Security > Open Anyway (once after each new version too). The `Read me (Mac).txt` in the download has the steps.
- If A and B (confirm and cancel) seem the wrong way round on your controller, the line `gamepad1.layout = label` (or `= position`)
  in `settings.ini` in `~/Library/Application Support/Pokemon XD` changes whether the buttons follow their printed letters or their
  place on the controller. Please tell us which controller it was.
- The download contains a script that writes a first-run report (no game data in it). Sending that file back, whatever happens,
  helps a lot.

## Android: what to expect

The Android app is a beta: it can still crash, freeze or stutter, and not every phone has been tried.

- One `.apk` file (arm64 and x86_64) for phones, tablets and BlueStacks, Android 9 or newer. It is not in the Play Store: allow
  "install unknown apps" once.
- You need your own disc image on the phone. The app has on-screen touch buttons (three layouts you can move and resize) and a
  pause list (SETTINGS, BUTTONS, PHOTO MODE, BUG REPORT, QUIT).
- The packs can be made on the phone (Battle Revolution, Colosseum, languages, Ultra Sun / Ultra Moon). The Gen 5-7 pack is slow there
  (hours): "Export packs for a phone" on the PC launcher's Extra assets page makes one zip of packs made on a PC, to import in the app.
- Not on Android: the mod browser, making HD textures (adding a texture pack zip works) and the start options.
- Something went wrong? Pause list, BUG REPORT, or "Save a report..." on the launcher's first page; post it in the Discord.

## Reporting a bug

1. **Press F10 when something goes wrong.** That saves a bug report in `%APPDATA%\Pokemon XD\reports` with a
   screenshot, the controller input that led there (it can be replayed, which is how bugs get found), the log and
   your settings. If the game crashes or gets stuck, a report is written automatically. F11 adds a marker to the
   input recording ("the bug is at my second marker"). F12 takes a screenshot.
2. **Open the launcher's Reports page and press Export.** It makes one zip of the report; your Windows user name
   is hidden in it. Nothing is ever sent by the program itself: you decide what leaves your PC.
3. **Post the zip in the [Discord](https://discord.gg/XVbDVXH4Pn)** with a sentence on what you saw and what you
   expected. (No Discord? Open an issue on this repository and attach the zip.)

Please do not post screenshots, videos or files of the game itself in issues on this repository.
