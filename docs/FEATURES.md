# Features

Everything Pokemon XD PC can do, in one place, with where it works and what it needs. How to use each one, step by step:
[PLAYER_GUIDE.md](PLAYER_GUIDE.md). What changed in each version: [CHANGELOG.md](CHANGELOG.md).

## How to read the tables

**Systems**

- **All** = Windows, Linux, Mac and Android.
- **PC** = Windows, Linux and Mac.
- **Mac** is one app for every Mac: it is an Intel (x86_64) program, and Macs with Apple silicon (M1 and later) run it through
  Rosetta 2. It needs macOS 13.3 or newer. There is no native Apple-silicon build yet.
- **Linux** is x86_64. **Android** is a beta (Android 9 or newer, arm64 and x86_64).
- Windows is where everything is developed and tested every day. Linux and Mac are test builds: the same features, with fewer
  players so far. "not checked" means nobody has confirmed it on that system yet.

**Presets.** **Original** is exactly the GameCube game: every enhancement is off. **Enhanced** turns on the recommended
improvements. **Custom** is your own mix. In the tables:

- **every preset**: it does not change the game (or it is something you start yourself, like an online room), so it works in Original too;
- **off in Original**: an option you turn on (Enhanced turns most of them on);
- **Enhanced**: only in an Enhanced playthrough (chosen when you start a New Game).

**Your own discs.** Nothing from any game comes with the port. You always need your own **Pokemon XD: Gale of Darkness (USA,
GXXE01)** disc image. Some extras are made from other discs or dumps of your own, on the launcher's **Extra assets** page:
Pokemon Battle Revolution (Wii), Pokemon Colosseum (GameCube), the Japanese or European XD disc, Pokemon Ultra Sun / Ultra Moon
(3DS cartridge dump or decrypted .cia), and the fan game Pokemon XG (1.2.1). The table says which.

## Playing faithfully

| Feature | Systems | Needs | Preset |
|---|---|---|---|
| The whole game from its own code (not an emulator): story, battles, Colosseums, Mt. Battle, Battle CDs, VS mode | All | XD disc | every preset |
| Original preset: GameCube timing, random numbers and quirks; loading times follow the GameCube's disc drive | All | | every preset |
| Saves in the GameCube's own format: they load in Dolphin and on a GameCube, and the other way round | All | | every preset |
| GameCube-style controllers, Nintendo's GameCube controller adapter, keyboard, remapping on the Controls page | PC (adapter: Windows, Linux; Mac not checked) | | every preset |
| Touch buttons (three layouts you can move and resize) | All (PC: on a touch screen) | | every preset |

## Looks and sound

These change only what you see and hear: the game plays the same.

| Feature | Systems | Needs | Preset |
|---|---|---|---|
| Higher resolution (up to 8 times the GameCube's), full screen, borderless window | All | | off in Original |
| Widescreen (16:9, 16:10, 21:9 or the window's shape), with menus and battle boxes at the screen's sides | All | | off in Original |
| Frame rate 60 and higher (120, 144, 165, 180, 240, the monitor's), frame pacing for monitors that aren't 60 Hz | All | | off in Original |
| Anti-aliasing (FXAA, MSAA), texture filtering | All | | off in Original |
| HD texture packs (Dolphin-style packs, switched live) | All | a pack | off in Original |
| HD texture maker: a sharper copy of the game's pictures, made on your PC (asks before it downloads the upscaler) | PC | XD disc | off in Original |
| Battle Revolution models for the Pokemon in battle | All | Battle Revolution disc | off in Original |
| Ultra Sun / Ultra Moon models, with forms and shiny models; Looks: which model source to show, per Pokemon too | All | Ultra Sun / Ultra Moon dump | off in Original |
| Separate volumes for music, effects and cries; music while the port's menus are open | All | | every preset |
| PC button pictures (Xbox, PlayStation, keyboard...) in the game's own prompts | All | | off in Original |
| Performance mode for weak PCs and phones (on by default on Android) | All | | off in Original |
| Frame rate counter | All | | every preset |

## Comfort and speed-ups

| Feature | Systems | Needs | Preset |
|---|---|---|---|
| Fast-forward (hold or toggle, 2x to 16x; the music can stay at normal speed) | All | | off in Original |
| Text speed (2x, 3x, instant) and fast battle animations | All | | off in Original |
| Settings inside the game (SETTINGS in the field menu and on the title screen; the game is paused while it is open) | All | | every preset |
| Auto save (when you reach a new place, after a catch, every few minutes) | All | | Enhanced (off by default) |
| Pause when the window is in the background; controller in the background | PC | | off in Original |
| Speedrun timer, skip the logos, play statistics | All | | off in Original |
| Cheat menu (catching, EXP, money, items, shiny chance...; a save that used it is marked) | All | | Enhanced |
| More PC boxes (up to 32) | All | | off in Original |
| Save states (four slots; experimental, not with mods, a speedrun timer or online) | Windows, Linux, Mac; Android not checked | | off by default |

## Saves and transfers

| Feature | Systems | Needs | Preset |
|---|---|---|---|
| Several saves side by side, rename, duplicate, delete to the recycle bin | All | | every preset |
| Automatic save backups (the newest 10), restore from the Save page | All | | every preset |
| Import from Dolphin or a GameCube memory card (USA, European and Japanese saves) | PC (Android: import a file) | | every preset |
| Game Boy Advance trade (Ruby, Sapphire, Emerald, FireRed, LeafGreen) | PC; Android not checked | a GBA save | every preset |
| Copy Pokemon from a Pokemon Colosseum save into the PC boxes | PC; Android not checked | a Colosseum save | every preset |
| Save editor (Pokemon, trainer, bag; a change that alters the game marks the playthrough) | PC; Android not checked | | every preset |
| Your data in your user folder or portable (next to the game), move it with one button | PC | | every preset |

## Online and local battles

| Feature | Systems | Needs | Preset |
|---|---|---|---|
| Online battles with a friend: a room code, direct connection, encrypted, no server of ours | PC; Android not checked | both the same version and game | every preset |
| Rooms for 2, up to 4 or up to 8 people, watchers, own rules and clauses, records, setups shared as codes | PC; Android not checked | | every preset |
| "On the same network": two PCs at home, no internet needed | PC; Android not checked | | every preset |
| Online trades (from the title screen or the Pokemon Center PC); every Pokemon is checked first | PC; Android not checked | | every preset |
| Battles on this PC: two players at one game with two controllers | PC; Android not checked | two controllers | every preset |
| Online trainer card: your title, name and look in online battles | PC; Android not checked | | every preset |

## Randomizer, challenges and rule sets

All of these are chosen on the **New Game setup screen** and kept with the save.

| Feature | Systems | Needs | Preset |
|---|---|---|---|
| Randomizer (Light, Classic, Chaos or Custom; a code makes the same game again): wild Pokemon, trainers, Shadow Pokemon, items, TMs, tutors, shops, starter, Mt. Battle and Colosseum teams... ([guide](RANDOMIZER_GUIDE.md)) | All | | Enhanced |
| Challenges: no items in battle, Nuzlocke, level caps | All | | off in Original |
| More Shadow Pokemon (10% to 100% of the possible ones) | All | | Enhanced |
| Choose your starter (any Pokemon your playthrough has, or two) | All | | Enhanced |
| Rule sets: XD, Gen 4, Gen 5, Gen 6, Gen 7; the physical / special split; modern types (Fairy) | All | | Enhanced |
| Exp. Share for the whole team (Automatic: on with the Gen 6 and Gen 7 rules; or On / Off at any time in Settings) | All | | Enhanced |
| Pokedex for all 807 Pokemon (in the P*DA's Strategy Memo) | All | entry texts: Ultra Sun / Ultra Moon dump | Enhanced |

## Extra Pokemon and forms

Made once on the launcher's **Extra assets** page, from your own discs. A playthrough uses them when you choose them at New Game.

| Feature | Systems | Needs | Preset |
|---|---|---|---|
| Gen 4 Pokemon (107, Turtwig to Arceus), their moves, abilities and items | All | Battle Revolution disc, or Ultra Sun / Ultra Moon dump | Enhanced |
| Gen 5, 6 and 7 Pokemon (314, Victini to Zeraora), Alolan forms, Mega Evolution, Primal Groudon / Kyogre, battle forms | All (Android: slow to make; a pack made on a PC can be imported) | Ultra Sun / Ultra Moon dump | Enhanced |
| Prize desk pages with evolution items, Mega Stones, Plates and Memories | All | the packs | Enhanced |
| Colosseum characters (Wes, Rui and 72 other trainers) as your look on the online trainer card | All | Colosseum disc | every preset |
| Pokemon XG (the fan game) from your own XG disc, with its own saves; randomizer, challenges and online with other XG players | PC; Android not checked | XG 1.2.1 disc image | every preset |

Not complete: some Gen 5-7 abilities and moves say "no effect in this game yet", and Z-moves only do damage.

## Languages

| Feature | Systems | Needs | Preset |
|---|---|---|---|
| The game in Japanese | All | Japanese XD disc (GXXJ01) | every preset |
| The game in German, French, Italian or Spanish | All | European XD disc (GXXP01) | every preset |
| The port's own screens in those languages (machine-made translations; corrections welcome) | All | | every preset |

## Mods

| Feature | Systems | Needs | Preset |
|---|---|---|---|
| Mods: data, text, pictures, sound, models, new Pokemon, moves and items, battle scripts, story scripts, new places | All | | never in Original |
| Add a mod from its zip; checks before it is switched on; updates with signing and roll back | All | | never in Original |
| Mods page in the game (MODS, left of SETTINGS on the title screen) | All | | never in Original |
| Mod browser: the port's community on Thunderstore (asks before it goes online) | PC | | |
| Making mods: the [Modding guide](modding/README.md) | | | |

**Optional mods** by the port's makers, separate downloads (not in the game's download or its updates): More Player Models (play as Wes,
Brendan, Rui or May; needs your Colosseum disc), Pokemon Follow (a Pokemon from your party follows you; press A to talk to it), Co-op: Player 2
(a second player on controller 2), Battle Tower (Singles or Doubles at level 50, your own Pokemon or rentals from the Tower's PC) and
Safari Zone (Pokemon roaming the grass, water Pokemon swimming up to the pond's shore), new places built from your own disc. With the
Gen 4 / Gen 5-7 Pokemon in your playthrough, the Tower and the Safari Zone have those Pokemon too. They need Pokemon XD PC 0.9.0 or newer and are made
for the plain USA disc. On Android, mods that build pieces from your disc are not checked yet.

## Tools

| Feature | Systems | Needs | Preset |
|---|---|---|---|
| Bug reports: F10 (screenshot, the input that led there, log, settings; a note over the picture says "Saving bug report..." and then where the zip is); automatic reports after a crash or a freeze; export as a zip from the Reports page. Nothing is ever sent by the program | All (Android: pause list, BUG REPORT) | | every preset |
| Recordings of your input (replay them to find bugs), F11 marks, F12 screenshots | All | | every preset |
| Battle replays: keep battles, watch them with pause, speed and a free camera; export as a video | PC; Android not checked | | every preset |
| Photo mode (F8): pause, free camera, pictures at high resolution | All | | off in Original |
| Stream overlay for OBS: your party on your stream ([guide](STREAM_OVERLAY_GUIDE.md)) | PC | OBS | every preset (off by default) |
| Discord presence: what you are doing, next to your name in Discord (only talks to the Discord app on the same PC) | PC | the Discord app | every preset (on by default) |
| Updates: the launcher asks first, then updates itself | All | | every preset (off until you say yes) |
| Start options for other launchers, Steam shortcuts and scripts ([COMMAND_LINE.md](COMMAND_LINE.md)) | PC | | every preset |
| Developer menu (story points, warps, flags, battles) | All | | never in Original |

## What the port doesn't do, and known limits

- **It is not finished.** It is a public beta: expect crashes, stalls and graphics differences, and keep backups of saves you care
  about. Version 1.0 comes when a whole playthrough matches the GameCube frame by frame.
- **No game files are included.** Without your own disc image there is nothing to play. The game itself is the USA disc (GXXE01)
  only; the Japanese and European discs are used for their languages, not played as they are.
- **Timing** is a few video frames off the GameCube in some loads and scene starts. You won't see it in normal play, but it matters
  for speedruns and for exact random numbers.
- **Graphics** are close to the original, not yet identical in every scene. Some later story scenes have not been played much yet.
- **Mac:** no native Apple-silicon build (it runs through Rosetta 2); the app is not signed by Apple, so macOS asks before the
  first start. Fewer players have tried it than on Windows.
- **Linux:** x86_64 only; fewer players than on Windows.
- **Android:** a beta; not in the Play Store. No mod browser and no HD texture maker on the phone.
- **Online** needs a direct connection between the two PCs: some networks (VPNs, strict routers, some mobile or company networks)
  block it, and there is no relay server. Both players need the same version; XD and XG players can't meet.
- **Pokemon Colosseum** is not playable in the port (its characters and saves can be used in XD).
- **Gen 5-7:** some abilities and moves have no effect yet, and Z-moves only do damage.

## How it is checked

Every change is tested against recordings of real play that are replayed in the port and checked frame by frame; battles and
graphics are also compared value by value against the Dolphin emulator. Game code is fixed in the decompilation, so the port and
the decompilation improve together.
