# Pokémon XD: Gale of Darkness — PC Port

[![Discord: join](https://img.shields.io/badge/Discord-Join%20the%20server-5865F2?logo=discord&logoColor=white)](https://discord.gg/XVbDVXH4Pn)

A native PC port of **Pokémon XD: Gale of Darkness** (GameCube, USA, `GXXE01`), built from the
[Pokémon XD decompilation](https://github.com/imyourhuckleberryponcho/Pokemon-XD-Decomp). Not an emulator: the game's own code, rebuilt for 64-bit Windows,
with Linux and Mac builds for testers.

The goal is a "definitive edition": with the default settings the game plays exactly like the GameCube release
(same timing, same random numbers, same quirks), and every enhancement is an option you turn on yourself.

This repository contains **no game assets, ROMs, ISOs or executables**, and none are compiled into the program.
You need your own legally obtained copy of the game (USA, `GXXE01`); the port reads everything from your disc
image while it runs.

## Status: public beta — version 0.8.17

**Playable from New Game into the story, with known bugs.** It is not finished: expect crashes, stalls and
graphics differences, and keep backups of saves you care about. Downloads are on the [Releases](../../releases)
page, one per system:

| System | State |
|---|---|
| **Windows** 10 / 11 (64-bit) | The main build: what is developed and tested every day. |
| **Linux** (x86_64) | Test build. Players run it on Linux PCs, and it is checked against the Windows build in automatic runs (same random numbers, same saves, same sound). More testers wanted. |
| **Mac** | Test build. Players have run it on Apple M2 Macs (macOS 15 and 27, through Rosetta 2): picture, sound, controllers, settings and saving work. It is an Intel (x86_64) program: Apple-silicon Macs run it through Rosetta 2. The app opens the launcher. More testers wanted. |

**Found a bug, or want to help test?** Join the [Discord](https://discord.gg/XVbDVXH4Pn) — see
*Reporting a bug* below.

## Quick start

1. **You need** your own copy of Pokémon XD: Gale of Darkness (USA, `GXXE01`) as a disc image (`.iso`, `.rvz`, `.gcm`, ...). Windows 10 or 11, 64-bit, a graphics card with Direct3D 12 (Vulkan or Direct3D 11 as fall-backs).
2. **Download** your system's file from the [Releases](../../releases) page and unpack it.
3. **Start** `Pokemon XD Launcher.exe` (Linux: `Pokemon XD Launcher.sh`; Mac: the app). On the launcher's Disc page choose your disc image, then press Play.
4. **Pick how you play** (the launcher asks the first time): **Original** is exactly the GameCube game, **Enhanced** adds the port's improvements (recommended), **Custom** is your own mix.

The download's `Read me.txt` has all of the following, step by step.

## How to...
Everything here is done in the launcher (it opens first) unless it says "in the game". Your own discs are only read, never
changed, and nothing from any disc comes with this program: what you make from them is kept in your data folder
(`%APPDATA%\Pokemon XD`), on your PC.

### Play Pokemon XG (from your own XG disc)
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

### Play in Japanese or another language (Extra assets, Language)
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

### Battle Revolution models and the Gen 4 pack (Extra assets; needs your own Pokemon Battle Revolution disc)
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

### Play online (battles and trades with a friend)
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
  then and send the report (see "When something goes wrong").

### Bring a save in (Save page: Dolphin / GameCube, Japanese, European, GBA, Colosseum)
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

### Randomizer and challenges
- Start a NEW GAME (not in the Original preset). The New Game setup screen opens; there choose Randomizer: Light,
  Classic, Chaos or Custom (every switch its own row: wild Pokemon, trainers, Shadow Pokemon, items, TMs, the starter
  and more). Every randomized game has a code: the same code makes the same game, so you can share it; "Use a friend's
  code" types one in.
- Challenge rules on the same screen: No items in battle, Nuzlocke (a fainted Pokemon is lost to the last PC box, one
  catch per area) and level caps (no experience past the next boss's highest level).
- The choice is kept with the save. The game restarts once by itself to apply it, straight back into your New Game.
  Randomizer and the challenges also work in XG.

### Discord presence
- If the Discord app is running on this PC, the launcher and the game show what you are doing ("In the launcher",
  "Story mode", "In a battle", "Online battle") and for how long, next to your name in Discord. It is on by default,
  talks only to the Discord app on this same PC, and shows no save name, trainer name or place.
- To turn it off: Settings page of the launcher, or SETTINGS in the game, "Discord presence".

### Start options (for other launchers, Steam shortcuts, scripts)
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
Mac: `open -a "Pokemon XD" --args --fullscreen`. More in `docs/COMMAND_LINE.md`.

### Where your data is kept
Saves, settings, mods, logs and bug reports live in one data folder (`%APPDATA%\Pokemon XD`, `~/.local/share/Pokemon XD`,
`~/Library/Application Support/Pokemon XD`).
- The first time the launcher starts it asks once where it should be: your user folder (recommended: it survives deleting or
  updating the game folder) or next to the game (portable: for a USB stick or one folder).
- Launcher, Save page, "Where your data is kept": "Open data folder"; "Move my data..." (user folder <-> portable: it
  copies everything, checks the copy, switches, and puts the old folder in the recycle bin / trash so nothing is lost; the
  launcher then starts again); "Remove all game data..." (asks first, names the folder, offers to export your saves first).

### New in 0.8.17

- Online: the Gen 5-7 Pokemon can be used in online rooms ("Free pick, Gen 1-7", draft and offers from Gen 1-7, teams from a save when the room allows it). Both players need the same Gen 5-7 pack. Players on 0.8.14 to 0.8.16 are refused only in rooms that use them and can still battle you in every other room.
- Online: the Gen 4 pack check now looks at the battle data the game really loaded, so players whose pack came from Battle Revolution and players whose pack came from Ultra Sun / Ultra Moon can meet when the data is the same.
- Gen 4 pack from Ultra Sun / Ultra Moon: 21 moves had the wrong target (Stealth Rock, Trick Room, Roost ...). Fixed, and Feint, Chatter and Metal Burst are flagged as in Platinum. A pack you already made is corrected when the game loads it.
- Gen 4-7 rule sets: older Pokemon now get the abilities they gained in later generations (109 species). Alolan Vulpix and Sandshrew evolve with an Ice Stone (make the Gen 5-7 pack again to get that).
- Gen 5-7 pack (converter 0.2.16, make it again to get this): every form has its own face and PC box picture (the Alolan forms, the East Sea Shellos and Gastrodon, Rotom's forms ...). Aegislash's Blade Forme, Mimikyu's Busted Form, Minior's Core and Zygarde's Complete Forme show their own models in battle. Pansage, Pansear and a few others blink with a properly closed eye.
- Randomizer (code version 16): random TM and tutor moves can also come from the packs, only for Pokemon that learn the move in Sun, Moon or Ultra Sun / Ultra Moon. Codes from before give the same game as before.
- Alola Charm: a Pokemon that has its own Alolan form no longer turns Alolan with it (Kanto Vulpix with a Fire Stone becomes Kanto Ninetales, as in Sun / Moon).
- Pokedex: the Moves page shows the whole move description, and long descriptions of added moves stay inside the box and scroll smoothly. Zoroark shows its Illusion disguise until it breaks.
- XG: tutor moves that are XD TMs (Protect) count for XG tutor compatibility. Gen 4 rules: Crunch and Charge fixed, and the Gen 6 / 7 rules as well.
- New Game: the "Shadow species" row fits on the screen, and there is a new option "one Shadow Pokemon per evolution line".
- The mouse pointer hides after 2 seconds while you play, the screen saver is allowed again after 10 minutes without movement, and the footer buttons look like the GameCube's.
- The launcher's Change looks is greyed out while the game is running (the running game would put the old looks back when it saves). Bug reports now say where the hero was.

### New in 0.8.16

- Linux: the Pokemon model makers (Battle Revolution, Ultra Sun / Ultra Moon, Colosseum) and the HD texture maker were missing from the 0.8.15 Linux download; they are back. Nothing else changes.

### New in 0.8.15

- Android: 0.8.14 closed by itself when you pressed Play on some phones (found on a Snapdragon 8 Gen 2 phone with Android 13: the new crash-report stack walk crashed). Fixed. The Gen 5-7 faces maker on Android, which starts the game in the background and sat at "0 of 420", should work again too. Two more Android fixes: a freeze on some Snapdragon phones with Android 15, and a graphics message on Adreno phones that was misleading.
- Battles with move packs: a move that changes stats (for example Acid Spray) could freeze the battle or show the wrong stat picture. Fixed.
- Graphics: a Pokemon sometimes showed another picture in battle (for example another Pokemon's face or the world map on its body). Fixed.
- Gen 4 rules: Seed Flare lowered the target's accuracy instead of its Sp. Def. Fixed.
- More Shadow Pokemon: the Purified number on the save screen and in the Continue question now counts the extra Shadow Pokemon too.
- HD texture maker: broken upscaled pictures (flat, white or garbled ones) are no longer written, and pictures made earlier are checked again and made again if they are bad.
- Bug reports: when exporting you can leave out the recording of the session (they get very large); a very slow start is no longer called stuck so early.

### New in 0.8.14

- Battles with the Gen 5-7 pack: a move that traps (Infestation, Magma Storm and the like) crashed the game when it hit. Fixed.
- Randomizer: the trainer level option now raises the levels of Shadow Pokemon too (before, trainers' Pokemon were raised but their Shadow Pokemon stayed behind). New randomizer codes use this; codes made earlier give the same game as before.
- Bug reports (F10 and automatic crash reports) now also say what the game is waiting for (which part of the game is stuck, message boxes, the floor's script), so a game that froze can be understood. A small tool, tools/report_symbolize.py, turns the numbers into names.
- Game Boy Advance trade: Pokemon from the Gen 4-7 packs are counted correctly now.
- Pokemon XG with the Gen 4-7 packs: 21 abilities that XG does not have now work as the real ability instead of a stand-in.
- Online: double battle rooms bring your whole team now, not just the first Pokemon. Players on 0.8.13 and 0.8.14 cannot battle each other online: both should update.
- Battle start: a Pokemon without a picture (for example Unown, which the randomizer can put in a trainer's team) no longer freezes the game at the start of the battle.

### New in 0.8.13

- Saves: restoring a save backup is all or nothing now (before, a blocked file could leave the save of the backup with the old extension file and the launcher still said it worked). Every save, setting and mod file is put in place in one step, so a power cut or another program holding a file can no longer leave half a file. If the save's extra data cannot be written, the game says its own "save failed" message instead of saving half.
- Saves: the launcher's save list finds save folders again when its index file is missing ("Save N (found again)"). Game Boy Advance saves whose newest slot is damaged load the older slot, as the GBA games do, and say so.
- Old Intel graphics (HD 4400 and similar, D3D11): flashing or wrong floors in places such as Gateon Port. A fix picks itself on those graphics cards; the log now also records what the driver offers.
- Android: some phones drew no 3D models at all, only 2D and particles. The game now checks the graphics driver at start-up and picks the way that reads right. Android also asks for sustained performance and a refresh rate the game divides evenly, and the game shows up in the phone's game tools.
- Performance mode now draws at the GameCube's own 640x480 instead of a smaller, softer picture (it still leaves out the in-between pictures of frame rate 60).
- Pictures with anti-aliasing on: the save picture in the launcher, the F10 / crash report screenshot on Linux, Android and Mac, and photo mode came out empty when anti-aliasing (MSAA) was on. Fixed.
- Pokemon XG with the Gen 5-7 pack: Tail Slap and Water Shuriken hit 2-5 times again and Gear Grind twice (moves XG took out fell to Tackle).
- Gen 5-7 pack: Play Nice, Baby-Doll Eyes, Tearful Look and Confide play Charm's animation instead of a near invisible one with a harsh noise.
- Pokemon XG tutor list: ABLE / LEARNED labels (decomp update).
- Moves added by a pack that trap (Magma Storm and the like) now say "... was trapped by <move>!" with their own name, not Sand Tomb's text.
- More Shadow Pokemon: the save screen's Shadow number also counts the snagged extra Shadows; new games can use the catch rate and Shadow moves chosen by XD's own rule (text ending :s).
- Evolution: the reveal after the evolution no longer shows a black screen on every evolution (decomp fix; the evolution takes as long as in the original game).
- Pokemon XG Battle CD 48: a crash in that battle is guarded against.
- Small fixes: some texts lost the backslash of a folder name (a folder showed as one word), a music loop longer than 10 minutes could come out empty, and a few more edge cases found in a second review.
- Online: the plain game plays with 0.8.12 (nothing in battles changed). With the Gen 4-7 packs on Pokemon XG, both players should have the same version.

### New in 0.8.12

- Ultra Sun / Ultra Moon models: please press Make once again (Extra assets, Ultra Sun / Ultra Moon, Make). Made again, Ho-Oh and Articuno stand in their places in battle (they were drawn high up in the sky), about 20 other Gen 1-3 Pokemon get their right size, and shiny Gen 4 Pokemon such as Gible, Shinx, Luxray, Lucario and Infernape wear their real shiny colours (their own shiny models). The launcher says so on the pack. The old packs still work meanwhile.
- Prize desk on Mt. Battle: in French, German, Italian and Spanish games the desk now sells the Gen 4 Pokemon's items too (it showed only the game's own goods).
- Prize desk: the goods the Pokemon packs add are on pages with every combination of packs (L / R): GEN 4 TMs, EVOLUTION ITEMS, MEGA STONES, MEMORIES & PLATES. The page names are the window's title, in capitals like the game's own. Page 1 is the game's own list, unchanged.
- Randomizer: randomized TMs now show the new move's description in French, German, Italian and Spanish games too (before, only in English).
- Save editor (launcher): on Pokemon XG saves the abilities are shown by name again (they showed as "Ability #70").
- HD texture packs: some large packs were refused with "doesn't unpack correctly" although they were fine (on PC and Android). Fixed; a zip packed in a way the game can't read now gets a plain message saying so.
- Android: the sound is made in bigger pieces and its thread runs at a higher priority, against crackles in busy places.
- Online: 0.8.12 plays with 0.8.11 (nothing in battles changed).

### New in 0.8.11

- Ultra Sun / Ultra Moon packs: please make them again once (Extra assets, Ultra Sun / Ultra Moon, Make). Made again, Kyogre, Zygarde and Golett / Golurk look right (no more dark bands, white lines or white patches, Kyogre's eyes show), Primal Kyogre has its own colour, and the Gen 5-7 Pokemon can learn the TMs and tutor moves they can learn in Ultra Sun / Ultra Moon (before, most of them could learn only the few they also learn by level up), also on Pokemon XG. The launcher says so on the pack. The old packs still work meanwhile.
- Gen 4 and Gen 5-7 Pokemon: a male Combee no longer evolves into Vespiquen, and Burmy becomes Wormadam or Mothim by its sex; the Pokedex says which sex an evolution needs.
- Pokemon XG with the Gen 5-7 Pokemon: their hidden abilities (Ability Patch) were wrong for many species. Fixed.
- Meowstic: a female Meowstic now has the female look.
- Randomizer and "More Shadow Pokemon": a Shadow Pokemon could have an empty move under a Shadow move, and healing it at a Pokemon Center could leave that Shadow move with 0 PP. New playthroughs fill those moves with moves the Pokemon can learn (codes of older playthroughs work as before).
- Level caps: a new New Game option "Poke Spot Pokemon too": a wild Pokemon at a Poke Spot is never above the level cap.
- Pokedex: a New Game over an old save started with the old playthrough's caught list (and the prize desk sold Mega Stones for Pokemon never owned in the new one). A New Game now starts empty, and lists mixed up this way are put right when you continue.
- Saves: a save that lost its playthrough's setup file ("this save needs its mods") can now rebuild it when you start the game, and a new game whose setup file was not written gets it after all.
- Battle replays: a replay could say DIFFERENT although it played exactly as recorded (a forced switch right before the last Pokemon fainted). Fixed.
- Online rooms: the "Free pick" list showed no Pokemon names. Fixed.
- Launcher: with a controller, "Remove what was made" on the Extra assets page can be reached again in small windows.
- Launcher: a Pokemon XG disc is recognised as XG in every case (it was sometimes taken for the plain game: the plain game's saves and "the disc chosen is Pokemon XD").
- Android: "Add a texture pack (.zip)..." (HD texture packs, also large ones, with progress and Cancel; Remove this pack). Making HD textures needs a PC: the card says so. Picking a disc works in every language of the app.
- Android: the phone's own backup now keeps your saves and settings only (not the packs, caches or logs).
- Online: 0.8.11 plays only with 0.8.11 (on Pokemon XG the hidden ability fix changes battles).

### New in 0.8.10

- Online: battles and trades can now connect "On the same network" (two PCs at home on one Wi-Fi or cable, no internet needed). Choose "Connect: Over the internet / On the same network" with left / right on the first row of the battle or trade page. The games find each other by themselves; if they don't, press Y and type the other PC's address shown on its screen. Your firewall may ask once to let the game use the network.
- Gen 4 rules: Aqua Ring, Healing Wish, Lunar Dance and the Gen 4 berry heals could stop the game when they healed. Fixed.
- Ultra Sun / Ultra Moon models: Metagross had no eyes (the converter slimmed its body over them). The launcher now asks you to make the Ultra Sun / Ultra Moon packs again (Extra assets, all three: models, Gen 4 and Gen 5-7); made again, Metagross has its eyes and the eyes of other models look right. The old packs still work meanwhile.
- Model picks per species (Looks): a pick for a Hoenn Pokemon (Treecko to Deoxys) used the wrong model, for example Groudon showed Lairon. Fixed.
- Launcher: the Extra assets list keeps a usable height in a small window.
- Android: on some phones the launcher showed blocks instead of letters. The launcher now checks its letters before showing them and picks a font size the phone can draw. The first page also has a "Save a report..." button.
- Older Intel graphics on Windows (Direct3D 11): some floors were drawn black or flickering. Textures are now made at full size only on those chips.
- Online over the internet: when two copies on one PC or on one home network cannot connect, the message now says so and points to "On the same network".
- Ability Patch (Gen 5-7 rules): using it from the bag did not work in a game without script mods. Fixed.
- Critical captures (Gen 5-7 rules) now also happen when you snag a Shadow Pokemon: one shake, then the snag.
- Gen 4 rules with a randomized starter that is not an Eevee: the opening's offer now shows all its choices.
- Dragon Ascent's description now fits the move tutor's box, in every language.
- A boss's Shadow Pokemon given its Mega Stone can Mega Evolve (this is now tested).
- Fast-forward: during loads the game's own timers now count game time; the speedrun timer counts game time while fast-forward is held.
- Online: 0.8.10 plays only with 0.8.10 (the Gen 4 heal fix changes battles with the Gen 4 rules).
- Thank you to everyone who sent bug reports and crash reports.

### New in 0.8.9

- Updates: a copy unpacked by hand from the Windows download could not update itself (the launcher offered a new folder, then said "this download is not a whole player folder"). The Windows and Linux downloads are now the whole ready folder: unzip it and open "Pokemon XD Launcher.exe" (Linux: "Pokemon XD Launcher.sh"). Copies of 0.8.7 and 0.8.8 update to 0.8.9 by themselves, in their folder or, for a copy unpacked by hand, in a new folder next to it. Your saves and settings are not kept in the game folder, so they stay where they are.
- Walk key: the walk tilt is now measured against the stick's real reach, so the default 50 % really walks (before, it was almost a run).
- Extra assets: a changed XD disc (Pokemon XG, a randomized or modded copy) is now refused in plain words when a pack is made, instead of "index out of range" or "species table not found"; the launcher uses the plain disc it already knows when there is one.
- Pokemon XG: Robo Groudon, Robo Kyogre and XG's Alolan Ninetales and Marowak keep XG's own models when model packs are on.
- Android: when making the models' pictures crashed on Extra assets, the launcher started the drawing again and again (the screen kept opening and closing); now it stops and says so. A crash of the on-screen notices outside a picture is fixed.
- Online: 0.8.9 plays with 0.8.8 (the battles did not change).
- Thank you to everyone who sent bug reports and crash reports.

### New in 0.8.8

- Fixed: Battle Bingo could crash when the cursor was moved up past the top of the card, and on the PC every Bingo game marked the panel next to the one you won (winning the top-left panel broke the card).
- Battle Revolution and Ultra Sun / Ultra Moon packs: the Pokemon from the packs now learn the right moves from the move tutor (before, Chatot for example was offered Substitute and Dream Eater instead of Mimic, Substitute and Swagger). Packs you already have are put right by the game when it starts; making them again is not needed for this.
- Mega Rayquaza (Gen 5-7 pack, with the Mega Evolution rule): a Rayquaza that knows Dragon Ascent Mega Evolves without a Mega Stone, as in the later games. It learns Dragon Ascent at level 55 and from the move tutor. Make the Gen 5-7 pack again on the Extra assets page to get it.
- Pokemon XG: Pokemon that XG keeps under a second number (Lovrina's Mawile "Kiss", the "Bae" Kirlia and Gardevoir) now count as their species: their Mega Stones work and are sold at the desk, and the Pokedex lists them with their species. A Mega Evolution no longer lowers such a Pokemon's HP.
- Randomizer: when "Eevee family only" gives you Eevee itself as the starter, all eight evolution items are offered again (it was only five).
- Android: "Save a report..." on the launcher's first page puts the logs and settings into one file you can send; the log of a pack making can be saved from the Extra assets page, and the launcher tells you at the next start when a pack making did not finish.
- Online: 0.8.8 plays with 0.8.8 only (the battles changed). Older versions are turned away with a clear message on both sides.
- Thank you to everyone who sent bug reports and crash reports.

### New in 0.8.7

- Pokemon XG: a new choice on the New Game screen, right under "Level caps": "Level cap: lone bosses let go". It comes on with the level caps (recommended; you can switch it off). On XG, Chobin's Robo Groudon is one level 50 Pokemon: without the choice it keeps the cap at 50 until the Cipher Key Lair, although the bosses in between are at most 45; with it the cap falls back to 45. Playthroughs you already have keep the rule they had.
- Pokemon XG with level caps: the first cap is no longer 1 (the kidnapper's level 1 Pokemon counted as a boss).
- Critical captures with the Gen 5, 6 and 7 rule sets: a Poke Ball thrown at a wild Pokemon can be a critical capture (one shake, then caught), more often the more kinds of Pokemon you have caught. Dialga and Palkia are as hard to catch as in the later games under the Gen 7 rules.
- European discs of Pokemon Battle Revolution and Pokemon Colosseum are now accepted on the Extra assets page.
- Fixed: black or flickering ground (for example outside the HQ Lab) on older Intel graphics.
- Fixed: new randomizer playthroughs with "Abilities of every generation" now really get the newer abilities with the Gen 4-7 rules.
- Pokemon XG randomizer: the TMs no longer change after the first time you continue a new playthrough.
- Fixed: TM names showed "???" after using the cheat menu (with the TM move names setting).
- Pokemon XG: the move tutor teaches the randomizer's tutor moves, and the Pokedex lists the right tutor moves.
- Fixed: with fast-forward the hero could walk through walls.
- Gen 4-7 rules: Rayquaza showed the ability Tangled Feet, and Tangled Feet worked like Air Lock (Chatot, Doduo, Dodrio). The trainers now know what Freeze-Dry, Flying Press and Thousand Arrows do.
- Randomizer: a code made before the Gen 5-7 level-up moves existed now uses the playthrough's own level-up moves for the trainers' Pokemon.
- Nuzlocke: a lost Pokemon can no longer be put into the Purify Chamber.
- Android: making the Battle Revolution pack inside the app no longer stops at the very end; the sound breaks less often with Performance mode off.
- Online: 0.8.7 plays with 0.8.7 only (the battles changed). Older versions are turned away with a clear message on both sides.
- Thank you to everyone who sent bug reports and crash reports.

### New in 0.8.6

- Online: rooms with the Gen 5, 6 or 7 rules work now. The game said "a restart is needed" and offered only Back; it now restarts into the room. When a restart alone can't help, the page names what is missing (a mod, the Gen 4 pack, another game version).
- With the Gen 4 rules, Pokemon now learn their Gen 4 level-up moves. With a Battle Revolution disc the lists come from the disc (make the Battle Revolution pack again; the launcher says so), otherwise from built-in lists that are the same.
- Fixed: Gen 5-7 cries (Brionne, Lampent and others) and the Gen 4 cries made from Ultra Sun / Ultra Moon sounded distorted, with noise on the right side. Make the Ultra Sun / Ultra Moon pack again to get the clean cries; the launcher says so.
- Fixed with the same new pack: Freeze-Dry is super effective against Water Pokemon, Flying Press counts as Fighting and Flying, and Thousand Arrows hits Flying Pokemon.
- Ultra Sun / Ultra Moon: digital copies (.cia) made with GodMode9 are now read correctly (they were all turned away as "cut short"), and a .cia that is still encrypted now says so plainly, with the way out (export a decrypted .cia).
- Packs made again are a few percent bigger: they now also keep each Pokemon's walking and running animations, for a later feature.
- Online: 0.8.6 plays with 0.8.6 only. Older versions are turned away with a clear message on both sides.
- Thank you to everyone who sent bug reports and crash reports.

### New in 0.8.5

- Two rare battle crashes on PC are fixed in the game code itself: a trainer's choice of move in some battles (seen in a multi battle where one side was down to its last Pokemon) and a stat-lowering move against a Pokemon that protects itself.
- A Mega Evolved Pokemon stays Mega when it is switched out and back in, as in the Gen 6 and 7 games, and a Mega that levels up in battle keeps its Mega stats.
- Gen 5-7 Pokemon whose shiny look is more than other colours (Emboar, Shiinotic and others) now show their real shiny model. Make the Ultra Sun / Ultra Moon pack again to get them; the launcher says so.
- Fixed: the Mt. Battle prize desk crashed when it was opened a second time, and its Mega Stones page did not show the stones of the Pokemon you own.
- Randomizer: the trainers' levels can now also be raised by +75% or +100%.
- Pokemon XG with the randomizer: random TMs and tutor moves were all status moves. New games now get moves of every kind, and a game already started gets them the next time it is continued (a short note says so; nothing else in the game changes).
- Android: starting a New Game with the Gen 4 or Gen 5-7 packs and newer rules no longer runs out of memory on phones.
- Android: the Gen 5-7 pack can now be made on the phone itself. This is new and slow: on a test device the pictures step alone took about 3 hours (real phones may be faster or slower). "Use a pack from a PC" stays the quick way.
- Android: a disc or dump picked from the Downloads folder opens again, the app now says at the next start how the previous run ended, and vibration on a button press can no longer stop the app.
- Online: 0.8.5 plays with 0.8.5 only. Older versions are turned away with a clear message on both sides.
- Thank you to everyone who sent bug reports and crash reports.

### New in 0.8.4

- Fixed: a crash when opening a Pokemon's summary with a UK, German, French, Italian or Spanish language pack in use (the ribbon page).
- Pokemon XG: Mega Evolution and battle forms work properly in battle now. A battle no longer crashes when a Pokemon is sent out after a Mega Evolution, the moves aimed at a Mega later in the turn are no longer lost, and a trainer no longer sends out the same Pokemon a second time.
- The Gen 5, Gen 6 and Gen 7 rule sets: a new playthrough now learns moves by level as in that generation (Pokemon 1 to 493). Playthroughs started before keep the moves they had. The Ultra Sun / Ultra Moon pack maker offers to make the Gen 5-7 pack again (it then holds the Gen 7 lists); without that the port's own copy of the lists is used.
- The menus and buttons drawn over the game take one drawing step less per picture. This is meant for phones and tablets; on a PC you will not notice a difference.
- Online: 0.8.4 plays with 0.8.4 only. Older versions are turned away with a clear message on both sides.
- Thank you to everyone who sent bug reports and crash reports.

### New in 0.8.3

- Fixed: a crash in battle when a trainer's Shadow Pokemon had more Shadow moves than normal moves (the New Game choice "More Shadow Pokemon").
- Fixed: a stop in battle ("Game data used GameCube address ...") when a move that lowers stats was used on a Pokemon that was protecting itself (Protect, Detect).
- Android (beta): the Battle Revolution, Colosseum, language and Ultra Sun / Ultra Moon makers now work with a disc picked in the phone's file picker (they stopped with "disc image not found").
- The port's own Gen 4 and Gen 5-7 packs no longer open a mods window at every start when some of their pictures are missing; it is one line in the log instead.
- Enhanced: the Mega Evolution light show is now on by default (Original: off, as before).
- Android (beta): "Match the window" draws at twice the GameCube's size at most, which runs smoother on phones; the bigger sizes can still be picked by hand.
- Touch buttons are finished and work on every system, also on PC touch screens (they show once you touch the screen): X and Y sit round A, an option to vibrate on each press (Android), rows on the game's SETTINGS page, the Purify Chamber's L, R and Z in the "few buttons" layout, and a Touch buttons tab on the launcher's Controls page. On Android one back gesture is now one back (the pause list no longer opens and closes at once).
- Online: 0.8.3 plays with 0.8.3 only. Older versions are turned away with a clear message on both sides.
- Thank you to everyone who sent bug reports and crash reports.

### New in 0.8.2

- The Eevee evolution offer shows full-body pictures for Leafeon, Glaceon and Sylveon too (also with only the Ultra Sun / Ultra Moon packs).
- Shiny Gen 4-7 Pokemon now get their own shiny colours from your Ultra Sun / Ultra Moon dump (make your packs again once); Pancham and others have pupils again.
- Android (beta): phones where the game said its memory spot was taken (like the Retroid Pocket 6) now get a second way to start (beta; tell us if it works).
- Fixed: the New Game screen's randomizer count no longer keeps everything it read in memory: it reads each game archive once and gives the memory back (this is what made the Enhanced look run out of memory on some phones). The count still shows as before.
- Online: 0.8.2 plays with 0.8.2 only. Older versions are turned away with a clear message on both sides.

### New in 0.8.1

- Fixed on Windows: "Make models and Gen 4 pack" (and the other Battle Revolution model makers) crashed at once in 0.8.0, because one of the program files in the 0.8.0 download was built damaged. The file is fine now, and the build checks every program file before it is packed. If the converter ever does crash, the launcher now says so in plain words and keeps the log of the failed Make (extra_assets\pbr.log).
- Fixed: closing the game window while a port menu was open (and its menu music playing) ended in a "Stopped (abort)" crash report. It closes cleanly now.
- Fixed: a possible crash in double battles when a Pokemon changes form in battle (could not be reproduced here; the battle picture's list is now kept in order).
- Fixed: CONTINUE with the "New Game setup" screen turned off: a save that has Gen 4 Pokemon, played without the Gen 4 pack, now gets the same clear message as with the screen on, instead of going on.
- Fixed: a CONTINUE that the title menu never saw (the button press arrived a moment too early) is now caught when the first map opens, so the save's rules, timer and challenge settings still get set up.
- PC launcher: Extra assets page, "Export packs for a phone" makes one zip of the packs you built on the PC (Gen 4 / Gen 5-7 pictures and models, HD textures you ticked), ready to import in the Android app.
- Android (beta): a "Getting the graphics ready" page with a progress bar prepares the game's shaders once at the first start, so the first visits to new places stall less (B skips it). Performance mode is on by default on phones (you can turn it off in Settings; the PC is unchanged). The launcher fits a phone better (wrapped preset labels, stacked look-preset buttons with phone wording, an upright mods list, the bug-report hint says where the pause menu button is). Soft reset (B + X + Start) restarts the app cleanly.
- Mac (new, not yet tested on a real Mac): the HD texture maker is in the Mac app now (launcher, Extra assets, Make HD textures), and save states are switched on again. Please report problems.
- Online: 0.8.1 plays with 0.8.1 only. Older versions are turned away with a clear message on both sides.

### New in 0.8.0

- Prize desk and Arceus Plates: the prize desk shows its goods on pages (L / R, or Q / W): page 1 is the game's own goods exactly, then Evolution items, Mega Stones, and Memories & Plates (also on XG). The 17 Arceus Plates are sold there (Gen 4 rules or later; the Pixie Plate with Modern types) for 10,000 coupons each. With the Gen 4 / Gen 5-7 Pokemon on, an Arceus holding a Plate takes the Plate's coloured form (in battle, and in the party, summary and PC outside battle), its type changes with it, Judgment takes the Plate's type, and any holder of a Plate gets +20% power on the Plate's type. The prize desk's list is no longer cut at 60 goods: the last Gen 4 TMs show now.
- More forms from your Ultra Sun / Ultra Moon dump: Deoxys, Wormadam, Giratina Origin, Shaymin Sky, the Therian genies, Kyurem Black / White, Keldeo, Meowstic, Pumpkaboo / Gourgeist sizes, Zygarde 10%, Hoopa Unbound, Oricorio, Lycanroc, Necrozma, Floette Eternal and Magearna, plus look-only sets: Unown (28 letters), Vivillon (20 patterns), Furfrou (10 trims), Pikachu's 7 caps, Burmy cloaks, Shellos / Gastrodon, Deerling / Sawsbuck seasons, Genesect drives, Flabebe / Florges colours and Minior colours. A new setting, Random looks (Enhanced), gives a new Pokemon a random look from its set; it does not touch the game's random numbers. IMPORTANT: your Gen 4-7 packs must be made again (Launcher, Extra assets, Make again; the launcher says "Out of date"). Old packs keep working until then; saves made with the old packs keep their Pokemon. Making them again takes a while (about 20 minutes on a busy PC) and adds about 30 MB.
- The Gen 4 Battle Revolution faces have their own pictures (before, Chimchar, Monferno and Infernape showed Deoxys faces and Piplup showed Bonsly's). Every converted model keeps its full size box, so the PC box previews are complete and centred.
- HD texture maker: a button in the launcher (Extra assets, Other) makes a sharper copy of the game's 3D pictures from your own disc, without playing it. It asks before it downloads the upscaler (Real-ESRGAN, with its licences), works at 2x or 4x, can be stopped and continued, and keeps the original colours. The settings HD textures and HD texture pack switch the pictures live, in the middle of the game, without changing the game's random numbers. Windows and Linux; it is not in the Mac build yet. A whole game at 2x is about 1 GB and about an hour on a busy PC.
- Randomizer (code version 9; old codes make exactly the same game as before): it can change the teams of Mt. Battle and the Orre Colosseum (each with its own switch; every team follows the battles' own rules); you can leave whole generations out; a new row "Abilities of every generation" gives the Gen 4-7 Pokemon other abilities too (Gen 4 abilities only with the Gen 4 rules, Gen 5-7 abilities only with a Gen 5-7 rule set); Battle CDs, Battle Bingo and Quick Battle are never randomized. Every new row is explained on the New Game screen.
- More Shadow Pokemon: Mt. Battle's 100 trainers can have Shadow Pokemon too, counted separately from the story's (each place gets the percentage of its own possible Shadow Pokemon; the New Game screen shows the real number, on the plain disc 100% is 201). A Shadow Pokemon you do not snag in Mt. Battle is still a Shadow Pokemon the next time you fight that trainer; one you snagged shows up as a normal Pokemon.
- Save editor: ability names and a one-line description for every ability (also the Gen 4 and Gen 5-7 ones, with the hidden ability), a Form row (Alolan forms, Rotom's appliances and the other forms of the packs), and Arceus follows its Plate (give it a Plate and its form changes; pick a form and the matching Plate is put in its hand). Make Shadow turns a Pokemon into a Shadow Pokemon, with 256 extra Shadow rows. Anything that changes the game marks the playthrough, as before.
- More PC boxes: up to 32 boxes.
- Stream overlay (off by default): your party as files for an OBS page, in three looks (Battle belt, Showcase, Native XD), with 3D pictures, moving pictures, and launcher buttons (Open overlay folder, How to use it in OBS). A guide is in the download (Stream overlay guide).
- Save states (experimental, off by default, Windows and Linux; the Mac comes later): save the whole game at any moment and put it back, four slots with a picture, place and date (key F1, or SAVE STATES in the field menu). Using it marks the playthrough like a cheat. Not with mods, a speedrun timer or online.
- Fixed: Poke Spots gave only Munchlax; the spot's normal Pokemon never appeared (in every version since 0.3.5, also with the randomizer or the packs). The spot lists are made from the disc at each start, so your save is fixed at once.
- Fixed: a freeze in the Purify Chamber ceremony with the Gen 4 or Gen 5-7 Pokemon (the game's drawing buffer was too small for the bigger models; with such models it is 1 MB now, the plain game is unchanged).
- Fixed: CONTINUE did not switch on the playthrough's rules (Gen 4 Pokemon, Nuzlocke, level cap, and so on) when the New Game setup screen is off (the Original preset, or "New Game setup screen" off in Settings), also after the "Faithful or Enhanced?" question. Now every way into CONTINUE sets them up. Your lists were never emptied, only the rules were not watching in such a session.
- Gen 5-7 models that are flat or long (Stunfisk and the like) are now sized correctly in the game (converter 0.2.7: make your packs again, as said above).
- Fixed on XG: the Gen 4 evolution items (Electirizer, Magmarizer and the like) blocked their own Pokemon's evolution.
- Fixed: the Meganium face in the party list and its small picture in the PC box shown for Plate-form Arceus.
- Online: a guest who is refused by a room now sees why (both versions named; the host's other reasons shown). The challenge check on the New Game screen under Faithful is back.
- The New Game screen and the other switch rows: the right button changes the value too. UP from the top of the field menu goes to SETTINGS (it went to EXIT).
- Mods: a mod can say it needs (or recommends) your own extra assets. Rooms for modders (experimental): your own glTF models as room parts, pieces from other rooms, changing a room of the game, extra entrances, and a plain message at CONTINUE when a save used a changed room. The guides are in docs/modding. No example room yet.
- Android (BETA, testers wanted): Pokemon XD PC now also runs on Android phones, tablets and BlueStacks, as one .apk file (arm64 and x86_64), in the same releases. It has on-screen touch buttons (three layouts you can move and resize), a pause list, a phone launcher with the same settings, saves, mods and updates as the PC. It is a beta: it can still crash, freeze or stutter, and not every phone has been tried. You need your own disc image on the phone, and Android 9 or newer. The app is not in the Play Store (allow "install unknown apps" once). On the phone you can make the packs yourself (Battle Revolution Gen 4, Colosseum, languages, Ultra Sun models and Gen 4; the Gen 5-7 pack still has to be made on a PC). Want to help test? Join the Discord (link at the top of this page), say which phone you have, and send the bug report (pause list, BUG REPORT) when something goes wrong.
- Online: 0.8.0 plays with 0.8.0 only (the battles changed). Older versions are turned away with a clear message on both sides.

### New in 0.7.7

- Gen 5-7 abilities: with a Gen 5, 6 or 7 rule set on, the abilities whose effect is in the game now say what they do in the summary (before, they all said "No effect with the XD rules." although they have worked since 0.7.1). The nine that only matter next to an ally say "Works in double battles only."; the ones that still have no battle code say "Its effect isn't in the game yet."
- Galvanize, Liquid Voice, Aerilate and Refrigerate now change the move's type, for the type chart and for the same-type bonus too.
- Gen 5-7 moves: the moves the Gen 5-7 pack adds are physical or special by their own category when the physical/special split is on (Struggle Bug is special, Flame Charge is physical), also on XG.
- Wonder Guard no longer lets a Shadow move hit through it when the Pokemon holding it is a Shadow Pokemon (a Shadow Shedinja; it only comes up with the randomizer or More Shadow Pokemon).
- Feebas: with a Gen 5, 6 or 7 rule set it evolves into Milotic when it levels up holding a Prism Scale (a new item, sold at the prize desk with those rules; the scale is used up). In the plain game nothing raises its Beauty, so it never evolved.
- Modern types: Fire against Fairy is neutral now (it was resisted).
- Purify Chamber: a crash is fixed.
- A crash on busy scenes with many Ultra Sun / Ultra Moon models (more likely at 4x resolution) is fixed: the game no longer stops when a frame's graphics memory is full.
- Closing the game after using the music at normal speed in fast-forward no longer ends in a "stopped" report.
- The start log has one line for the bigger models of the extra-assets layers instead of one line per model.
- The randomizer is explained on the New Game screen: every option and every choice has a description page (long ones have several pages: turn them with R / L, or X / Y where those are taken). A Randomizer guide button in the launcher (Preset page and Save page) opens "Randomizer guide.txt" from the game folder.
- Sound: the reverb (the echo in caves and rooms) now runs the game's own code instead of a stand-in, so caves and rooms sound a little different from 0.7.6.
- Online: 0.7.7 plays with 0.7.7 only (the battles changed). Older versions are turned away with a clear message on both sides.

### New in 0.7.6

- More Shadow Pokemon is now a percentage: Off, 10%, 25%, 50%, 75% or 100% (it replaces A few / Many / All). It is the share of the Shadow Pokemon that are possible: a story trainer's own Pokemon turns into a Shadow Pokemon (a trainer's Dustox becomes a Shadow Dustox, with the same level, moves and item, and you snag and purify it as usual; no other species is swapped in). No species is a Shadow twice in the whole game: a Pokemon whose species is a Shadow already (the game's own ones included) is skipped and the trainer's next one is used, so 100% is every species the story trainers have that is no Shadow yet. On the USA disc with the original Pokemon: 10% makes 12, 25% makes 29, 50% makes 59, 75% makes 88 and 100% makes 117; with the randomizer the numbers are those of your code's randomized teams. The New Game screen shows the real number for your choice. Each trainer's lead comes first, then the second and third, spread through the story, so a trainer can have several Shadow Pokemon and you can snag more than one in a battle (the Snag Machine needs a turn to recharge). Mt. Battle and the Colosseums never get Shadow Pokemon.
- A game you started with A few, Many or All in 0.7.5 stays exactly as it was (a game started with "All" keeps its 44).
- A save made with a percentage in 0.7.6 can't be opened by 0.7.5 or older: they say so and change nothing on the card. The Shadow Pokemon past the game's own list (more than 44 extra ones: 50% and up) are kept in a small extra file next to the save; it goes with the save when you back it up or move it.
- Not yet for those Shadow Pokemon past the game's own list: trading them (PC trade, GBA trade) and online battles. The game says why and refuses them.
- Pokemon XG: the Gen 4-7 Pokemon now have their own cries (they used the cry of the Pokemon they stand in for).
- The save info no longer lists "Gen 4 rules" next to a Gen 5/6/7 rule set.
- Online battles are unchanged: 0.7.6 plays with 0.7.5.
- Thanks to everyone who asked for this one.

### New in 0.7.5

- Online battles: when your Pokemon fainted in a room, the game sent the fainted Pokemon out again instead of opening the party menu, until the battle broke. The party menu now opens, is drawn, and refuses a fainted Pokemon or one already in battle. (0.5.0 to 0.7.4)
- Online battles: your whole team fights in single rooms (up to six); before, only the first two took part. The bag also opens in rooms, and a drawn battle says it was a draw instead of "the connection was lost".
- Online battles: 0.7.5 only meets 0.7.5 (the battles changed). Older versions are turned away with a clear message on both sides. A room also says which pack differs (Gen 4 or Gen 5-7) when two players' packs don't match.
- Fairy type: with "Modern types" on, the Gen 5-7 Fairy Pokemon and forms (Sylveon, Flabebe, Xerneas, Mega Gardevoir...) are Fairy now; before they kept their old type. Without the rule they keep the old types, as before.
- Poke Spots: Gen 5, Gen 6 and Gen 7 each add five Pokemon a spot (three common, one rare, one starter), and with Gen 7 the Alolan Geodude, Diglett, Sandshrew (Rock), Vulpix, Meowth (Oasis), Rattata and Grimer (Cave). Only the generations your playthrough has; a Pokemon already waiting at a spot stays.
- Poke Spots: with Gen 4 and Gen 5-7 Pokemon on, a warning window at every start ("esabapokemondata ... no #3") is gone, and the chances add up again (the last Gen 5-7 Pokemon of each spot could never appear). No need to make your pack again.
- Alolan Rattata made from your Ultra Sun / Ultra Moon dump was invisible in battle and in the summary; it shows now, with the packs you already have.
- Ultra Sun / Ultra Moon packs (press Make again once; the launcher says "out of date", older packs still work): the Gen 5-7 Pokemon that evolve by a stone, a trade, a held item or a condition (Sachet, Whipped Dream, knowing a move...) evolve the way they should, and the prize desk sells the items they need. Spiritomb's face shows through its shell; Magcargo, Dusknoir, Finneon, Umbreon, Dialga and six more have their right colours; Munchlax gets its own pictures and can be picked as a starter again.
- Playing online with Ultra Sun / Ultra Moon packs: both players make the pack again, a re-made pack doesn't match an older one.
- Double battles with Gen 4-7 moves: moves aim at the right targets (Dark Void puts both foes to sleep, Aura Sphere hits one).
- Pokemon XG: the Gen 4 and Gen 5-7 Pokemon show their own faces and PC box pictures (Gothita had Mew's face).
- The opening's Eevee offer: a picture that came out wrong on your PC (a white box) is drawn again, or the Pokemon's face is shown.
- Controllers: the launcher shows every controller the PC sees, and "Set it up..." makes a button list for one the program doesn't know yet (you press each button once).
- Making the pack no longer says "64 Pokedex pictures are missing" every time (those were empty rows, not Pokemon).
- Bug reports (F10) also list the textures in use, to find missing or white pictures.
- Thanks to everyone who tested and reported bugs.

### New in 0.7.4

- Two copies on one save: starting a second game on a save that is already open now says which save, folder and program holds it, and offers "Try again", "End the other copy", "Play without the card" or "Quit". A copy that is refused no longer blocks the first one, and a restart that hangs is ended by itself after a minute.
- Long Pokemon names: Gen 5-7 names of 11-12 letters (Fletchinder...) show whole in battle, the party list and the summary, not cut at 10 letters.
- The little pop-up at the left edge (new mail, info, a Pokemon ready to purify) no longer shows the Purify Poke Ball on top of the mail picture.
- The loudest Gen 4 and Gen 5-7 cries from your Ultra Sun / Ultra Moon dump (Dialga, Giratina...) are brought down to about the game's own volume. In Enhanced the sound output also has a soft limiter for the loudest peaks (off in Original and Faithful). Packs made before this say "out of date, make again": press Make once on the Ultra Sun / Ultra Moon card.
- PC box and party pictures of the Gen 4 and Gen 5-7 Pokemon made from your Ultra Sun / Ultra Moon dump are drawn from their own models, so Dialga no longer shows Raikou's picture (same "make again" for older packs).
- Ultra Sun / Ultra Moon eyes: the eyes of Zoroark, Zorua, Shuppet and others are drawn properly (same "make again").
- Playing online with Ultra Sun / Ultra Moon packs: both players press Make again, a re-made pack doesn't match an older one.
- GameCube controller adapter: when it is not found, the launcher and the game's log now say why (in use by another program, a wrong driver, not listed by Windows, the library missing), the launcher tries again while the Controls page is open and lets go of the adapter while the game runs.
- Save editor: every nature shows its name and what it raises and lowers ("Adamant (+Attack, -Sp. Atk)"), also in playthroughs with mods, the randomizer or Gen 4 / Gen 5-7 rules. "Add" finds its template Pokemon in your party and PC boxes and accepts a purified former Shadow Pokemon.
- The Custom randomizer starts with "Trainers: moves = natural (by level)".
- Pokemon XG: the Gen 4 pack's unused shop rows are no longer added to XG's shops, and the randomizer gives XG's first Shadow Pokemon the moves of their real level. Randomizer codes for Pokemon XD make the same game as before.
- With the Gen 4 / Gen 5-7 Pokemon on: Pokemon XG's prize desk now also sells the Gen 4 evolution items (with the Gen 4 Pokemon) and, with the Gen 5-7 Pokemon and the Mega Evolution rule on, the Alola Charm and the Mega Stones of Pokemon you have caught. The opening's Eevee offer on XG gets Leafeon (Leaf Stone) and Glaceon (Ice Stone) as on XD, and with the Gen 5-7 Pokemon, on XD and XG, Sylveon (Eevee + Shiny Stone).
- Frame rate above 60: the in-between pictures stop when their time is used up and follow what the sound card has queued, so a slow PC should crackle less.
- The sound chip's busiest loops run as hand-written code (about 1.4 times faster, sound unchanged to the last bit).
- The graphics-command reading skips re-checking texture memory that nothing wrote to.
- The Linux download is less than a third of its old size (debug information and the old converter are taken out; crash reports still name the functions).
- The Ultra Sun / Ultra Moon converter in the download is now only the fast one; the old slow Python one is no longer included.
- Developer menu: "give <species> <level> shiny" and "giveshadow" for testing.
- Thanks to everyone who tested and reported bugs.


### New in 0.7.3

- Save editor (launcher: Save, open a save, Edit save...): change your Pokemon (species, level, moves, IVs, EVs, item, nature...), your trainer (name, money, Coupons, play time) and your bag; also Japanese saves. Nothing is written until you press "Save changes", and the save as it was goes into the save backups first. A change that alters the game marks the playthrough as "cheats used" (no competitive online rooms, no valid speedrun); nicknames, names and moving Pokemon around do not. A Pokemon traded from a "cheats used" save says so first.
- Choose your starter (New Game screen, Enhanced): pick any Pokemon your playthrough has instead of Eevee, and with "Two starters" a second one. A page with search and a jump per generation opens after the name entry. A chosen starter marks the playthrough as "cheats used".
- Gen 4 Pokemon made from an Ultra Sun / Ultra Moon dump get their own faces and cries (Leafeon no longer shows Umbreon's face, Cranidos no longer cries like Wartortle). The launcher says "out of date, make again": press Make once on the Ultra Sun / Ultra Moon card (about 10 minutes).
- Abilities and moves: Illusion, Delta Stream's strong winds, Sky Drop (with its rules: it fails on Flying types, Pokemon of 200 kg or more and behind a Substitute), Phantom Force / Shadow Force can't be hit while gone, a wild Pokemon with Wimp Out or Emergency Exit runs away, and Imposter shows the copied Pokemon.
- New setting "Controller in the background": a controller keeps working while the game window is not in front (off by default; controllers only, never the keyboard).
- Smoother sound above 60 frames a second on slower PCs.
- Linux: the GameCube controller adapter library comes with the download.


### New in 0.7.2

- Fixed: the game stopped when entering Kaminko's House (and could stop in other busy scenes). It hit every 0.7.1 player, with or without extra models.
- Fixed: a missing name no longer crashes shops, item use, evolution or battle messages; it shows "????" instead.
- Fixed: "can't load or save" after making the Battle Revolution models in a playthrough with Gen 5-7 Pokemon (the save check no longer looks at picture numbers; nothing in the save had changed).
- Fixed: bug reports no longer contain the Windows user name (also with a portable game folder, or a disc on OneDrive, the Desktop or Downloads).
- Fixed: "????" items with the randomizer on Pokemon XG. New randomizer codes only give real items on XD too; old codes still give exactly the same game.
- Fixed: making the Ultra Sun / Ultra Moon pack works again with an XD disc in .rvz, .gcz, .wia or .ciso format.
- Fixed: making the Gen 5-7 pack no longer fails as a whole when some Pokedex pictures can't be drawn (they show "?" and are counted; making the pack again fills them in).
- Fixed (Linux): the language pack, Gen 5-7 pack and other helpers no longer fail with "exit code 127".
- Fixed: updating from a very deep folder on Windows; a Colosseum save import or GBA trade no longer loses Strategy Memo entries.


### New in 0.7.1

- Runs better on weaker PCs: threads that only wait now sleep, the sound held back after a stutter shrinks back sooner (so sound stays in step with the picture), less work in the graphics translation and the cutscene video, and the sound chip about 20 percent faster (the sound is bit for bit the same). The log says at start-up whether this PC's graphics were prepared by the launcher.
- Fewer freezes in the first battles: the launcher prepares the graphics the Battle Revolution models need too.
- Hidden abilities in the Gen 5, 6 and 7 rule sets: a wild Pokemon at a Poke Spot has it 1 time in 20, and the Ability Patch from the Mt. Battle prize desk gives any Pokemon its hidden ability.
- More abilities: Unnerve, Cursed Body, Harvest, Cheek Pouch, Imposter, Infiltrator (also past a Substitute), Corrosion, Dancer, Wimp Out and Emergency Exit (your own side), Power Construct, RKS System (17 Memories at the prize desk). Two-turn and trapping moves: Freeze Shock, Ice Burn, Geomancy, Phantom Force, Shell Trap, Beak Blast, Thousand Waves, Spirit Shackle, Anchor Shot. Not yet: Illusion, Sky Drop, Delta Stream's weather.
- Gen 5-7 Pokemon also work on Pokemon XG.
- A cheat menu (Enhanced): switch on "Enable cheats" in SETTINGS, then F5 (or hold L + R and press START) opens it: catching, EXP multiplier, money, items, Rare Candies, shiny chance, perfect IVs / EVs, no damage, win battles, instant purification. A save that used cheats is marked; it can't join competitive online rooms.
- The Ultra Sun / Ultra Moon converter is now built into the program: about 3 times faster and uses far less memory.
- A decrypted digital copy (.cia) of Ultra Sun / Ultra Moon works like a cartridge dump.
- Nintendo's GameCube controller adapter is found (Windows needs the same driver Dolphin uses).
- Mods can add up to 4096 new Pokemon, moves and items each (was 1024).
- Fixed: a crash at New Game when both the Battle Revolution and the Ultra Sun / Ultra Moon models were made; new Pokemon showing blank (no name) with Gen 5-7 and the Fairy type both on; Gen 4 Pokemon missing their Ultra Sun / Ultra Moon models and a very long "check your mods" box; endless restarts when a New Game's Pokemon could not be loaded (XG); a plainer message when an antivirus removed the game's program; Pokedex pictures no longer caught mid-blink.


### New in 0.7.0

The big one. Parts marked "needs" use a disc or dump you made yourself; nothing from them is included.

- **Gen 5, 6 and 7 Pokémon** (314, Victini to Zeraora): species, 261 new moves, about 110 new abilities, cries, models and round face pictures, made from your own Pokémon Ultra Sun / Ultra Moon (3DS) dump (needs). Alolan forms, **Mega Evolution** (a Z-button row in the move menu; Mega Stones at the Poké Coupon desk) and Primal Groudon / Kyogre. Battle forms change in battle (Aegislash, Mimikyu, Wishiwashi, Minior, Darmanitan, Meloetta, Greninja). Not complete: some new abilities and moves say "no effect in this game yet", and Z-moves only do damage.
- **Ultra Sun / Ultra Moon models** for the Gen 1-4 Pokémon too, and the **Gen 4 Pokémon can be made from that dump alone** (no Battle Revolution disc needed). Gen 4 moves, abilities and items now show in French, German, Italian, Spanish and Japanese.
- **Rule sets**: XD, Gen 4, Gen 5, Gen 6 and Gen 7, the Pokémon generations you want, and **Looks** (which model source to show, in your order, with a pick per Pokémon), on the New Game screen and in online rooms (Enhanced).
- **Pokédex** (Enhanced): the PDA's Strategy Memo opens a Pokédex for all 807 Pokémon, with details, stats, moves, evolutions, where to find each one and Ultra Sun / Moon entry texts (needs the dump). Original keeps the game's own Memo.
- **Native-looking menus**: SETTINGS in the field menu and the title, the EXTRAS box, the New Game window and the MODS page are drawn in the game's own style.
- **Battle replays**: keep your battles, play them back with pause, speed control, a replay bar and a free camera. Online battles save a file on both PCs.
- **Online formats**: Sleep clause, team preview, a battle clock and plain refusal screens. 0.6.1 players can still join a classic room.
- **More Shadow Pokémon** (New Game option, Enhanced): Off / 10% / 25% / 50% / 75% / 100% of the possible Shadow Pokemon: the story trainers' own Pokemon become Shadow Pokemon.
- **Modding** is much bigger (battle effects, sounds, textures, scripts in Luau, stories, bigger lists, a check-and-pack page, "Reload mods" without restarting). The [Modding Guide](docs/modding/README.md) and a [guide for AI helpers](docs/modding-ai/README.md) are in this repository.
- **Speed and looks**: cheaper graphics work, lighter fast-forward (music can stay at normal speed), frame rates above 60, optional FXAA / MSAA / texture filtering (off by default).
- Start options and a clear choice of where your data is kept; Japanese text for the port's own screens (machine-made).
- Fixed: the thin grey line down the battle menu in widescreen; a rare crash while taking a save picture; the icon maker no longer stops on a model that loads late.

### New in 0.6.1

- **Gen 4 Pokemon and Gen 4 rules are two separate choices.** You can use the Gen 4 Pokemon without the Gen 4 rules, and with the rules off the Gen 3 abilities work as before. Gen 4 Pokemon also work in Pokémon XG.
- **Performance option** (Settings) and smoother play on weak PCs: the sound chip now runs on its own thread.
- Fixed: Magmortar's colours (re-make the Battle Revolution models in the launcher: Extra assets says "Out of date: make again"); Deoxys invisible with the Spanish language pack (re-make the language pack).

### New in 0.6.0

- **Pokémon XG** (the fan romhack) can be played from your own XG disc, with the randomizer, the challenges and online XG-to-XG battles and trades.
- **Japanese language pack**: build it from your own Japanese disc (Extra assets in the launcher) and play the game in Japanese.
- **Japanese and European save import**: saves from Dolphin or a GameCube memory card can be brought in.
- **Discord presence** shows what you are playing and for how long (a setting, on by default).
- The port's own code is now under the **MIT license** (earlier releases stay CC0).
- Fixed: online double battles (the host can choose moves for both Pokémon again); Japanese name entry (the name shows once, on its boxes); Pokémon XG (trainers judge benched Pokémon as XG does on Dolphin, and a Pokémon with Download no longer freezes the game); the weather tint in widescreen; a black first picture after pausing.

New in 0.5.6: no more game closing by itself at the start of some randomizer battles (a trainer's Pokémon that knew Conversion); the title screen now appears with a language pack and the Gen 4 rules together (and the loading screen says so if a title ever fails to appear); no more black ground with Resolution set to Match the window when the window's height isn't a multiple of 5; and the lightning at Kaminko's house is fixed.

New in 0.5.5: the Mac launcher no longer closes right after opening when you have a save (and keeps a log file); the Strategy Memo's cry screen shows the right waveform for every Pokémon; and the Mac first-run report no longer reports false problems when Apple's developer tools are not set up. Mac players: approve the new version once in System Settings > Privacy & Security > Open Anyway.

New in 0.5.4: Linux and Mac no longer crash when a Pokémon levels up and learns a move while it already knows four; the loading screen can no longer stay stuck after a restart (the title menu is pressed again, and handed to you with a note if the game still does not start); and folder names with accents no longer break the language pack or starting the game (Windows 10 1903 or newer).

New in 0.5.3: online battles no longer drift apart after the first turn (both PCs now agree on the arena and the random
numbers first), rooms with one Pokémon per side fight singles, the joiner's battle menus are no longer piled up with the
widescreen edge menus on, and saves made with the randomizer or the Gen 4 rules can host a room. A loading screen with music now
covers the lobby's automatic menu presses. Preparing the game for your PC now runs hidden in the background, explains itself,
is safe to interrupt and lets you press Play meanwhile. The updater now handles flat folders (it sets up a proper one beside it) and hints when the game sits in OneDrive.

New in 0.5.2: making an online room with the Gen 4 rules now offers to restart into the room (0.5.1 refused), and
on newer Linux versions the game no longer stops at about every second start with "Could not place the game's memory".

New in 0.5.1: a fix for the quick black flashes some players saw every second or two while playing 0.5.0.

New in 0.5.0:

- **Online friend battles** in VS MODE: one of you makes a room, the other types its code. Both PCs run the battle and
  only the button presses travel, encrypted, straight between the two PCs (no server of ours). Teams: a preset, your own
  save's party or PC boxes, or any Pokémon you pick; the host chooses the rules (Classic / Gen 4 / modern types), Shadow
  Pokémon on or off and the levels. If your router doesn't let the two PCs connect, the game says so.
- **Online trading with friends**, at the Pokémon Center PC in the story and from ONLINE on the title screen. Every
  Pokémon is checked; both say Yes before anything changes. Trade evolutions happen in the game's own scene.
- **Modern types** (New Game option: the Fairy type and the later type chart), **randomized starter**, **other languages**
  (German, French, Italian and Spanish from your own PAL disc; the port's own translations are machine-made,
  corrections welcome), **HD texture packs**, a **speedrun timer** with skip-the-logos and play statistics (caught /
  snagged / purified counts and steps are not done yet).
- Launcher: **save import** (Dolphin / GameCube, Game Boy Advance trade, Colosseum) and every page works with a controller.
- The port's screens look like the game's, with a loading screen; New Game and the save picker restart straight into the
  playthrough; the physical/special split is chosen per playthrough; the in-game SETTINGS page has a 60 fps row.
- Fixed: the Eevee-offer crash with Leaf / Ice Stone (Gen 4), the widescreen battle menu, black launcher pictures, menus
  too fast on high-refresh monitors; B backs out of the New Game setup.

Older versions (0.4.2 and before): the full history is on the [releases page](https://github.com/imyourhuckleberryponcho/Pokemon-XD-PC-Port/releases).

What works today:

- Boot, title screen, New Game, the opening cutscene, the tutorial battle and Krane's lab, with music and sound
- Walking around, doors, talking to people, story cutscenes, trainer battles
- Saving and loading on the memory card (see *Saves* below), including continuing from an existing save; saves
  written by the port load in Dolphin and on a GameCube, and the other way round
- VS mode (Quick Battle)
- 268 of the game's 283 maps load and run when entered directly; the rest are developer test maps and menus
- Story checkpoints across the whole game (one per developer story point) load and run from a save, and every
  battle in the game is being run automatically to find what still breaks
- Loading times follow the GameCube's disc drive
- A settings screen inside the game (in the game's own menu style), fast-forward, text speed, separate volumes for
  music, effects and cries, PC button pictures, photo mode, automatic save backups, bug reports with F10

Known differences and open problems (being worked on):

- Timing is a few video frames off the GameCube in some loads and scene starts (the real console spends extra
  frames on heavy work such as building a scene). Not visible in normal play, but it matters for speedruns and for
  random numbers; modelling it exactly is in progress and will only be switched on once it is proven against Dolphin.
- Some later story scenes are still untested in real play; a crash or stall there is likely.
- Graphics are close to the original but not yet identical in every scene.

### How it is checked

Every change is tested against recordings of real play that are replayed in the port and checked frame by frame;
battles and graphics are also compared value by value against the Dolphin emulator. Game code is fixed in the
decompilation, so the port and the decompilation improve together.

## Playing

1. Build it (below), or use a build someone gives you. A finished build is one folder, `Pokemon XD PC`:

   ```
   Pokemon XD PC\
     Pokemon XD Launcher.exe    <- start here
     Read me.txt
     game\             the launcher, the game and their libraries (keep them together)
   ```

2. Double-click `Pokemon XD Launcher.exe`. The launcher opens: choose the disc, a preset, settings, controls and mods, then
   press Play. Its Disc page can also make a Start menu or desktop shortcut. (`game\xd.exe` can be run directly
   too.) The first time, a window asks
   for your disc image (Pokemon XD, USA: `.iso`, `.gcm`, `.rvz`, `.wia`, `.gcz` or `.ciso`); after it has been
   checked, later starts use it again without asking. You can also drag the disc image onto `xd.exe`, or run
   `xd.exe "<path to your disc image>"`.

All of your files (settings, saves, bug reports, recordings, mods) are in one folder, `%APPDATA%\Pokemon XD`.
**Portable copy:** put a file `data_location.json` containing `{"version": 1, "mode": "portable"}` next to
`xd.exe`, and everything is kept in a `portable` folder next to it instead (for a USB stick or a self-contained
copy). Only the graphics card's shader cache stays in `%APPDATA%\Pokemon XD`.

**Controls:** a GameCube-style controller (any controller SDL supports) or the keyboard. Default keys:
arrows = main stick, `X` = A, `Z` = B, `C` = X, `S` = Y, `D` = Z, `Q`/`W` = L/R, `Enter` = Start. Keys and controller
buttons can be changed on the launcher's Controls page.

### Reporting a bug

1. **Press F10 when something goes wrong.** That saves a bug report in `%APPDATA%\Pokemon XD\reports` with a
   screenshot, the controller input that led there (it can be replayed, which is how bugs get found), the log and
   your settings. If the game crashes or gets stuck, a report is written automatically. F11 adds a marker to the
   input recording ("the bug is at my second marker"). F12 takes a screenshot.
2. **Open the launcher's Reports page and press Export.** It makes one zip of the report; your Windows user name
   is hidden in it. Nothing is ever sent by the program itself: you decide what leaves your PC.
3. **Post the zip in the [Discord](https://discord.gg/XVbDVXH4Pn)** with a sentence on what you saw and what you
   expected. (No Discord? Open an issue on this repository and attach the zip.)

Please do not post screenshots, videos or files of the game itself in issues on this repository.

### Mac: what to expect

The Mac build is a test build. Two players ran 0.3.5 on Apple M2 Macs and it played (picture, sound, controllers,
settings, saving) until it stopped after a few minutes; 0.3.6 fixes that stop, and the fix has been built and
started on a rented Mac machine but not yet played. If you have a Mac and your own disc image: thank you, and
please tell us how far you get.

- The app is not signed by Apple. macOS will refuse to open it at first: right-click the app and choose Open, or
  allow it under System Settings > Privacy & Security. The `Read me (Mac).txt` in the download has the steps.
- It needs macOS 13.3 or newer. Apple-silicon Macs need Rosetta 2 (macOS offers to install it).
- The game keeps some memory addresses in the GameCube's small format. On the Mac the program now hands out its own
  memory from low addresses for that, and the automatic runs show it working, but only a real playthrough can prove
  it everywhere. If the game ever stops with a message about an "address above 4 GB", please report it.
- If A and B (confirm and cancel) seem the wrong way round on your
  controller, the line `gamepad1.layout = label` (or `= position`) in `settings.ini` in
  `~/Library/Application Support/Pokemon XD` changes whether the buttons follow their printed letters or their
  place on the controller. Please tell us which controller it was.
- The download contains a script that writes a first-run report (no game data in it). Sending that file back,
  whatever happens, is the single most useful thing a Mac tester can do.

### Saves

Saves stay in the GameCube's own format, one `.gci` file per save, in `%APPDATA%\Pokemon XD\USA\Card A` (your first save) —
the same layout as Dolphin's "GCI folder" memory cards, so saves can be copied between Dolphin and the port. The launcher's
Save page keeps several saves side by side (every save after the first is in `%APPDATA%\Pokemon XD\saves\<id>`), makes
automatic backups (the newest 10, in a `save_backups` folder beside each save) and imports saves from Dolphin or a GameCube
card (USA, European and Japanese), trades with Game Boy Advance saves and copies Pokémon over from a Colosseum save.
Pokémon XG keeps its own saves (`%APPDATA%\Pokemon XD\xg`).
Tools you can build: `xd_save_dump` (show what is in a save), `xd_save_convert` (GameCube/PC byte order) and
`xd_gba_trade` (trade with Game Boy Advance Pokémon saves the way the GameCube link cable does).

### Icon and launcher background

The program ships with its own original icon. After your disc has been checked, the launcher can use art from
**your own disc** instead: the game's logo (the default), its banner, Pokémon and trainer pictures, or 3D renders of
Shadow Lugia, Eevee and the hero that the game draws once in the background (about a minute, the first time). The
launcher background works the same way: a rendered scene, the map of Orre or the menus' pattern. All of it is made
on your PC from your disc and kept in `%APPDATA%\Pokemon XD\icons` and `backgrounds`; none of it is part of this
repository or of a build.

### Settings and the launcher

The easiest way is the launcher (`xd_launcher.exe`): pick the disc, choose a preset (**Original**, the GameCube game
exactly; **Enhanced**, the recommended improvements; or **Custom**), change single settings (anything that differs
from the GameCube is marked), set up the controls, turn mods on or off and see what is on your save. Everything is
stored in `%APPDATA%\Pokemon XD\settings.ini`; `xd_settings list` shows every setting with its meaning.
The **Original** preset is the default and behaves like the GameCube; enhancements are off unless you turn them
on. Available now: **higher internal resolution**; **widescreen** (16:9,
16:10, 21:9 or the window's shape: a wider 3D view, with menus and battle boxes at the screen's sides); **frame
rate 60**; **frame pacing** for monitors that aren't 60 Hz; full screen; fast-forward, text speed and fast battle
animations; separate volumes; photo mode. A few options are marked "doesn't work yet" (anti-aliasing, texture filtering, original fog and glow, battle speed, run button, fix original bugs, purification speed): they are planned and do nothing so far. The same settings
can be changed inside the game: SETTINGS below EXIT in the field menu, or left of OPTIONS on the title screen
(the game is paused completely while that page is open). **Discord presence**: if the Discord app is running on
the same PC, the launcher and the game show "In the launcher" / "Story mode" / "In a battle" / "Online battle" and the
elapsed time in your Discord status. It talks only to the Discord app on your own PC through its local connection
(a named pipe on Windows, a socket on Linux and Mac): nothing is sent over the internet by the port, and no save
name, trainer name or place is included. It is on by default, is a preference (not part of the presets, so also on in
Original, where it never touches the game) and is never active in test runs; "Discord presence" in the launcher's
Settings or the in-game SETTINGS turns it off (docs/PRESENCE.md).

## Building

### Requirements

- Windows 10 or 11, 64-bit
- Visual Studio 2022 with the "Desktop development with C++" workload (its bundled CMake and Ninja are used)
- Python 3.9+ with libclang (`python -m pip install libclang`; the build reads the game's data tables' layout
  with it, so that no game data is compiled into the program)
- Git

### Steps

1. Clone this repository with its submodules, and the decompilation next to it:

   ```
   git clone --recursive <this repository> Pokemon-XD-Port
   git clone --recursive https://github.com/imyourhuckleberryponcho/Pokemon-XD-Decomp Pokemon-XD-Decomp
   ```

2. Take a snapshot of the decompilation's source for the port to build from:

   ```
   cd Pokemon-XD-Port
   python tools/sync_decomp.py
   ```

   (If the decompilation is somewhere else, add `--decomp <folder>`.)

3. Build:

   ```
   build.bat release
   ```

   (This builds the game, the launcher and the save tools.)

4. Make the player's folder:

   ```
   python tools/package_release.py
   ```

   This writes `dist\Pokemon XD PC\` (see *Playing*): `Pokemon XD Launcher.exe` at the top, everything else in `game\`,
   with no test tools or debug files. Or run the build directly:

   ```
   build\release\bin\xd_launcher.exe
   build\release\bin\xd.exe "<path to your Pokemon XD (USA) .iso>"
   ```

## Repository layout

| Path | Contents |
|---|---|
| `platform/` | Replacements for the GameCube hardware: graphics, audio (the real DSP code is run), input, files, memory card, threads and timing |
| `engine/` | Code shared by the game and the tools: settings, controls, save formats, mods, GBA trading, task switching |
| `games/xd/` | Pokémon XD specific glue: build list, data conversion, start-up, bug reports, save and trade tools |
| `launcher/` | The launcher: disc, presets, settings, controls, mods, save info |
| `third_party/` | [Aurora](https://github.com/encounter/aurora) (GameCube graphics on modern GPUs) with the port's patches, [Borealis](https://github.com/encounter/borealis) (data folder, file window), SDL |
| `tools/` | Snapshot, build-list and release-folder scripts |

## Roadmap

1. **It boots on PC** — done.
2. **Plays all the way through** — in progress: the full story, then a whole playthrough that matches the GameCube
   frame by frame. Version 1.0 when that holds.
3. Definitive basics — done: widescreen, higher resolution, frame rate 60, frame pacing, controller options and a
   settings screen inside the game.
4. Launcher — done; save tools and mods — partly done.
5. Randomizer and challenge runs (Nuzlocke, level caps, no items) — first versions done in 0.3.0.
6. Linux and Mac builds, several saves with a save manager — first versions in 0.3.5 (Linux and Mac need testers).
   **Next:** GameCube-exact timing switched on once proven, slow-PC work, more randomizer and challenge options.
7. Pokémon Colosseum, on the same base.

## Thanks

- **Count-Sheep** for the data folder, portable mode and disc picker, and for ideas on testing and validation.
- **encounter** for [Aurora](https://github.com/encounter/aurora), [Borealis](https://github.com/encounter/borealis)
  and [nod](https://github.com/encounter/nod) (reading GameCube disc images, including compressed ones).
- The [Dolphin](https://dolphin-emu.org) emulator, which this port is compared against to stay faithful.

## Other ways to install

The game is also listed on [RecompLauncher](https://recomplauncher.com/game/pokemon-xd-pc-port), which can install and update it from these releases. It opens this project's own launcher, as the downloads above do.

## About the original game

Pokémon XD: Gale of Darkness was developed by Genius Sonority and published by Nintendo and The Pokémon
Company (2005). Pokémon is a trademark of Nintendo, Creatures Inc. and GAME FREAK inc.

## Legal

This project is not affiliated with or endorsed by Nintendo, The Pokémon Company, Genius Sonority, Creatures
or GAME FREAK. It contains no copyrighted game data. The port's own code is released under the MIT license (see `LICENSE`; releases before 0.6.0 stay CC0); the decomp code it
builds on is CC0, and the third-party libraries in `third_party/` keep their own licenses.
