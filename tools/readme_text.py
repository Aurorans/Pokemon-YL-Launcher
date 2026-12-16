r"""The player's Read me texts that are the same on Windows, Linux and Mac (every feature reads the
same on all three). One place, so the three Read mes cannot drift apart:

    tools/package_release.py   the Windows "Read me.txt"
    tools/package_linux.py     the Linux "Read me.txt"
    games/xd/mac/Read me (Mac).txt   the Mac one (a plain file the Mac packager copies: its shared part is made here;
                                     refresh it with:  python tools/readme_text.py --write-mac )

Only plain ASCII, written for players. A new feature = add its "How to" here and a line under "New in"; nothing in
this file may point at documents that are not published.
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MAC_README = os.path.join(ROOT, 'games', 'xd', 'mac', 'Read me (Mac).txt')
RELEASES_URL = 'https://github.com/imyourhuckleberryponcho/Pokemon-XD-PC-Port/releases'
DISCORD_URL = 'https://discord.gg/XVbDVXH4Pn'


SYSTEMS = {
    'windows': {'data': '%APPDATA%\\Pokemon XD', 'sep': '\\', 'launcher': '"Pokemon XD Launcher.exe"',
                'example': '"Pokemon XD Launcher.exe" --no-launcher --fullscreen --preset enhanced',
                'portable': 'the folder "portable" next to "Pokemon XD Launcher.exe"', 'bin': 'the recycle bin'},
    'linux': {'data': '~/.local/share/Pokemon XD', 'sep': '/', 'launcher': '"Pokemon XD Launcher.sh"',
              'example': './"Pokemon XD Launcher.sh" --no-launcher --fullscreen --preset enhanced',
              'portable': 'the folder "portable" next to "Pokemon XD Launcher.sh"', 'bin': 'your desktop trash'},
    'mac': {'data': '~/Library/Application Support/Pokemon XD', 'sep': '/', 'launcher': 'the app',
            'example': 'open -a "Pokemon XD" --args --fullscreen   (in Terminal; --no-launcher works the same way, or run '
                       '"Pokemon XD.app/Contents/MacOS/xd_launcher" --no-launcher directly)',
            'portable': 'the folder "portable" next to the app, which needs the app to sit in a folder you can write to',
            'bin': 'the Trash'},
}


def paths(system):
    s = SYSTEMS[system]
    d, sep = s['data'], s['sep']
    return {
        'data': d,
        'card': d + sep + 'USA' + sep + 'Card A',
        'backups': d + sep + 'save_backups',
        'saves': d + sep + 'saves',
        'xg': d + sep + 'xg',
    }


def presets():
    return """The presets (launcher, Preset page)
------------------------------------
- Original: exactly the GameCube game: same speed, same rules, same random numbers. Nothing is changed; the
  extras below that change the game (randomizer, challenge rules, Gen 4, speed-ups, widescreen...) are off.
- Enhanced (recommended for most players): the GameCube game plus the port's improvements: a sharper picture
  that fills your window, widescreen, shorter waits, a fast-forward key. The New Game setup screen then lets
  you choose a randomizer, challenge rules, Gen 4 Pokemon and rules and more for each new save. The game's own
  rules stay as they were until you choose otherwise.
- Custom: your own mix; changing a game setting in Original or Enhanced switches to it.
The launcher asks which one you want the first time it starts; you can change it any time on the Preset
page. Online battles and trades, Discord, controls, volumes and full screen work in every preset.
"""


def howto(system):
    p = paths(system)
    s = SYSTEMS[system]
    return f"""How to...
=========
Everything here is done in the launcher (it opens first) unless it says "in the game". Your own discs are only read, never
changed, and nothing from any disc comes with this program: what you make from them is kept in your data folder
({p['data']}), on your PC.

Play Pokemon XG (from your own XG disc)
---------------------------------------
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

Play in Japanese or another language (Extra assets, Language)
-------------------------------------------------------------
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

Battle Revolution models and the Gen 4 pack (Extra assets; needs your own Pokemon Battle Revolution disc)
-------------------------------------------------------------------------------------------------------
- You need a disc image of Pokemon Battle Revolution (Wii, USA or Europe) as well as your XD disc.
- Launcher, Extra assets page, "Pokemon Battle Revolution (USA or Europe)": choose the disc and press "Make models
  and Gen 4 pack". It usually takes a minute or two and is done once.
- Models: tick "Use them in the game" (the setting "Battle Revolution models", also in Settings and in the game's
  SETTINGS). Pokemon in battle then look like Battle Revolution's. It is an improvement, so it makes the preset
  Custom; it applies the next time the game starts. Without it the game looks as before.
- Gen 4 Pokemon (107 of them, Turtwig to Arceus): start a NEW playthrough, and on the New Game setup screen choose
  "Gen 4 Pokemon and rules". A save made with it stays tied to the pack and says so if the pack is missing. Not in
  the Original preset, and not in XG.
- After a program update, "Look again" and, if it says out of date, "make again" on the Extra assets page.

Play online (battles and trades with a friend)
----------------------------------------------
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

Bring a save in (Save page: Dolphin / GameCube, Japanese, European, GBA, Colosseum)
------------------------------------------------------------------------------------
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
  are backed up first; the GBA save is not changed (a new copy named <name>.traded.sav is made beside it).
- Colosseum: open a save, press "Colosseum import...", choose a Pokemon Colosseum (USA) save, tick the Pokemon and press
  "Copy the ticked Pokemon into the PC boxes". Shadow Pokemon not purified yet and Eggs stay behind.
- Saves from XD and XG look alike: when the launcher cannot tell which game a save is from it asks you.

Randomizer and challenges
-------------------------
- Start a NEW GAME (not in the Original preset). The New Game setup screen opens; there choose Randomizer: Light,
  Classic, Chaos or Custom (every switch its own row: wild Pokemon, trainers, Shadow Pokemon, items, TMs, the starter
  and more). Every randomized game has a code: the same code makes the same game, so you can share it; "Use a friend's
  code" types one in.
- Challenge rules on the same screen: No items in battle, Nuzlocke (a fainted Pokemon is lost to the last PC box, one
  catch per area) and level caps (no experience past the next boss's highest level).
- The choice is kept with the save. The game restarts once by itself to apply it, straight back into your New Game.
  Randomizer and the challenges also work in XG.

Discord presence
----------------
- If the Discord app is running on this PC, the launcher and the game show what you are doing ("In the launcher",
  "Story mode", "In a battle", "Online battle") and for how long, next to your name in Discord. It is on by default,
  talks only to the Discord app on this same PC, and shows no save name, trainer name or place.
- To turn it off: Settings page of the launcher, or SETTINGS in the game, "Discord presence".
- If nothing shows up while Discord is open, check that Discord is not running as administrator: a program started normally cannot reach it.

Start options (for other launchers, Steam shortcuts, scripts)
-------------------------------------------------------------
Another launcher (RecompLauncher, a Steam shortcut, Steam Deck / Bazzite) can start the game with options written after
the program's name. The launcher takes the same options and hands them to the game. Every option is for that one
start only and is never saved (a disc that loads is remembered, as always).
- --disc <file>        use this disc image. Just the file after the program's name still works too.
- --fullscreen         full screen; --windowed: a window.
- --data-folder <folder>   keep saves, settings, logs, cache and mods in that folder for this start. A new folder starts
                       empty (it is a clean copy of the game), so your normal saves are not touched.
- --preset original    or --preset enhanced: play with that preset (Original is exactly the GameCube game).
- --save <name>        load the save with that name (the names on the launcher's Save page). A name that does not exist is
                       reported and the game does not start.
- --no-launcher        go straight into the game with the remembered disc (or --disc); the program you started stays
                       open until the game ends, so a Steam shortcut follows the game itself.
- --help and --version.
Example: {s['example']}

Where your data is kept
-----------------------
Saves, settings, mods, logs and bug reports live in one data folder: {p['data']}.
- The first time the launcher starts it asks once where it should be: your user folder (recommended: it survives deleting or
  updating the game folder) or next to the game (portable: for a USB stick or one folder; {s['portable']}).
- Launcher, Save page, "Where your data is kept": "Open data folder"; "Move my data..." (user folder <-> portable: it
  copies everything, checks the copy, switches, and puts the old folder in {s['bin']} so nothing is lost; the launcher then
  starts again); "Remove all game data..." (asks first, names the folder, offers to export your saves first).
"""


NEW_0912 = """New in 0.9.12
------------
- Ultra Sun / Ultra Moon models: Primal Kyogre's fins and body are solid (make the models again to get it): the
  patterned windows on Primal Kyogre's fins, head and body showed the arena wall behind them. Now the glowing red,
  yellow and teal patterns sit on a solid body, as in the real model. Torracat's bell now shows the little clapper
  inside it. Press Make on the Gen 5-7 pack to get it; no other Pokemon looks different.
- Gen 4-7 rules: Struggle, Roar and Whirlwind could never hit; fixed. (They are meant to never miss; the number
  written for that made every attempt miss.)
- Gen 4, 5, 6 and 7 rule sets: many more battle rules now match the real games (the Original rule set is unchanged,
  move for move). Moves: Struggle's recoil is a quarter of the user's own HP; spread moves (Rock Slide, Earthquake,
  Surf ...) do three quarters of their damage when they hit two Pokemon; Surf also hits your partner; Waterfall can
  make the foe flinch; Acid lowers Sp. Def; Explosion and Self-Destruct no longer halve the target's Defense from Gen
  5; Tailwind lasts four turns from Gen 5; Knock Off hits harder against a held item from Gen 6; Facade is not
  weakened by a burn from Gen 6; Recover has 10 PP; Mind Reader, Lock-On, Foresight, Odor Sleuth, Bide and Struggle
  can no longer miss; Roar and Whirlwind never miss and go through Protect from Gen 6; Bide goes first; Water Shuriken
  is a physical move in Gen 6; a few moves are contact moves (or stop being) and can be copied by Magic Coat, Snatch
  or Mirror Move as in their generation.
- Abilities and items: Static, Flame Body, Poison Point and Cute Charm trigger 30 % of the time and Effect Spore 30 %
  from Gen 4; Rough Skin takes an eighth of the attacker's HP in Gen 4 and 7, a sixteenth in Gen 5 and 6; Sturdy also
  keeps the holder at 1 HP from full HP (Gen 5 on); Pixilate, Aerilate and Refrigerate boost by 30 % in Gen 6; Gale
  Wings works at any HP in Gen 6; Prankster's status moves fail against Dark Pokemon in Gen 7; Weak Armor raises Speed
  by one stage (not two) and Iron Barbs hurts for a sixteenth in Gen 5 and 6; Parental Bond's second hit is half as
  strong in Gen 6; Normalize boosts its moves by 20 % in Gen 7; Light Ball also doubles Pikachu's Attack;
  type-boosting items (Charcoal, Mystic Water ...) give +20 % and the Sitrus Berry heals a quarter of the HP.
- Gen 4, 5, 6 and 7 rule sets, second round (the Original rule set is unchanged): Growth also raises Attack from Gen 5
  (twice as much in sun); Minimize raises evasion by two and Tail Glow Sp. Atk by three from Gen 5; String Shot and
  Sweet Scent lower by two from Gen 6; Volt Tackle can paralyse (Gen 4 on); Protect, Detect and Endure used again and
  again fail by thirds, not halves (Gen 5 on); binding moves (Wrap, Fire Spin ...) hurt an eighth each turn and last 4
  or 5 turns (Gen 6 on); Toxic from a Poison Pokemon never misses and sound moves go through a Substitute (Gen 6 on);
  Volt Absorb takes Thunder Wave (Gen 4 on); Stench makes the foe flinch one time in ten (Gen 5 on); Overcoat does not
  stop powder moves in Gen 5; Fell Stinger gives +2 Attack in Gen 6; in Gen 7 the Figy-type berries are eaten at a
  quarter of the HP and heal half, and Soul Dew gives Latias and Latios stronger Dragon and Psychic moves instead of
  more Sp. Atk and Sp. Def. Also: the Exp. Share for the whole team is on in Gen 6 and 7, the Poke Ball shakes use the
  later games' formula in Gen 6 and 7, and each generation has its own EV yields.
- Gen 4: the sandstorm raises the Sp. Def of Rock Pokemon (it started in Gen 5 here; the real Gen 4 games already had
  it).
- The launcher updates only the models that changed: when a new version only changes a few Ultra Sun / Ultra Moon or
  Battle Revolution models, the Extra assets page offers "Update N models (about M minutes)" and makes just those
  again, instead of the whole pack (the Gen 5-7 pack takes over an hour). "Make everything again" stays next to it.
  This update itself changes the cries, so the first time you do need the full make for the Gen 5-7 pack (see the
  cries line below); after that, small changes are quick.
- Porygon-Z has its eyes in the Gen 4 pack made from your Battle Revolution disc (make the Gen 4 pack again to get it;
  only Porygon-Z is drawn again).
- Gen 5, 6 and 7 move priorities are right: Fake Out goes first with +3, Protect, Detect and Endure +4, Extreme Speed
  +2, and the other moves that go early or late as in their games. Only the Gen 4-7 rule sets are affected; the
  Original rule set is unchanged.
- Gen 5-7 cries: Woobat, Blitzle, Swoobat, Reuniclus, Joltik, Drapion and 7 more Gen 4-5 Pokemon had another Pokemon's
  cry (Woobat used Mew's). They now have their own. Make the Gen 5-7 pack again to get it.
- Walking Pokemon keep their walk: some big Ultra Sun / Ultra Moon and Battle Revolution models (Arcanine, Kangaskhan,
  Ninetales and others) lost their walk and run to make room in the file; now they keep them. Pokemon with no legs
  move their own way: snakes and worms slither, balls and boulders roll, floating Pokemon glide. Make the packs again
  to get it (the launcher tells you when).
- With the Pokemon Follow mod: a Pokemon put away just as you go through a door no longer gets stuck half put away in
  the next room.
- A mod's own mode now uses the newest rules your packs allow (it played with the Gen 3 rules since 0.9.11), starts
  without a detour through another place first, and a Shadow Pokemon there lists its Shadow moves first, as in the
  game.
- A sound effect that buzzed is fixed (the sound player waited wrongly for a note to end; it is part of the game's
  updated source).
- The stream overlay's moving-picture helper stays out of the way: it runs at the lowest priority so it does not slow
  the game, and gives up for the session after two runs that make no picture.
- For mod makers: a room change that only adds a door now counts as a place mod; a mod can add its own people (their
  own rows in the people table); a mod can have its own minigame screen, entered like Battle Bingo; and the people of
  the rooms no longer get mixed up when a mod adds a room. See docs/modding (rooms, change-data, minigames).
- For mod makers, also: a mod's message texts can be longer than the game's own (the Battle Sim's training programs
  too); a stat-change block can show its own line instead of the game's "rose / fell" line; a mod can change a foe's
  team just before a battle, change how people and Pokemon look and give a model another model's hair; story scripts
  can empty the bag, set the money and give a Pokemon's moves their PP; a single battle can be made a double battle, and
  the teams of the opening Battle Sim can be changed. See docs/modding.
- Rowlet's head is round again (Gen 5-7 pack): since 0.9.8 a Pokemon with a second body that only shows in some moves
  (Rowlet's open wings) had its normal body slimmed too hard, so it looked lumpy. Make the Gen 5-7 pack again to get
  it.
- Mods that add moves or Pokemon work with the Gen 4 and Gen 5-7 packs: a mod's new moves took the numbers the packs'
  moves use, so every Pokemon's level-up moves were wrong (often the mod's own move). Now the mod's rows come after
  the packs'. If you played with such a mod and the packs, start a new game. The mod checker no longer calls a pack's
  move "not found".
- Mods together can add up to 256 new trainers (it was 64, too few for several story mods at once).
- Android: starting a mod's own mode from VS MODE works (the restart forgot it was the mode and began a normal New
  Game).
- A mod that only adds its own mode stays out of the story: it is no longer loaded into a story New Game or Continue,
  only into its own mode (VS MODE). A mod with a mode and story content says "also_in_story": true in mod.json.
- For mod makers: pictures from your own disc in a minigame: a mod's make script can list an archive's pictures
  (texture.list, make interface 5) and write them into the mod's own folder when the mod is added, and the minigame
  screen draws them like the mod's own pictures (for example the Pokemon faces). Nothing from the disc goes in the
  shared mod.
- Online: a 0.9.12 game only battles another 0.9.12 game (battle version 14), because the Gen 4-7 rules and the move
  priorities now work out differently. An older game is refused with a message that the other player needs the same
  game version. Trades are not affected.
- Still as in XD, waiting for the decomp: how long sleep, confusion, Taunt, Encore and Disable last, the confusion
  self-hit chance, the experience formula and Hidden Power's power (the request is written). Online rooms played with
  these rule sets need both players on this version.
"""


NEW_0911 = """New in 0.9.11
------------
- A fix for mods that add their own mode (it starts straight in its own room): choosing a mod's own mode on the title's
  VS MODE page now goes straight into the mode's room. The New Game setup screen and the Faithful / Enhanced question
  are skipped, and an empty card file no longer counts as a save, so there is no "does not contain Story Mode saved
  data" message any more.
- Android: making the Ultra Sun / Ultra Moon models uses the app's own lists: the model packs are always made from the
  lists that come with the app, never from an old copy left on the phone. This fixes the message "a table is missing
  the key port_code".
- Online: a 0.9.11 game still battles 0.9.10, 0.9.9 and 0.9.8 games (battle version 13 stays): battles work out
  exactly as before, so you do not have to update together. Trades are not affected.
"""


NEW_0910 = """New in 0.9.10
------------
- Ultra Sun / Ultra Moon models: flames look like flames (make the models again to get it): the fire on Alolan
  Marowak's bone and head, and the flames of Mega Charizard X, Mega Charizard Y and Mega Blaziken, were drawn as big
  flat orange sheets. They now keep the flame's own shape, are see-through at the edges, run from yellow at the foot
  to red at the tip, and flicker. Primal Kyogre's glowing red and yellow patches under its body are yellow and red,
  not plain white. (If Primal Kyogre looked half see-through and pale in your game, your models were made by a
  converter older than 0.2.13: the launcher's Make button makes them again.)
- Online: a 0.9.10 game still battles 0.9.9 and 0.9.8 games (battle version 13 stays): battles work out exactly as
  before, so you do not have to update together. Trades are not affected.

For mod makers:
- A fix for mods that add their own mode: a mod that gives the title's VS MODE page a row of its own (a mode with its
  own save) now shows that row on every story save, also one that was started without the mod; before, the row only
  showed on a story started with the mod switched on. The mod writes its rows in `mod.json` ("modes") and is still
  only loaded when its mode starts, so the player's story save is not touched. Details (see the docs folder).
"""


NEW_099 = """New in 0.9.9
------------
- Nothing changes in how the game plays: this update brings new tools for mod makers and the next steps of the
  decompilation. All of the new tools are off unless a mod uses them: without such a mod the game plays exactly like
  0.9.8, and your saves and settings are not touched.
- More of the original game's code: another 52 functions of the game are now matched to the original game's own code
  and the port builds from them (the port's build uses a newer snapshot of that work). You should not see a
  difference; every check of the game passed with it.
- Online: a 0.9.9 game still battles 0.9.8 games (battle version 13 stays): battles work out exactly as in 0.9.8, so
  you do not have to update together. Trades are not affected.

For mod makers:
- A mode of your own: a mod can add a row to the title menu's VS MODE page (next to ONLINE BATTLE when that is
  offered) that starts a mode with a save of its own, in a room of the mod, and a field-menu entry to leave it. The
  player's story save is never touched. Details (see the docs folder).
- A mod's own storage: a script mod can keep records (whole numbers and short texts) in collections of its own; they
  go into the save and come back after CONTINUE. Details (see the docs folder).
- Party, PC box and bag: a script can swap Pokemon between the party and a PC box, put a whole party or bag away and
  bring it back, open the game's own PC box as a chooser, and learn when a Pokemon was caught and where it went.
- Shadow Pokemon of your own: a mod can fill the disc's empty Shadow rows, make a foe's Pokemon a Shadow Pokemon (with
  its catch rate), give a Pokemon made to measure (also shiny), and purify a Pokemon from a script. Details (see the
  docs folder).
- Menu and picture helpers: pages, picks and shops in the game's own windows, a shop that sells for the player's own
  money, stars and hearts in texts, a small box in the corner of the screen, and your own experience rules. Details
  (see the docs folder).

Optional mods (separate downloads, not part of this update): none changed.
"""


NEW_098 = """New in 0.9.8
------------
- Fix: three rules did nothing in 0.9.7: the "No items in battle" challenge, the Nuzlocke rule of one catch per area
  (a Poke Ball was not refused after the first catch) and the cheat that lets you catch a trainer's Pokemon had no
  effect in 0.9.7. They work again, as in 0.9.6. Saves and settings are not touched.
- Every Gen 4 to 7 move works now (with the Gen 4 pack and the Gen 5-7 pack): 206 of the Gen 5-7 pack's moves do what
  they do in the games. New this time: Bestow, Power Split, Guard Split, Simple Beam, Entrainment, Clear Smog,
  Incinerate, Echoed Voice, Techno Blast (takes the type of Genesect's Drive), Celebrate, Magnetic Flux, Gear Up,
  Laser Focus, Autotomize, Shore Up, Floral Healing, Strength Sap, Burn Up, Sparkling Aria, Smack Down, Thousand
  Arrows, Telekinesis, Final Gambit, Happy Hour, Wide Guard, Quick Guard, Crafty Shield, Mat Block, Wonder Room, Magic
  Room, Topsy-Turvy, Reflect Type, Electrify, Ion Deluge, Powder, Instruct, Speed Swap, Fusion Flare, Fusion Bolt,
  Retaliate, Stomping Tantrum, Belch, Throat Chop, Revelation Dance, Spectral Thief, Synchronoise, Moongeist Beam,
  Sunsteel Strike, Core Enforcer, Phantom Force, Hyperspace Hole, Fairy Lock, and Fling with a power and an effect for
  the usual items. Moves that hit a Minimized foe for double, the guard moves' wording and Beak Blast's "started
  heating up" message are in too. Celebrate says "Congratulations" with the trainer's name. All new messages are in
  English, French, German, Italian, Spanish and Japanese. Status of every move (see the docs folder).
- Double battles: the moves that need a partner work: After You and Quash change who moves next, Spotlight draws the
  foes' single-target moves, Hold Hands and Aromatic Mist can be aimed at your partner, Pollen Puff heals your partner
  instead of hitting it, Floral Healing heals a partner too, and Shell Trap only counts a hit from a foe. The three
  Pledge moves combine when partners use two different ones in one turn: a sea of fire hurts the foes, a rainbow
  doubles your extra-effect chances, a swamp cuts the foes' Speed, each for four turns. In single battles these moves
  fail or hit plainly, as in the games. Ally Switch still fails: the game cannot swap two Pokemon's places. Z-moves
  are not in this version (planned for 0.10.0).
- Every Gen 4 to 7 ability works now (149 abilities, and the ones that help a partner in double battles). New or fixed
  this time: Contrary turns round plain stat moves too (Swords Dance lowers Attack), Big Pecks stops plain stat drops
  such as Screech, Defiant and Competitive answer right after a stat really fell (and also to the game's own
  Intimidate), Overcoat, Sand Force, Sand Rush, Ice Body and Snow Cloak take no weather damage they should not take,
  Long Reach moves no longer set off Rough Skin, Static and the other contact abilities, Analytic works when the
  Pokemon moves last, Komala's Comatose counts as asleep, Minior's Meteor form takes no status problems, Soul-Heart
  reacts to every faint, Parental Bond really hits twice, Battle Bond's Ash-Greninja throws its Water Shuriken three
  times, every Dancer copies a dance move (the fastest first), Infiltrator gets its status moves past a Substitute,
  and Imposter plays the Transform picture. In double battles Friend Guard, Battery, Telepathy, Victory Star, Sweet
  Veil, Healer, Receiver, Power of Alchemy, Aroma Veil, Flower Veil and Symbiosis work on the partner. Still missing:
  a model of its own for Zygarde's Complete Forme. Status of every ability (see the docs folder).
- A mod you add is not undone by the Gen 4 to 7 rules or the randomizer any more: with the rule set's numbers on
  (Enhanced XD with Gen 4+ rules), the rules were applied after your mods and rewrote the abilities (and stats and
  types) a mod had set, so a mod's new ability on Milotic or Gyarados never ran. Now your mods come after every
  built-in rule and option, the randomizer included, and win where they set the same number. The log says so; with the
  randomizer, the spoiler log and the New Game page say to share your mods together with the code. A mod can also
  change a Pokemon that the Gen 4 / Gen 5-7 packs add.
- A newer version of a place mod you have on is taken quietly: Continue no longer says "carries on without it" when
  the place mod only got an update.
- Ultra Sun / Ultra Moon models, limbs and wings (make the models again to get it): an arm or leg no longer twitches
  or spins for a moment (Meditite's arm, Gabite's limbs; their walk too, which looked like not walking), a bird's
  second, folded wing no longer stays on screen beside the flapping one (Pidgey, Pidgeot, Spearow ...), and meshes a
  move switches on and off, such as Torchic's mouth, follow the move. The launcher tells you when your Ultra Sun /
  Ultra Moon models were made by an older version.
- Online: a 0.9.8 game only battles another 0.9.8 game (battle version 13), because moves and abilities now work out
  differently. An older game is refused with a message that the other player needs the same game version. Trades are
  not affected.

For mod makers:
- Make interface 3: a mod's make script can put whole new functions in the place of a disc script's own (a `replace`
  section in a plan, with the new `store` and `jnz` lines). Use `"make_api": 3`; mods written for 1 or 2 come out
  exactly as before. See docs/modding/building-from-the-disc.md.
- Change the abilities the game already has: give one of the game's own abilities (ids 1-123, and the Gen 4 pack's)
  new effects with `"override": true`, without using up one of the few free ability numbers. The game's own effect is
  switched off, or kept with `"keep_native": true`; a new description line is possible too. Details (see the docs
  folder).
- Two Pokemon in one message: in a battle effect's "message", `{user}` is the Pokemon whose ability or move it is, and
  `{target}` (the same as `{name}`) is the Pokemon the effect acted on, so an Intimidate-like ability can say
  "{user}'s Quell cut {target}'s Sp. Atk!". A made-up word in braces is now listed as a problem by the mod checker.
  Details (see the docs folder).
- hidden_abilities in a battle file can name an ability that a mod defines (by the mod's name). Details (see the docs
  folder).

Optional mods (separate downloads, not part of this update): More Player Models 1.4.3 (needs 0.9.8): Wes, Brendan, Rui
and May no longer stand in a T-pose in the visor look that the story switches to after the Snag Machine is stolen;
remake the heroes from the Extra assets page. Pokemon Follow, Co-op: Player 2, Battle Tower and Safari Zone did not
change.
"""


NEW_097 = """New in 0.9.7
------------
- Held battle items at Mt. Battle: with Enhanced XD, the Gen 4 pack and the Gen 4 to 7 rules, the Mt. Battle prize
  desk has a new page of held items for battle, each 6,000 Poke Coupons. As in the later games, you get the items from
  the generation of your rules: Gen 4 rules sell and use 12 (Life Orb, Toxic Orb, Flame Orb, Choice Scarf, Choice
  Specs, Wide Lens, Zoom Lens, Focus Sash, Expert Belt, Black Sludge, Muscle Band, Wise Glasses), Gen 5 rules add
  Eviolite, Rocky Helmet and Air Balloon, and Gen 6 and 7 rules add Assault Vest and Weakness Policy. An item from a
  later generation does nothing in battle. With Gen 5 rules and later, a used-up Focus Sash, Air Balloon or Weakness
  Policy comes back to its holder when the battle ends; with Gen 4 rules it is gone for good. Enhanced XG adds Wide
  Lens, Muscle Band and Wise Glasses at their normal prices. Original keeps its old prizes.
- Mods can give a Pokemon its hidden ability: a battle CD or trainer mod can now say that one particular Pokemon has
  its species' hidden ability. How to do it (modding guide, docs/modding/battle-effects.md).
- Online battles: a 0.9.7 game only battles another 0.9.7 game, so older games can't work out different results (for
  example for weather or abilities) from the same turn.
- Mods can change an ability the game already has: a mod can now replace one of the abilities that come with the game
  by giving the same ability number again, and a mod that only hands out hidden abilities is no longer skipped.
  Details (modding guide, docs/modding/battle-effects.md).
- Defiant and Competitive now work against a mod's ability that lowers a stat (an Intimidate-like ability from a mod).
  They react only when the other side's Pokemon lowers the stat: not for your own Pokemon's drop, not when the drop
  was blocked (Clear Body and so on) or the stat could not go lower, and not when Contrary turns the drop into a rise.
- Held item messages use their own words: Rocky Helmet says "... was hurt by the Rocky Helmet!", Black Sludge says
  "... was hurt by its Black Sludge!" (before, both used Life Orb's words), and a Pokemon holding an Air Balloon says
  "... floats in the air with its Air Balloon!" when it comes in. In every language the game has.
- Heavy Metal and Light Metal now also count against Low Kick and Grass Knot (a heavier or lighter target), not only
  for Heavy Slam and Heat Crash, and Mold Breaker, Teravolt and Turboblaze ignore them for Low Kick and Grass Knot
  too, as for every other move.
- Turboblaze and Teravolt announce themselves when Reshiram, Zekrom or Kyurem comes in ("... is radiating a blazing
  aura!" / "... a bursting aura!"), as in the later games, in every language the game has. Their effect (the foe's
  ability is ignored, as Mold Breaker does) was already there.
- Alolan forms and other forms have their own hidden abilities (a tester, Gen 7 rules: the save editor offered Alolan
  Vulpix only Snow Cloak). Alolan Vulpix and Ninetales: Snow Warning, Alolan Sandshrew and Sandslash: Slush Rush,
  Midnight Lycanroc: No Guard and so on, read from your pack's own form records; forms that have none (Megas, Rotom's
  forms, Dusk Lycanroc, Alolan Raichu) still have none. Nothing to make again.
- Midnight and Dusk Lycanroc: Rockruff evolves at level 25 or more, as before, into Midday Lycanroc. Now it can also
  become the other two: give it a Sun Stone to hold for Midday, a Moon Stone for Midnight Lycanroc or a Dusk Stone for
  Dusk Lycanroc, and the stone is used up when it evolves. A Rockruff below level 25 holding a stone does not evolve
  yet. The game's clock is not used. (Needs the Gen 5-7 pack and Gen 4 pack; the Mt. Battle prize desk sells the
  stones.)
"""


NEW_096 = """New in 0.9.6
------------
- Fix: crash right after Jovi joins with Pokemon Follow (a tester, Kaminko's house: "the game locked up and closed" as
  you start walking with her): your walking Pokemon borrowed Jovi's figure for its hidden place, and when Jovi joined,
  giving that place its own figure back also threw away the file Jovi herself was drawn and animated from. The game
  could then close at once or a little later. The file is now kept while anyone in the room still uses it. No mod
  update needed.
- Fix: the flames of Chimchar, Monferno and Infernape were missing (Battle Revolution models): in a Gen 4 pack made
  from Battle Revolution, Chimchar and Monferno had no flame at all and Infernape's head flame was a black spike. They
  now burn with XD's own flame, the one Charmander, Charmeleon and Charizard carry on their tails, and Infernape's
  head flame has its red and yellow colours. The same fault took the flames and clouds off some of XD's own Pokemon
  when they use the Battle Revolution looks (Charmander, Charmeleon, Charizard, Magmar, Moltres, Articuno's sparkles,
  Koffing's and Weezing's gas, Gastly's haze, Vaporeon, Magcargo, Torkoal's smoke): they are back. Make the models
  once more on the launcher's Extra assets page (the Battle Revolution models and a Gen 4 pack made from Battle
  Revolution both say "out of date"; one Make fixes both). A Gen 4 pack made from Ultra Sun / Ultra Moon already had
  the flames.
- Pokemon Follow: the walking Pokemon no longer suddenly shrinks: a big follower (Arcanine in Phenac City's plaza,
  after going through a door) dropped to about half its size next to a low edge and took seconds to grow back. It now
  only gets smaller for a wall that stays behind it for a second, only as much as it needs to fit, and smoothly; in
  really tight passages it still fits itself in.
- Fix: assigning a controller button in the launcher also pressed it (a tester, wireless GameCube controller): on the
  launcher's Controls page, after "Change", the button you pressed to assign was also taken as a launcher button (Z
  jumped to the next page, the triggers changed tabs, the launcher switched to its bigger controller layout). While
  "Change" waits, the controller and the keyboard now only assign; nothing else happens until you let go.
- Co-op: who chooses in a battle: with Player 2 on, controller 1 always chooses for the first (left) Pokemon and
  controller 2 for the second (right) one in a double battle, whoever started the battle; a single battle is chosen
  with controller 1. Until now a battle Player 2 started by talking to a trainer was chosen with controller 2 (in a
  double battle for both Pokemon), and a double battle needed a separate battle script to give controller 2 a Pokemon.
  The talk's text windows outside the battle still answer the controller of whoever started the talk. Needs this
  version of the game; Co-op: Player 2 1.2.2's Read me explains it.
- Fix: Co-op: the camera jumped back and forth when a door opened (a tester): a sliding door stops the walk for a
  moment while it opens, and the camera jumped from its co-op aim to Player 1 and back. It now stays put while the
  door opens and always moves smoothly.
- Fix: Co-op: Player 2 showed another girl for a moment in every new room (a tester): each new room faded in with the
  room's own figure for Player 2's place and only then turned into the look you chose. The chosen look is now there
  before the room is shown.
- Co-op: Player 2's look "Lab assistant" is now called "Jovi", and the MODS page says where to pick it: it is Jovi's
  figure; saved games keep the look. Player 2's look is picked on the New Game setup screen (EXTRAS, then Mods); the
  title screen's MODS page can change it once the game has been saved, and before that it now says where it is picked.
  Co-op: Player 2 1.2.2 (texts only).
- Primordial Sea, Desolate Land and Delta Stream work as in the later games (a tester asked; Gen 5-7 Pokemon: Primal
  Kyogre, Primal Groudon, Mega Rayquaza). Primal Kyogre's heavy rain makes damaging Fire moves fizzle out, Primal
  Groudon's extremely harsh sunlight makes damaging Water moves evaporate, and both keep every rain / sun effect.
  Until now they were ordinary rain / sun that stopped after five turns and that any weather move or ability could
  replace. Now no other weather can start while one of them is on; only the other two replace it, and it ends as soon
  as no Pokemon with that ability is left on the field. Mega Rayquaza's strong winds take away the Flying type's
  weaknesses the way the later games do. Their messages are in every language the game has. Your existing Gen 5-7 pack
  is read the new way when the game starts: nothing to make again. XD's own Pokemon and the plain game are unchanged.
"""


NEW_095 = """New in 0.9.5
------------
- Fix: Battle Revolution models skipped parts of their attacks and faints (a tester: Arcanine, Vaporeon, Armaldo): the
  converter read Battle Revolution's animation keys one key late, so a body held a pose and then jumped to the next
  one; a fainted Armaldo even got back up and fell again. The animations now move smoothly. Make the models once more
  on the launcher's Extra assets page: the Battle Revolution models and a Gen 4 pack made from Battle Revolution now
  say "out of date", and one Make fixes both (until then they work as before). The game itself is unchanged.
- Fix: Co-op: the controllers swapped after Player 2 went through a door: when Player 2 walked into a door or room
  exit (or talked to someone who took you to another room), controller 1 steered Player 2 and controller 2 the hero
  from then on. Now each controller keeps its own player after every room change. No mod update needed.
- Update a mod from the Installed tab: when the store has a newer version of a mod you have, the Mods page's Installed
  tab now has an "Update" button right under the "Update on ..." note, so you no longer have to find the mod on the
  Browse tab. It works the same way (checked download, the old version kept for "Roll back", what your PC made for the
  mod kept).
- Android: the Browse tab for mods (a tester asked where the Safari Zone is): the phone launcher's Mods page now has
  the Browse tab the PC has, so mods such as the Safari Zone and the Battle Tower can be found, read about and
  installed on the phone, with no PC and no zip to move. The list, pictures and downloads go through the phone's own
  secure connection and are checked exactly as on a PC; each download has its own Cancel. A mod that builds its pieces
  from your disc (the Safari Zone, the Battle Tower) is made right after it is installed. "Look for updates at start"
  and the Installed tab's "Update" button work on the phone too. Upright, a mod's picture sits above its details.
- Fix: Android: the app could close right after a mod was made from your disc (the Safari Zone, the Battle Tower):
  making such a mod takes under a second on a phone, and ending its progress notification that quickly made Android
  stop the whole app. The notification now ends safely however short the work was. This also covers mods added with
  "Add a mod (.zip)".
"""


NEW_094 = """New in 0.9.4
------------
- Fix: purified Shadow Pokemon can be traded online: every purified Shadow Pokemon was refused at the trade ("a Shadow
  Pokemon that is not purified"). Purified ones from More Shadow Pokemon past the game's own 128 can now be traded at
  the Pokemon Center PC too. Both players need 0.9.4: an older game still refuses them.
- Shiny Shadow Pokemon in trades: with the New Game option "Shadow Pokemon can be shiny", a shiny Shadow Pokemon can
  be traded once it is purified (it was refused as "Shadow Pokemon can't be shiny"). Not purified, it still can't
  leave your game. A save that plays the original game doesn't take one. Both players need 0.9.4.
- More Shadow Pokemon in online battles: the extra Shadow Pokemon of More Shadow Pokemon (past the game's own 128) can
  battle online once they are purified; they battle as the ordinary Pokemon they are now. Not purified, they still
  can't.
- Fix: a possible crash with the walking Pokemon when leaving a room (a tester's crash leaving Kaminko's manor): the
  walking Pokemon no longer touches a model that went away with the room.
- Fix: taking a Pokemon out of a mod (launcher Save page): every Pokemon was refused as unreadable since 0.7.3; the
  plain game's check reads them again.
- Fix: stuck while changing keyboard keys with a controller: on the in-game SETTINGS page (CONTROLS, Keyboard keys,
  also Player 2's), choosing a row waits for a key; until now only Esc on the keyboard got you out, so with a
  controller in your hands the game seemed frozen. B or START on the controller now keeps the old key too, and the
  message says so.
- Fix: Co-op: Player 2 together with Pokemon Follow: after opening and closing the party menu, Player 2 no longer
  turns into the lab's little girl (the look you chose comes back after every room change and menu), and the Pokemon
  Follow Pokemon now walks behind you both instead of taking Player 2's place. No mod update needed.
- Fix: Disarming Voice always missed (Gen 5-7 Pokemon): it now never misses, as in the later games. The same was true
  of Clear Smog, Hyperspace Hole and Hyperspace Fury. Your existing Gen 5-7 pack is corrected when the game starts:
  nothing to make again.
- Fix: Storm Drain and Lightning Rod with the Gen 5, 6 or 7 rules: a Water move (Storm Drain) or an Electric move
  (Lightning Rod, Thunder Wave included) now does nothing to the Pokemon and raises its Sp. Atk, as from Black / White
  on. With XD's own rules and the Gen 4 rules they still only draw the move in a double battle, as in Ruby / Sapphire
  and Diamond / Pearl.
"""


NEW_093 = """New in 0.9.3
------------
- Mod updates for mods you installed yourself: the launcher's mod browser (Mods page, Browse) now recognises a mod
  however you installed it (unzipped by hand, a Thunderstore mod manager, an older launcher) and says "Installed (up
  to date)", "Update available", "Update needs port X" or "Installed (newer than the store)". "Update" replaces it in
  its own folder; the old version is kept for "Roll back", and what your PC made for it from your discs is kept. A
  download that turns out to be a different mod with a similar name is added beside yours instead of replacing it.
- Check for mod updates when the launcher starts? Asked once (Yes / Not now / Never) when you have mods. With yes, the
  launcher looks at the store's mod list once per start and the Mods page says "N mod updates available". It never
  downloads or installs anything by itself; nothing goes online before you say yes.
- Our mods on Pokemon XG: the Battle Tower, the Safari Zone and More Player Models now work on Pokemon XG too (the
  romhack the port also plays), built from your plain XD disc as on XD; Pokemon Follow and Co-op: Player 2 already
  worked and now say so. Update the mods (Battle Tower 1.3.0, Safari Zone 1.3.0, More Player Models 1.4.2, Pokemon
  Follow 1.5.1, Co-op 1.2.1) from the launcher's Mods page.
- On XG, a move named in a mod is the real one: XG has two moves called Protect (and Calm Mind, Curse, Dragon Dance
  and a few more), one of them a 1-PP copy; mods naming the move now get the real one (the Battle Tower's trainers had
  a Protect with 1 PP). Nothing changes on Pokemon XD.
- Safari Zone on XG: the battle text says "threw the SAFARI BALL" instead of XG's "Shady Ball".
- Fix: Co-op: Player 2 without a second controller: playing alone with the co-op mod on no longer leaves you stuck
  next to Player 2 (the game looked frozen in the lab after the first battle). Without controller 2, Player 2 now
  walks behind you; with controller 2 nothing changes.
- Android: newer Snapdragon phones: 3D models drawn as spikes on phones with an Adreno 8xx graphics chip (Adreno 829,
  840) should be fixed: those chips use the safer way of reading models again. Please tell us if it still happens.
"""


NEW_092 = """New in 0.9.2
------------
- Fix: a crash with the walking Pokemon (the Lead follows mod): the game no longer crashes when you leave a room while
  fast-forward is held.
- Walking Pokemon sizes: flat and long Pokemon (Vibrava, Yanma, Mantine, Wingull, Seel, Stunfisk, eels, fish...) are
  sized by their length as followers instead of looking far too big. A follower made smaller near a wall no longer
  grows back every time you turn.
- Walking Pokemon shadow: the walking Pokemon casts a shadow on the ground like the game's people.
- Fix: a person missing from a room: the walking Pokemon no longer takes the place of a person of the room (Jovi was
  invisible in Kaminko's house); it walks in a free place.
- Fix: language packs: with a European language pack (German, French...), the arrow at the end of a message shows
  again instead of a tiny squashed copy of the whole message after a battle. Battle Bingo arrows, P*DA faces and a
  battle label use the right pictures too.
- New Game: "As last time" really remembers your last New Game setup between starts (rules, Pokemon, challenges,
  looks, extras, PC boxes, timer). A randomizer or More Shadow Pokemon setup comes back with a new random seed (type
  the old code to play the same game again), and a mod you switched on in the mod list since then is offered on.
- Fix: SETTINGS > Looks while playing: for a playthrough that never chose its own Pokemon models, the page opened on
  "Custom" and the first press to the right changed nothing (since 0.9.1). It shows the right style again.
"""


NEW_091 = """New in 0.9.1
------------
- Fix: a freeze in very big battles with the Gen 4-7 packs (a tester's battle in the Cipher Lab froze while it
  loaded): the game's file loader had no room left for the packs' larger file lists and waited forever. It now gets
  spare room when packs or mods are in use; the plain game is unchanged.
- Fix: the Safari Zone with a language pack: with a German, French, Italian or Spanish language pack the Safari Zone's
  wild area was not built (the game wrongly thought it too big for the game's memory, because the European disc's
  files hold the texts of five languages). It is now measured as on the USA disc.
- Mac: real game windows: the SETTINGS page, the New Game setup and the online pages are now made as the game's own
  windows on the Mac too, as on Windows and Linux since 0.9.0.
- Fix: replays after talking to your walking Pokemon: a recording (for example in a bug report) no longer stops
  replaying after you talked to the Pokemon following you. This works for recordings made with 0.9.1 or newer.
- New Game: the Custom model order can be chosen again after Battle Revolution first.
- Mac download: fixes to how the Mac version is built, found while building 0.9.0.
- For developers: a test console that can drive a running test game from outside (never in a normal game).
"""


NEW_090 = """New in 0.9.0
------------
- Online rooms for more people: a room can be for two (as before), up to 4 or up to 8 people. Rooms can have their own
  rules, including five clauses from the GameCube games, keep records, and a room setup can be saved and shared as a
  code. The online pages and team pages are drawn as the game's own windows, and a team from your save is picked in
  the game's own PC box screen.
- Battles on this PC: two players at one game with two controllers. In the battle page's Connect row choose "On this
  PC". The same rooms, rules, teams, draft, team preview, result screen and rematch as online; a card hides each
  player's choice from the other.
- Auto save (an option, off by default; never in Original or a Faithful playthrough, with a speedrun timer or online):
  the game saves by itself at a quiet moment, when you reach a new place, after a catch or every few minutes. A small
  badge shows when it saves.
- Change looks while you play: the order of the model sources (Ultra Sun / Ultra Moon, Battle Revolution, the game's
  own) and the pick per Pokemon can now be changed in the middle of a playthrough, in the game and in the launcher.
- New key items with the Gen 5-7 Pokemon: the Reveal Glass (Tornadus, Thundurus and Landorus change between their
  Incarnate and Therian Formes) and the Rotom Catalog (a party Rotom takes any of its six forms).
- The port's own screens look like the game's: SETTINGS and similar pages are made as the game's own windows and
  pages, text is sharper, and letters the game's fonts lack are made from the fonts' own letters.
- Mods: every mod says when it may be switched (any time, at a restart, a mod that only adds a place, or only at New
  Game). A mod that only adds a place can be added to a playthrough that is already going; the Continue question and
  the Save page's "Places" line say what is missing. Mods can offer their own choices on the New Game screen, name the
  extra assets of your own they need, name the oldest version of the port they work with, and build pieces from your
  own disc with a make script (mods can never contain programs). The Mods page has a Browse tab that lists the port's
  community on Thunderstore (it asks before it goes online).
- Optional mods (separate downloads): More Player Models (play as Wes, Brendan, Rui or May; needs your own Colosseum
  disc), Pokemon Follow (a Pokemon from your party follows you), Co-op: Player 2 (a second player with controller 2,
  also beside you in battle), Battle Tower and Safari Zone (new places, built from your own disc when you add them).
  The Battle Tower has Singles and Doubles, with your own Pokemon or rentals from the Tower's PC (with the Gen 4-7
  packs also boxes and trainers from those generations). The Safari Zone has a pond whose water Pokemon swim up to the
  shore. Pokemon Follow's talk shows in the game's own message window.
- Fix: the first start after an update no longer stutters for a minute or two: the shaders the launcher prepares are
  now really used (this happened after every update since 0.2.2).
- Fix: a freeze or crash when the game was paused in the background (or a port screen was open) just while a battle
  was loading.
- Fix: more memory for mods and model packs: big double battles with many Gen 4-7 Pokemon could run out of memory and
  crash.
- Fix: mod scripts no longer stop working after long play. Text that mods show is split into the game's own message
  windows by whole sentences, like the game's own talk.
- HD texture maker: it now also makes the interface pictures (battle portraits and faces, HP boxes, type labels,
  buttons, icons; flat art is left as it is), and only pictures that are new or changed are made again.
- Widescreen: the battle's move menu stays at the screen's edge with the command menu (no sideways jump).
- Pokemon XG fixes, a faster sound chip (about 10 %), SETTINGS rows for the controls of players 2 to 4.
"""


NEW_0817 = """New in 0.8.17
-------------
- Online: the Gen 5-7 Pokemon can be used in online rooms ("Free pick, Gen 1-7", draft and offers from Gen 1-7, teams
  from a save when the room allows it). Both players need the same Gen 5-7 pack. Players on 0.8.14 to 0.8.16 are
  refused only in rooms that use them and can still battle you in every other room.
- Online: the Gen 4 pack check now looks at the battle data the game really loaded, so players whose pack came from
  Battle Revolution and players whose pack came from Ultra Sun / Ultra Moon can meet when the data is the same.
- Gen 4 pack from Ultra Sun / Ultra Moon: 21 moves had the wrong target (Stealth Rock, Trick Room, Roost ...). Fixed,
  and Feint, Chatter and Metal Burst are flagged as in Platinum. A pack you already made is corrected when the game
  loads it.
- Gen 4-7 rule sets: older Pokemon now get the abilities they gained in later generations (109 species). Alolan Vulpix
  and Sandshrew evolve with an Ice Stone (make the Gen 5-7 pack again to get that).
- Gen 5-7 pack (converter 0.2.16, make it again to get this): every form has its own face and PC box picture (the
  Alolan forms, the East Sea Shellos and Gastrodon, Rotom's forms ...). Aegislash's Blade Forme, Mimikyu's Busted
  Form, Minior's Core and Zygarde's Complete Forme show their own models in battle. Pansage, Pansear and a few others
  blink with a properly closed eye.
- Randomizer (code version 16): random TM and tutor moves can also come from the packs, only for Pokemon that learn
  the move in Sun, Moon or Ultra Sun / Ultra Moon. Codes from before give the same game as before.
- Alola Charm: a Pokemon that has its own Alolan form no longer turns Alolan with it (Kanto Vulpix with a Fire Stone
  becomes Kanto Ninetales, as in Sun / Moon).
- Pokedex: the Moves page shows the whole move description, and long descriptions of added moves stay inside the box
  and scroll smoothly. Zoroark shows its Illusion disguise until it breaks.
- XG: tutor moves that are XD TMs (Protect) count for XG tutor compatibility. Gen 4 rules: Crunch and Charge fixed,
  and the Gen 6 / 7 rules as well.
- New Game: the "Shadow species" row fits on the screen, and there is a new option "one Shadow Pokemon per evolution
  line".
- The mouse pointer hides after 2 seconds while you play, the screen saver is allowed again after 10 minutes without
  movement, and the footer buttons look like the GameCube's.
- The launcher's Change looks is greyed out while the game is running (the running game would put the old looks back
  when it saves). Bug reports now say where the hero was.
"""


NEW_0816 = """New in 0.8.16
-------------
- Linux: the Pokemon model makers (Battle Revolution, Ultra Sun / Ultra Moon, Colosseum) and the HD texture maker were
  missing from the 0.8.15 Linux download; they are back. Nothing else changes.
"""


NEW_0815 = """New in 0.8.15
-------------
- Android: 0.8.14 closed by itself when you pressed Play on some phones (found on a Snapdragon 8 Gen 2 phone with
  Android 13: the new crash-report stack walk crashed). Fixed. The Gen 5-7 faces maker on Android, which starts the
  game in the background and sat at "0 of 420", should work again too. Two more Android fixes: a freeze on some
  Snapdragon phones with Android 15, and a graphics message on Adreno phones that was misleading.
- Battles with move packs: a move that changes stats (for example Acid Spray) could freeze the battle or show the
  wrong stat picture. Fixed.
- Graphics: a Pokemon sometimes showed another picture in battle (for example another Pokemon's face or the world map
  on its body). Fixed.
- Gen 4 rules: Seed Flare lowered the target's accuracy instead of its Sp. Def. Fixed.
- More Shadow Pokemon: the Purified number on the save screen and in the Continue question now counts the extra Shadow
  Pokemon too.
- HD texture maker: broken upscaled pictures (flat, white or garbled ones) are no longer written, and pictures made
  earlier are checked again and made again if they are bad.
- Bug reports: when exporting you can leave out the recording of the session (they get very large); a very slow start
  is no longer called stuck so early.
- Thank you to everyone who sent bug reports and crash reports.
"""


NEW_0814 = """New in 0.8.14
-------------
- Battles with the Gen 5-7 pack: a move that traps (Infestation, Magma Storm and the like) crashed the game when it
  hit. Fixed.
- Randomizer: the trainer level option now raises the levels of Shadow Pokemon too (before, trainers' Pokemon were
  raised but their Shadow Pokemon stayed behind). New randomizer codes use this; codes made earlier give the same game
  as before.
- Bug reports (F10 and automatic crash reports) now also say what the game is waiting for (which part of the game is
  stuck, message boxes, the floor's script), so a game that froze can be understood. A small tool,
  tools/report_symbolize.py, turns the numbers into names.
- Game Boy Advance trade: Pokemon from the Gen 4-7 packs are counted correctly now.
- Pokemon XG with the Gen 4-7 packs: 21 abilities that XG does not have now work as the real ability instead of a
  stand-in.
- Online: double battle rooms bring your whole team now, not just the first Pokemon. Players on 0.8.13 and 0.8.14
  cannot battle each other online: both should update.
- Battle start: a Pokemon without a picture (for example Unown, which the randomizer can put in a trainer's team) no
  longer freezes the game at the start of the battle.
- Thank you to everyone who sent bug reports and crash reports.
"""


NEW_0813 = """New in 0.8.13
-------------
- Saves: restoring a save backup is all or nothing now (before, a blocked file could leave the save of the backup with
  the old extension file and the launcher still said it worked). Every save, setting and mod file is put in place in
  one step, so a power cut or another program holding a file can no longer leave half a file. If the save's extra data
  cannot be written, the game says its own "save failed" message instead of saving half.
- Saves: the launcher's save list finds save folders again when its index file is missing ("Save N (found again)").
  Game Boy Advance saves whose newest slot is damaged load the older slot, as the GBA games do, and say so.
- Old Intel graphics (HD 4400 and similar, D3D11): flashing or wrong floors in places such as Gateon Port. A fix picks
  itself on those graphics cards; the log now also records what the driver offers.
- Android: some phones drew no 3D models at all, only 2D and particles. The game now checks the graphics
  driver at start-up and picks the way that reads right. Android also asks for sustained performance and a refresh
  rate the game divides evenly, and the game shows up in the phone's game tools.
- Performance mode now draws at the GameCube's own 640x480 instead of a smaller, softer picture (it still leaves out
  the in-between pictures of frame rate 60).
- Pictures with anti-aliasing on: the save picture in the launcher, the F10 / crash report screenshot on Linux,
  Android and Mac, and photo mode came out empty when anti-aliasing (MSAA) was on. Fixed.
- Pokemon XG with the Gen 5-7 pack: Tail Slap and Water Shuriken hit 2-5 times again and Gear Grind twice (moves XG
  took out fell to Tackle).
- Gen 5-7 pack: Play Nice, Baby-Doll Eyes, Tearful Look and Confide play Charm's animation instead of a near invisible
  one with a harsh noise.
- Pokemon XG tutor list: ABLE / LEARNED labels (decomp update).
- Moves added by a pack that trap (Magma Storm and the like) now say "... was trapped by <move>!" with their own name,
  not Sand Tomb's text.
- More Shadow Pokemon: the save screen's Shadow number also counts the snagged extra Shadows; new games can use the
  catch rate and Shadow moves chosen by XD's own rule (text ending :s).
- Evolution: the reveal after the evolution no longer shows a black screen on every evolution (decomp fix; the
  evolution takes as long as in the original game).
- Pokemon XG Battle CD 48: a crash in that battle is guarded against.
- Small fixes: some texts lost the backslash of a folder name (a folder showed as one word), a music loop longer than
  10 minutes could come out empty, and a few more edge cases found in a second review.
- Online: the plain game plays with 0.8.12 (nothing in battles changed). With the Gen 4-7 packs on Pokemon XG, both
  players should have the same version.
- Thank you to everyone who sent bug reports and crash reports.
"""


NEW_0812 = """New in 0.8.12
-------------
- Ultra Sun / Ultra Moon models: please press Make once again (Extra assets, Ultra Sun / Ultra Moon, Make). Made
  again, Ho-Oh and Articuno stand in their places in battle (they were drawn high up in the sky), about 20 other Gen
  1-3 Pokemon get their right size, and shiny Gen 4 Pokemon such as Gible, Shinx, Luxray, Lucario and Infernape wear
  their real shiny colours (their own shiny models). The launcher says so on the pack. The old packs still work
  meanwhile.
- Prize desk on Mt. Battle: in French, German, Italian and Spanish games the desk now sells the Gen 4 Pokemon's items
  too (it showed only the game's own goods).
- Prize desk: the goods the Pokemon packs add are on pages with every combination of packs (L / R): GEN 4 TMs,
  EVOLUTION ITEMS, MEGA STONES, MEMORIES & PLATES. The page names are the window's title, in capitals like the game's
  own. Page 1 is the game's own list, unchanged.
- Randomizer: randomized TMs now show the new move's description in French, German, Italian and Spanish games too
  (before, only in English).
- Save editor (launcher): on Pokemon XG saves the abilities are shown by name again (they showed as "Ability #70").
- HD texture packs: some large packs were refused with "doesn't unpack correctly" although they were fine (on PC and
  Android). Fixed; a zip packed in a way the game can't read now gets a plain message saying so.
- Android: the sound is made in bigger pieces and its thread runs at a higher priority, against crackles in busy
  places.
- Online: 0.8.12 plays with 0.8.11 (nothing in battles changed).
- Thank you to everyone who sent bug reports and crash reports.
"""


NEW_0811 = """New in 0.8.11
-------------
- Ultra Sun / Ultra Moon packs: please make them again once (Extra assets, Ultra Sun / Ultra Moon, Make). Made again,
  Kyogre, Zygarde and Golett / Golurk look right (no more dark bands, white lines or white patches, Kyogre's eyes
  show), Primal Kyogre has its own colour, and the Gen 5-7 Pokemon can learn the TMs and tutor moves they can learn in
  Ultra Sun / Ultra Moon (before, most of them could learn only the few they also learn by level up), also on Pokemon
  XG. The launcher says so on the pack. The old packs still work meanwhile.
- Gen 4 and Gen 5-7 Pokemon: a male Combee no longer evolves into Vespiquen, and Burmy becomes Wormadam or Mothim by
  its sex; the Pokedex says which sex an evolution needs.
- Pokemon XG with the Gen 5-7 Pokemon: their hidden abilities (Ability Patch) were wrong for many species. Fixed.
- Meowstic: a female Meowstic now has the female look.
- Randomizer and "More Shadow Pokemon": a Shadow Pokemon could have an empty move under a Shadow move, and healing it
  at a Pokemon Center could leave that Shadow move with 0 PP. New playthroughs fill those moves with moves the Pokemon
  can learn (codes of older playthroughs work as before).
- Level caps: a new New Game option "Poke Spot Pokemon too": a wild Pokemon at a Poke Spot is never above the level
  cap.
- Pokedex: a New Game over an old save started with the old playthrough's caught list (and the prize desk sold Mega
  Stones for Pokemon never owned in the new one). A New Game now starts empty, and lists mixed up this way are put
  right when you continue.
- Saves: a save that lost its playthrough's setup file ("this save needs its mods") can now rebuild it when you start
  the game, and a new game whose setup file was not written gets it after all.
- Battle replays: a replay could say DIFFERENT although it played exactly as recorded (a forced switch right before
  the last Pokemon fainted). Fixed.
- Online rooms: the "Free pick" list showed no Pokemon names. Fixed.
- Launcher: with a controller, "Remove what was made" on the Extra assets page can be reached again in small windows.
- Launcher: a Pokemon XG disc is recognised as XG in every case (it was sometimes taken for the plain game: the plain
  game's saves and "the disc chosen is Pokemon XD").
- Android: "Add a texture pack (.zip)..." (HD texture packs, also large ones, with progress and Cancel; Remove this
  pack). Making HD textures needs a PC: the card says so. Picking a disc works in every language of the app.
- Android: the phone's own backup now keeps your saves and settings only (not the packs, caches or logs).
- Online: 0.8.11 plays only with 0.8.11 (on Pokemon XG the hidden ability fix changes battles).
- Thank you to everyone who sent bug reports and crash reports.
"""


NEW_0810 = """New in 0.8.10
-------------
- Online: battles and trades can now connect "On the same network" (two PCs at home on one Wi-Fi or cable, no
  internet needed). Choose "Connect: Over the internet / On the same network" with left / right on the first row of
  the battle or trade page. The games find each other by themselves; if they don't, press Y and type the other PC's
  address shown on its screen. Your firewall may ask once to let the game use the network.
- Gen 4 rules: Aqua Ring, Healing Wish, Lunar Dance and the Gen 4 berry heals could stop the game when they healed.
  Fixed.
- Ultra Sun / Ultra Moon models: Metagross had no eyes (the converter slimmed its body over them). The launcher now
  asks you to make the Ultra Sun / Ultra Moon packs again (Extra assets, all three: models, Gen 4 and Gen 5-7);
  made again, Metagross has its eyes and the eyes of other models look right. The old packs still work meanwhile.
- Model picks per species (Looks): a pick for a Hoenn Pokemon (Treecko to Deoxys) used the wrong model, for example
  Groudon showed Lairon. Fixed.
- Launcher: the Extra assets list keeps a usable height in a small window.
- Android: on some phones the launcher showed blocks instead of letters. The launcher now checks its letters before
  showing them and picks a font size the phone can draw. The first page also has a "Save a report..." button.
- Older Intel graphics on Windows (Direct3D 11): some floors were drawn black or flickering. Textures are now made
  at full size only on those chips.
- Online over the internet: when two copies on one PC or on one home network cannot connect, the message now says
  so and points to "On the same network".
- Ability Patch (Gen 5-7 rules): using it from the bag did not work in a game without script mods. Fixed.
- Critical captures (Gen 5-7 rules) now also happen when you snag a Shadow Pokemon: one shake, then the snag.
- Gen 4 rules with a randomized starter that is not an Eevee: the opening's offer now shows all its choices.
- Dragon Ascent's description now fits the move tutor's box, in every language.
- A boss's Shadow Pokemon given its Mega Stone can Mega Evolve (this is now tested).
- Fast-forward: during loads the game's own timers now count game time; the speedrun timer counts game time
  while fast-forward is held.
- Online: 0.8.10 plays only with 0.8.10 (the Gen 4 heal fix changes battles with the Gen 4 rules).
- Thank you to everyone who sent bug reports and crash reports.
"""


NEW_089 = """New in 0.8.9
------------
- Updates: a copy unpacked by hand from the Windows download could not update itself (the launcher offered a new
  folder, then said "this download is not a whole player folder"). The Windows and Linux downloads are now the whole
  ready folder: unzip it and open "Pokemon XD Launcher.exe" (Linux: "Pokemon XD Launcher.sh"). Copies of 0.8.7 and
  0.8.8 update to 0.8.9 by themselves, in their folder or, for a copy unpacked by hand, in a new folder next to it.
  Your saves and settings are not kept in the game folder, so they stay where they are.
- Walk key: the walk tilt is now measured against the stick's real reach, so the default 50 % really walks (before,
  it was almost a run).
- Extra assets: a changed XD disc (Pokemon XG, a randomized or modded copy) is now refused in plain words when a pack
  is made, instead of "index out of range" or "species table not found"; the launcher uses the plain disc it already
  knows when there is one.
- Pokemon XG: Robo Groudon, Robo Kyogre and XG's Alolan Ninetales and Marowak keep XG's own models when model packs
  are on.
- Android: when making the models' pictures crashed on Extra assets, the launcher started the drawing again and
  again (the screen kept opening and closing); now it stops and says so. A crash of the on-screen notices outside a
  picture is fixed.
- Online: 0.8.9 plays with 0.8.8 (the battles did not change).
- Thank you to everyone who sent bug reports and crash reports.
"""


NEW_088 = """New in 0.8.8
------------
- Fixed: Battle Bingo could crash when the cursor was moved up past the top of the card, and on the PC every Bingo
  game marked the panel next to the one you won (winning the top-left panel broke the card).
- Battle Revolution and Ultra Sun / Ultra Moon packs: the Pokemon from the packs now learn the right moves from the
  move tutor (before, Chatot for example was offered Substitute and Dream Eater instead of Mimic, Substitute and
  Swagger). Packs you already have are put right by the game when it starts; making them again is not needed for this.
- Mega Rayquaza (Gen 5-7 pack, with the Mega Evolution rule): a Rayquaza that knows Dragon Ascent Mega Evolves without
  a Mega Stone, as in the later games. It learns Dragon Ascent at level 55 and from the move tutor. Make the Gen 5-7
  pack again on the Extra assets page to get it.
- Pokemon XG: Pokemon that XG keeps under a second number (Lovrina's Mawile "Kiss", the "Bae" Kirlia and Gardevoir)
  now count as their species: their Mega Stones work and are sold at the desk, and the Pokedex lists them with their
  species. A Mega Evolution no longer lowers such a Pokemon's HP.
- Randomizer: when "Eevee family only" gives you Eevee itself as the starter, all eight evolution items are offered
  again (it was only five).
- Android: "Save a report..." on the launcher's first page puts the logs and settings into one file you can send; the
  log of a pack making can be saved from the Extra assets page, and the launcher tells you at the next start when a
  pack making did not finish.
- Online: 0.8.8 plays with 0.8.8 only (the battles changed). Older versions are turned away with a clear message on
  both sides.
- Thank you to everyone who sent bug reports and crash reports.
"""


NEW_087 = """New in 0.8.7
------------
- Pokemon XG: a new choice on the New Game screen, right under "Level caps": "Level cap: lone bosses let go". It
  comes on with the level caps (recommended; you can switch it off). On XG, Chobin's Robo Groudon is one level 50
  Pokemon: without the choice it keeps the cap at 50 until the Cipher Key Lair, although the bosses in between are at
  most 45; with it the cap falls back to 45. Playthroughs you already have keep the rule they had.
- Pokemon XG with level caps: the first cap is no longer 1 (the kidnapper's level 1 Pokemon counted as a boss).
- Critical captures with the Gen 5, 6 and 7 rule sets: a Poke Ball thrown at a wild Pokemon can be a critical capture
  (one shake, then caught), more often the more kinds of Pokemon you have caught. Dialga and Palkia are as hard to catch
  as in the later games under the Gen 7 rules.
- European discs of Pokemon Battle Revolution and Pokemon Colosseum are now accepted on the Extra assets page.
- Fixed: black or flickering ground (for example outside the HQ Lab) on older Intel graphics.
- Fixed: new randomizer playthroughs with "Abilities of every generation" now really get the newer abilities with the
  Gen 4-7 rules.
- Pokemon XG randomizer: the TMs no longer change after the first time you continue a new playthrough.
- Fixed: TM names showed "???" after using the cheat menu (with the TM move names setting).
- Pokemon XG: the move tutor teaches the randomizer's tutor moves, and the Pokedex lists the right tutor moves.
- Fixed: with fast-forward the hero could walk through walls.
- Gen 4-7 rules: Rayquaza showed the ability Tangled Feet, and Tangled Feet worked like Air Lock (Chatot, Doduo,
  Dodrio). The trainers now know what Freeze-Dry, Flying Press and Thousand Arrows do.
- Randomizer: a code made before the Gen 5-7 level-up moves existed now uses the playthrough's own level-up moves for
  the trainers' Pokemon.
- Nuzlocke: a lost Pokemon can no longer be put into the Purify Chamber.
- Android: making the Battle Revolution pack inside the app no longer stops at the very end; the sound breaks less
  often with Performance mode off.
- Online: 0.8.7 plays with 0.8.7 only (the battles changed). Older versions are turned away with a clear message on
  both sides.
- Thank you to everyone who sent bug reports and crash reports.
"""


NEW_086 = """New in 0.8.6
------------
- Online: rooms with the Gen 5, 6 or 7 rules work now. The game said "a restart is needed" and offered only Back; it
  now restarts into the room. When a restart alone can't help, the page names what is missing (a mod, the Gen 4 pack,
  another game version).
- With the Gen 4 rules, Pokemon now learn their Gen 4 level-up moves. With a Battle Revolution disc the lists come
  from the disc (make the Battle Revolution pack again; the launcher says so), otherwise from built-in lists that are
  the same.
- Fixed: Gen 5-7 cries (Brionne, Lampent and others) and the Gen 4 cries made from Ultra Sun / Ultra Moon sounded
  distorted, with noise on the right side. Make the Ultra Sun / Ultra Moon pack again to get the clean cries; the
  launcher says so.
- Fixed with the same new pack: Freeze-Dry is super effective against Water Pokemon, Flying Press counts as Fighting
  and Flying, and Thousand Arrows hits Flying Pokemon.
- Ultra Sun / Ultra Moon: digital copies (.cia) made with GodMode9 are now read correctly (they were all turned away
  as "cut short"), and a .cia that is still encrypted now says so plainly, with the way out (export a decrypted .cia).
- Packs made again are a few percent bigger: they now also keep each Pokemon's walking and running animations, for a
  later feature.
- Online: 0.8.6 plays with 0.8.6 only. Older versions are turned away with a clear message on both sides.
- Thank you to everyone who sent bug reports and crash reports.
"""


NEW_085 = """New in 0.8.5
------------
- Two rare battle crashes on PC are fixed in the game code itself: a trainer's choice of move in some battles (seen in
  a multi battle where one side was down to its last Pokemon) and a stat-lowering move against a Pokemon that protects
  itself.
- A Mega Evolved Pokemon stays Mega when it is switched out and back in, as in the Gen 6 and 7 games, and a Mega that
  levels up in battle keeps its Mega stats.
- Gen 5-7 Pokemon whose shiny look is more than other colours (Emboar, Shiinotic and others) now show their real shiny
  model. Make the Ultra Sun / Ultra Moon pack again to get them; the launcher says so.
- Fixed: the Mt. Battle prize desk crashed when it was opened a second time, and its Mega Stones page did not show the
  stones of the Pokemon you own.
- Randomizer: the trainers' levels can now also be raised by +75% or +100%.
- Pokemon XG with the randomizer: random TMs and tutor moves were all status moves. New games now get moves of every
  kind, and a game already started gets them the next time it is continued (a short note says so; nothing else in the
  game changes).
- Android: starting a New Game with the Gen 4 or Gen 5-7 packs and newer rules no longer runs out of memory on phones.
- Android: the Gen 5-7 pack can now be made on the phone itself. This is new and slow: on a test device the pictures
  step alone took about 3 hours (real phones may be faster or slower). "Use a pack from a PC" stays the quick way.
- Android: a disc or dump picked from the Downloads folder opens again, the app now says at the next start how the
  previous run ended, and vibration on a button press can no longer stop the app.
- Online: 0.8.5 plays with 0.8.5 only. Older versions are turned away with a clear message on both sides.
- Thank you to everyone who sent bug reports and crash reports.
"""


NEW_084 = """New in 0.8.4
------------
- Fixed: a crash when opening a Pokemon's summary with a UK, German, French, Italian or Spanish language pack in use
  (the ribbon page).
- Pokemon XG: Mega Evolution and battle forms work properly in battle now. A battle no longer crashes when a Pokemon
  is sent out after a Mega Evolution, the moves aimed at a Mega later in the turn are no longer lost, and a trainer no
  longer sends out the same Pokemon a second time.
- The Gen 5, Gen 6 and Gen 7 rule sets: a new playthrough now learns moves by level as in that generation (Pokemon 1
  to 493). Playthroughs started before keep the moves they had. The Ultra Sun / Ultra Moon pack maker offers to make
  the Gen 5-7 pack again (it then holds the Gen 7 lists); without that the port's own copy of the lists is used.
- The menus and buttons drawn over the game take one drawing step less per picture. This is meant for phones and
  tablets; on a PC you will not notice a difference.
- Online: 0.8.4 plays with 0.8.4 only. Older versions are turned away with a clear message on both sides.
- Thank you to everyone who sent bug reports and crash reports.
"""


NEW_083 = """New in 0.8.3
------------
- Fixed: a crash in battle when a trainer's Shadow Pokemon had more Shadow moves than normal moves (the New Game
  choice "More Shadow Pokemon").
- Fixed: a stop in battle ("Game data used GameCube address ...") when a move that lowers stats was used on a Pokemon
  that was protecting itself (Protect, Detect).
- Android (beta): the Battle Revolution, Colosseum, language and Ultra Sun / Ultra Moon makers now work with a disc
  picked in the phone's file picker (they stopped with "disc image not found").
- The port's own Gen 4 and Gen 5-7 packs no longer open a mods window at every start when some of their pictures are
  missing; it is one line in the log instead.
- Enhanced: the Mega Evolution light show is now on by default (Original: off, as before).
- Android (beta): "Match the window" draws at twice the GameCube's size at most, which runs smoother on phones; the
  bigger sizes can still be picked by hand.
- Touch buttons are finished and work on every system, also on PC touch screens (they show once you touch the screen):
  X and Y sit round A, an option to vibrate on each press (Android), rows on the game's SETTINGS page, the Purify
  Chamber's L, R and Z in the "few buttons" layout, and a Touch buttons tab on the launcher's Controls page. On
  Android one back gesture is now one back (the pause list no longer opens and closes at once).
- Online: 0.8.3 plays with 0.8.3 only. Older versions are turned away with a clear message on both sides.
- Thank you to everyone who sent bug reports and crash reports.
"""


NEW_082 = """New in 0.8.2
------------
- The Eevee evolution offer shows full-body pictures for Leafeon, Glaceon and Sylveon too (also with only the Ultra
  Sun / Ultra Moon packs).
- Shiny Gen 4-7 Pokemon now get their own shiny colours from your Ultra Sun / Ultra Moon dump (make your packs again
  once); Pancham and others have pupils again.
- Android (beta): phones where the game said its memory spot was taken (like the Retroid Pocket 6) now get a second
  way to start (beta; tell us if it works).
- Fixed: the New Game screen's randomizer count no longer keeps everything it read in memory: it reads each game
  archive once and gives the memory back (this is what made the Enhanced look run out of memory on some phones). The
  count still shows as before.
- Online: 0.8.2 plays with 0.8.2 only. Older versions are turned away with a clear message on both sides.
"""


NEW_081 = """New in 0.8.1
------------
- Fixed on Windows: "Make models and Gen 4 pack" (and the other Battle Revolution model makers) crashed at once in
  0.8.0, because one of the program files in the 0.8.0 download was built damaged. The file is fine now, and the build
  checks every program file before it is packed. If the converter ever does crash, the launcher now says so in plain
  words and keeps the log of the failed Make (extra_assets\\pbr.log).
- Fixed: closing the game window while a port menu was open (and its menu music playing) ended in a "Stopped (abort)"
  crash report. It closes cleanly now.
- Fixed: a possible crash in double battles when a Pokemon changes form in battle (could not be reproduced here; the
  battle picture's list is now kept in order).
- Fixed: CONTINUE with the "New Game setup" screen turned off: a save that has Gen 4 Pokemon, played without the Gen 4
  pack, now gets the same clear message as with the screen on, instead of going on.
- Fixed: a CONTINUE that the title menu never saw (the button press arrived a moment too early) is now caught when the
  first map opens, so the save's rules, timer and challenge settings still get set up.
- PC launcher: Extra assets page, "Export packs for a phone" makes one zip of the packs you built on the PC (Gen 4 /
  Gen 5-7 pictures and models, HD textures you ticked), ready to import in the Android app.
- Android (beta): a "Getting the graphics ready" page with a progress bar prepares the game's shaders once at the
  first start, so the first visits to new places stall less (B skips it). Performance mode is on by default on phones
  (you can turn it off in Settings; the PC is unchanged). The launcher fits a phone better (wrapped preset labels,
  stacked look-preset buttons with phone wording, an upright mods list, the bug-report hint says where the pause menu
  button is). Soft reset (B + X + Start) restarts the app cleanly.
- Mac (new, not yet tested on a real Mac): the HD texture maker is in the Mac app now (launcher, Extra assets, Make HD
  textures), and save states are switched on again. Please report problems.
- Online: 0.8.1 plays with 0.8.1 only. Older versions are turned away with a clear message on both sides.
"""


NEW_080 = """New in 0.8.0
------------
- Prize desk and Arceus Plates: the prize desk shows its goods on pages (L / R, or Q / W): page 1 is the game's own
  goods exactly, then Evolution items, Mega Stones, and Memories & Plates (also on XG). The 17 Arceus Plates are sold
  there (Gen 4 rules or later; the Pixie Plate with Modern types) for 10,000 coupons each. With the Gen 4 / Gen 5-7
  Pokemon on, an Arceus holding a Plate takes the Plate's coloured form (in battle, and in the party, summary and PC
  outside battle), its type changes with it, Judgment takes the Plate's type, and any holder of a Plate gets +20%
  power on the Plate's type. The prize desk's list is no longer cut at 60 goods: the last Gen 4 TMs show now.
- More forms from your Ultra Sun / Ultra Moon dump: Deoxys, Wormadam, Giratina Origin, Shaymin Sky, the Therian
  genies, Kyurem Black / White, Keldeo, Meowstic, Pumpkaboo / Gourgeist sizes, Zygarde 10%, Hoopa Unbound, Oricorio,
  Lycanroc, Necrozma, Floette Eternal and Magearna, plus look-only sets: Unown (28 letters), Vivillon (20 patterns),
  Furfrou (10 trims), Pikachu's 7 caps, Burmy cloaks, Shellos / Gastrodon, Deerling / Sawsbuck seasons, Genesect
  drives, Flabebe / Florges colours and Minior colours. A new setting, Random looks (Enhanced), gives a new Pokemon a
  random look from its set; it does not touch the game's random numbers. IMPORTANT: your Gen 4-7 packs must be made
  again (Launcher, Extra assets, Make again; the launcher says "Out of date"). Old packs keep working until then;
  saves made with the old packs keep their Pokemon. Making them again takes a while (about 20 minutes on a busy PC)
  and adds about 30 MB.
- The Gen 4 Battle Revolution faces have their own pictures (before, Chimchar, Monferno and Infernape showed Deoxys
  faces and Piplup showed Bonsly's). Every converted model keeps its full size box, so the PC box previews are
  complete and centred.
- HD texture maker: a button in the launcher (Extra assets, Other) makes a sharper copy of the game's 3D pictures from
  your own disc, without playing it. It asks before it downloads the upscaler (Real-ESRGAN, with its licences), works
  at 2x or 4x, can be stopped and continued, and keeps the original colours. The settings HD textures and HD texture
  pack switch the pictures live, in the middle of the game, without changing the game's random numbers. Windows and
  Linux; it is not in the Mac build yet. A whole game at 2x is about 1 GB and about an hour on a busy PC.
- Randomizer (code version 9; old codes make exactly the same game as before): it can change the teams of Mt. Battle
  and the Orre Colosseum (each with its own switch; every team follows the battles' own rules); you can leave whole
  generations out; a new row "Abilities of every generation" gives the Gen 4-7 Pokemon other abilities too (Gen 4
  abilities only with the Gen 4 rules, Gen 5-7 abilities only with a Gen 5-7 rule set); Battle CDs, Battle Bingo and
  Quick Battle are never randomized. Every new row is explained on the New Game screen.
- More Shadow Pokemon: Mt. Battle's 100 trainers can have Shadow Pokemon too, counted separately from the story's
  (each place gets the percentage of its own possible Shadow Pokemon; the New Game screen shows the real number, on
  the plain disc 100% is 201). A Shadow Pokemon you do not snag in Mt. Battle is still a Shadow Pokemon the next time
  you fight that trainer; one you snagged shows up as a normal Pokemon.
- Save editor: ability names and a one-line description for every ability (also the Gen 4 and Gen 5-7 ones, with the
  hidden ability), a Form row (Alolan forms, Rotom's appliances and the other forms of the packs), and Arceus follows
  its Plate (give it a Plate and its form changes; pick a form and the matching Plate is put in its hand). Make Shadow
  turns a Pokemon into a Shadow Pokemon, with 256 extra Shadow rows. Anything that changes the game marks the
  playthrough, as before.
- More PC boxes: up to 32 boxes.
- Stream overlay (off by default): your party as files for an OBS page, in three looks (Battle belt, Showcase, Native
  XD), with 3D pictures, moving pictures, and launcher buttons (Open overlay folder, How to use it in OBS). A guide is
  in the download (Stream overlay guide).
- Save states (experimental, off by default, Windows and Linux; the Mac comes later): save the whole game at any
  moment and put it back, four slots with a picture, place and date (key F1, or SAVE STATES in the field menu). Using
  it marks the playthrough like a cheat. Not with mods, a speedrun timer or online.
- Fixed: Poke Spots gave only Munchlax; the spot's normal Pokemon never appeared (in every version since 0.3.5, also
  with the randomizer or the packs). The spot lists are made from the disc at each start, so your save is fixed at
  once.
- Fixed: a freeze in the Purify Chamber ceremony with the Gen 4 or Gen 5-7 Pokemon (the game's drawing buffer was too
  small for the bigger models; with such models it is 1 MB now, the plain game is unchanged).
- Fixed: CONTINUE did not switch on the playthrough's rules (Gen 4 Pokemon, Nuzlocke, level cap, and so on) when the
  New Game setup screen is off (the Original preset, or "New Game setup screen" off in Settings), also after the
  "Faithful or Enhanced?" question. Now every way into CONTINUE sets them up. Your lists were never emptied, only the
  rules were not watching in such a session.
- Gen 5-7 models that are flat or long (Stunfisk and the like) are now sized correctly in the game (converter 0.2.7:
  make your packs again, as said above).
- Fixed on XG: the Gen 4 evolution items (Electirizer, Magmarizer and the like) blocked their own Pokemon's evolution.
- Fixed: the Meganium face in the party list and its small picture in the PC box shown for Plate-form Arceus.
- Online: a guest who is refused by a room now sees why (both versions named; the host's other reasons shown). The
  challenge check on the New Game screen under Faithful is back.
- The New Game screen and the other switch rows: the right button changes the value too. UP from the top of the field
  menu goes to SETTINGS (it went to EXIT).
- Mods: a mod can say it needs (or recommends) your own extra assets. Rooms for modders (experimental): your own glTF
  models as room parts, pieces from other rooms, changing a room of the game, extra entrances, and a plain message at
  CONTINUE when a save used a changed room. The guides are in docs/modding. No example room yet.
- Android (BETA, testers wanted): Pokemon XD PC now also runs on Android phones, tablets and BlueStacks, as one .apk file (arm64 and x86_64), in the same releases. It has on-screen touch buttons (three
  layouts you can move and resize), a pause list, a phone launcher with the same settings, saves, mods and updates as
  the PC. It is a beta: it can still crash, freeze or stutter, and not every phone has been tried. You need your own
  disc image on the phone, and Android 9 or newer. The app is not in the Play Store (allow "install unknown apps"
  once). On the phone you can make the packs yourself (Battle Revolution Gen 4, Colosseum, languages, Ultra Sun models
  and Gen 4; the Gen 5-7 pack still has to be made on a PC). Want to help test? Join the Discord (link at the top of
  this page), say which phone you have, and send the bug report (pause list, BUG REPORT) when something goes wrong.
- Online: 0.8.0 plays with 0.8.0 only (the battles changed). Older versions are turned away with a clear message on
  both sides.
"""


NEW_077 = """New in 0.7.7
------------
- Gen 5-7 abilities: with a Gen 5, 6 or 7 rule set on, the abilities whose effect is in the game now say what they do
  in the summary (before, they all said "No effect with the XD rules." although they have worked since 0.7.1). The
  nine that only matter next to an ally say "Works in double battles only."; the ones that still have no battle code
  say "Its effect isn't in the game yet."
- Galvanize, Liquid Voice, Aerilate and Refrigerate now change the move's type, for the type chart and for the
  same-type bonus too.
- Gen 5-7 moves: the moves the Gen 5-7 pack adds are physical or special by their own category when the physical/special
  split is on (Struggle Bug is special, Flame Charge is physical), also on XG.
- Wonder Guard no longer lets a Shadow move hit through it when the Pokemon holding it is a Shadow Pokemon (a Shadow
  Shedinja; it only comes up with the randomizer or More Shadow Pokemon).
- Feebas: with a Gen 5, 6 or 7 rule set it evolves into Milotic when it levels up holding a Prism Scale (a new item,
  sold at the prize desk with those rules; the scale is used up). In the plain game nothing raises its Beauty, so it
  never evolved.
- Modern types: Fire against Fairy is neutral now (it was resisted).
- Purify Chamber: a crash is fixed.
- A crash on busy scenes with many Ultra Sun / Ultra Moon models (more likely at 4x resolution) is fixed: the game no longer
  stops when a frame's graphics memory is full.
- Closing the game after using the music at normal speed in fast-forward no longer ends in a "stopped" report.
- The start log has one line for the bigger models of the extra-assets layers instead of one line per model.
- The randomizer is explained on the New Game screen: every option and every choice has a description page (long ones
  have several pages: turn them with R / L, or X / Y where those are taken). A Randomizer guide button in the launcher
  (Preset page and Save page) opens "Randomizer guide.txt" from the game folder.
- Sound: the reverb (the echo in caves and rooms) now runs the game's own code instead of a stand-in, so caves and
  rooms sound a little different from 0.7.6.
- Online: 0.7.7 plays with 0.7.7 only (the battles changed). Older versions are turned away with a clear message on
  both sides.
"""


NEW_076 = """New in 0.7.6
------------
- More Shadow Pokemon is now a percentage: Off, 10%, 25%, 50%, 75% or 100% (it replaces A few / Many / All). It
  is the share of the Shadow Pokemon that are possible: a story trainer's own Pokemon turns into a Shadow
  Pokemon (a trainer's Dustox becomes a Shadow Dustox, with the same level, moves and item, and you snag and
  purify it as usual; no other species is swapped in). No species is a Shadow twice in the whole game: a
  Pokemon whose species is a Shadow already (the game's own ones included) is skipped and the trainer's next
  one is used, so 100% is every species the story trainers have that is no Shadow yet. On the USA disc with
  the original Pokemon: 10% makes 12, 25% makes 29, 50% makes 59, 75% makes 88 and 100% makes 117; with the
  randomizer the numbers are those of your code's randomized teams. The New Game screen shows the real number
  for your choice. Each trainer's lead comes first, then the second and third, spread through the story, so a
  trainer can have several Shadow Pokemon and you can snag more than one in a battle (the Snag Machine needs a
  turn to recharge). Mt. Battle and the Colosseums never get Shadow Pokemon. With the randomizer the same rule
  applies to the randomized teams.
- A game you started with A few, Many or All in 0.7.5 stays exactly as it was (a game started with "All" keeps
  its 44).
- A save made with a percentage in 0.7.6 can't be opened by 0.7.5 or older: they say so and change nothing on
  the card. The Shadow Pokemon past the game's own list (more than 44 extra ones: 50% and up) are kept in a
  small extra file next to the save; it goes with the save when you back it up or move it.
- Not yet for those Shadow Pokemon past the game's own list: trading them (PC trade, GBA trade) and online
  battles. The game says why and refuses them.
- Pokemon XG: the Gen 4-7 Pokemon now have their own cries (they used the cry of the Pokemon they stand in for).
- The save info no longer lists "Gen 4 rules" next to a Gen 5/6/7 rule set.
- Online battles are unchanged: 0.7.6 plays with 0.7.5.
- Thanks to everyone who asked for this one.
"""


NEW_075 = """New in 0.7.5
------------
- Online battles: when your Pokemon fainted in a room, the game sent the fainted Pokemon out again instead of
  opening the party menu, until the battle broke. The party menu now opens, is drawn, and refuses a fainted
  Pokemon or one already in battle. (0.5.0 to 0.7.4)
- Online battles: your whole team fights in single rooms (up to six); before, only the first two took part.
  The bag also opens in rooms, and a drawn battle says it was a draw instead of "the connection was lost".
- Online battles: 0.7.5 only meets 0.7.5 (the battles changed). Older versions are turned away with a clear
  message on both sides. A room also says which pack differs (Gen 4 or Gen 5-7) when two players' packs don't
  match.
- Fairy type: with "Modern types" on, the Gen 5-7 Fairy Pokemon and forms (Sylveon, Flabebe, Xerneas, Mega
  Gardevoir...) are Fairy now; before they kept their old type. Without the rule they keep the old types, as
  before.
- Poke Spots: Gen 5, Gen 6 and Gen 7 each add five Pokemon a spot (three common, one rare, one starter), and
  with Gen 7 the Alolan Geodude, Diglett, Sandshrew (Rock), Vulpix, Meowth (Oasis), Rattata and Grimer (Cave).
  Only the generations your playthrough has; a Pokemon already waiting at a spot stays.
- Poke Spots: with Gen 4 and Gen 5-7 Pokemon on, a warning window at every start ("esabapokemondata ... no
  #3") is gone, and the chances add up again (the last Gen 5-7 Pokemon of each spot could never appear). No
  need to make your pack again.
- Alolan Rattata made from your Ultra Sun / Ultra Moon dump was invisible in battle and in the summary; it
  shows now, with the packs you already have.
- Ultra Sun / Ultra Moon packs (press Make again once; the launcher says "out of date", older packs still
  work): the Gen 5-7 Pokemon that evolve by a stone, a trade, a held item or a condition (Sachet, Whipped
  Dream, knowing a move...) evolve the way they should, and the prize desk sells the items they need.
  Spiritomb's face shows through its shell; Magcargo, Dusknoir, Finneon, Umbreon, Dialga and six more have
  their right colours; Munchlax gets its own pictures and can be picked as a starter again.
- Playing online with Ultra Sun / Ultra Moon packs: both players make the pack again, a re-made pack doesn't
  match an older one.
- Double battles with Gen 4-7 moves: moves aim at the right targets (Dark Void puts both foes to sleep, Aura
  Sphere hits one).
- Pokemon XG: the Gen 4 and Gen 5-7 Pokemon show their own faces and PC box pictures (Gothita had Mew's face).
- The opening's Eevee offer: a picture that came out wrong on your PC (a white box) is drawn again, or the
  Pokemon's face is shown.
- Controllers: the launcher shows every controller the PC sees, and "Set it up..." makes a button list for one
  the program doesn't know yet (you press each button once).
- Making the pack no longer says "64 Pokedex pictures are missing" every time (those were empty rows, not
  Pokemon).
- Bug reports (F10) also list the textures in use, to find missing or white pictures.
- Thanks to everyone who tested and reported bugs.
"""


NEW_074 = """New in 0.7.4
------------
- Two copies on one save: starting a second game on a save that is already open now says which save, folder and
  program holds it, and offers "Try again", "End the other copy", "Play without the card" or "Quit". A copy
  that is refused no longer blocks the first one, and a restart that hangs is ended by itself after a minute.
- Long Pokemon names: Gen 5-7 names of 11-12 letters (Fletchinder...) show whole in battle, the party list
  and the summary, not cut at 10 letters.
- The little pop-up at the left edge (new mail, info, a Pokemon ready to purify) no longer shows the Purify
  Poke Ball on top of the mail picture.
- The loudest Gen 4 and Gen 5-7 cries from your Ultra Sun / Ultra Moon dump (Dialga, Giratina...) are
  brought down to about the game's own volume. In Enhanced the sound output also has a soft limiter for
  the loudest peaks (off in Original and Faithful). Packs made before this say "out of date, make again":
  press Make once on the Ultra Sun / Ultra Moon card.
- PC box and party pictures of the Gen 4 and Gen 5-7 Pokemon made from your Ultra Sun / Ultra Moon dump are
  drawn from their own models, so Dialga no longer shows Raikou's picture (same "make again" for older
  packs).
- Ultra Sun / Ultra Moon eyes: the eyes of Zoroark, Zorua, Shuppet and others are drawn properly (same "make
  again").
- Playing online with Ultra Sun / Ultra Moon packs: both players press Make again, a re-made pack doesn't
  match an older one.
- GameCube controller adapter: when it is not found, the launcher and the game's log now say why (in use by
  another program, a wrong driver, not listed by Windows, the library missing), the launcher tries again while
  the Controls page is open and lets go of the adapter while the game runs.
- Save editor: every nature shows its name and what it raises and lowers ("Adamant (+Attack, -Sp. Atk)"), also
  in playthroughs with mods, the randomizer or Gen 4 / Gen 5-7 rules. "Add" finds its template Pokemon in your
  party and PC boxes and accepts a purified former Shadow Pokemon.
- The Custom randomizer starts with "Trainers: moves = natural (by level)".
- Pokemon XG: the Gen 4 pack's unused shop rows are no longer added to XG's shops, and the randomizer
  gives XG's first Shadow Pokemon the moves of their real level. Randomizer codes for Pokemon XD make the
  same game as before.
- With the Gen 4 / Gen 5-7 Pokemon on: Pokemon XG's prize desk now also sells the Gen 4 evolution items
  (with the Gen 4 Pokemon) and, with the Gen 5-7 Pokemon and the Mega Evolution rule on, the Alola Charm
  and the Mega Stones of Pokemon you have caught. The opening's Eevee offer on XG gets Leafeon (Leaf
  Stone) and Glaceon (Ice Stone) as on XD, and with the Gen 5-7 Pokemon, on XD and XG, Sylveon (Eevee +
  Shiny Stone).
- Frame rate above 60: the in-between pictures stop when their time is used up and follow what the sound
  card has queued, so a slow PC should crackle less.
- The sound chip's busiest loops run as hand-written code (about 1.4 times faster, sound unchanged to the
  last bit).
- The graphics-command reading skips re-checking texture memory that nothing wrote to.
- The Linux download is less than a third of its old size (debug information and the old converter are taken
  out; crash reports still name the functions).
- The Ultra Sun / Ultra Moon converter in the download is now only the fast one; the old slow Python one is no
  longer included.
- Developer menu: "give <species> <level> shiny" and "giveshadow" for testing.
- Thanks to everyone who tested and reported bugs.
"""


NEW_073 = """New in 0.7.3
------------
- Save editor (launcher: Save, open a save, Edit save...): change your Pokemon (species, level, moves, IVs, EVs,
  item, nature...), your trainer (name, money, Coupons, play time) and your bag; also Japanese saves. Nothing is
  written until you press "Save changes", and the save as it was goes into the save backups first. A change that
  alters the game marks the playthrough as "cheats used" (no competitive online rooms, no valid speedrun);
  nicknames, names and moving Pokemon around do not. A Pokemon traded from a "cheats used" save says so first.
- Choose your starter (New Game screen, Enhanced): pick any Pokemon your playthrough has instead of Eevee, and with
  "Two starters" a second one. A page with search and a jump per generation opens after the name entry. A chosen
  starter marks the playthrough as "cheats used".
- Gen 4 Pokemon made from an Ultra Sun / Ultra Moon dump get their own faces and cries (Leafeon no longer shows
  Umbreon's face, Cranidos no longer cries like Wartortle). The launcher says "out of date, make again": press Make
  once on the Ultra Sun / Ultra Moon card (about 10 minutes).
- Abilities and moves: Illusion, Delta Stream's strong winds, Sky Drop (with its rules: it fails on Flying types,
  Pokemon of 200 kg or more and behind a Substitute), Phantom Force / Shadow Force can't be hit while gone, a wild
  Pokemon with Wimp Out or Emergency Exit runs away, and Imposter shows the copied Pokemon.
- New setting "Controller in the background": a controller keeps working while the game window is not in front
  (off by default; controllers only, never the keyboard).
- Smoother sound above 60 frames a second on slower PCs.
- Linux: the GameCube controller adapter library comes with the download.
"""


NEW_072 = """New in 0.7.2
------------
- Fixed: the game stopped when entering Kaminko's House (and could stop in other busy scenes). It hit every 0.7.1
  player, with or without extra models.
- Fixed: a missing name no longer crashes shops, item use, evolution or battle messages; it shows "????" instead.
- Fixed: "can't load or save" after making the Battle Revolution models in a playthrough with Gen 5-7 Pokemon (the
  save check no longer looks at picture numbers; nothing in the save had changed).
- Fixed: bug reports no longer contain the Windows user name (also with a portable game folder, or a disc on
  OneDrive, the Desktop or Downloads).
- Fixed: "????" items with the randomizer on Pokemon XG. New randomizer codes only give real items on XD too; old
  codes still give exactly the same game.
- Fixed: making the Ultra Sun / Ultra Moon pack works again with an XD disc in .rvz, .gcz, .wia or .ciso format.
- Fixed: making the Gen 5-7 pack no longer fails as a whole when some Pokedex pictures can't be drawn (they show
  "?" and are counted; making the pack again fills them in).
- Fixed (Linux): the language pack, Gen 5-7 pack and other helpers no longer fail with "exit code 127".
- Fixed: updating from a very deep folder on Windows; a Colosseum save import or GBA trade no longer loses Strategy
  Memo entries.
"""


NEW_071 = """New in 0.7.1
------------
- Runs better on weaker PCs: threads that only wait now sleep, the sound held back after a stutter shrinks back
  sooner (so sound stays in step with the picture), less work in the graphics translation and the cutscene video,
  and the sound chip about 20 percent faster (the sound is bit for bit the same). The log says at start-up whether
  this PC's graphics were prepared by the launcher.
- Fewer freezes in the first battles: the launcher prepares the graphics the Battle Revolution models need too.
- Hidden abilities in the Gen 5, 6 and 7 rule sets: a wild Pokemon at a Poke Spot has it 1 time in 20, and the
  Ability Patch from the Mt. Battle prize desk gives any Pokemon its hidden ability.
- More abilities: Unnerve, Cursed Body, Harvest, Cheek Pouch, Imposter, Infiltrator (also past a Substitute),
  Corrosion, Dancer, Wimp Out and Emergency Exit (your own side), Power Construct, RKS System (17 Memories at the
  prize desk). Two-turn and trapping moves: Freeze Shock, Ice Burn, Geomancy, Phantom Force, Shell Trap, Beak Blast,
  Thousand Waves, Spirit Shackle, Anchor Shot. Not yet: Illusion, Sky Drop, Delta Stream's weather.
- Gen 5-7 Pokemon also work on Pokemon XG.
- A cheat menu (Enhanced): switch on "Enable cheats" in SETTINGS, then F5 (or hold L + R and press START) opens it:
  catching, EXP multiplier, money, items, Rare Candies, shiny chance, perfect IVs / EVs, no damage, win battles,
  instant purification. A save that used cheats is marked; it can't join competitive online rooms.
- The Ultra Sun / Ultra Moon converter is now built into the program: about 3 times faster and uses far less memory.
- A decrypted digital copy (.cia) of Ultra Sun / Ultra Moon works like a cartridge dump.
- Nintendo's GameCube controller adapter is found (Windows needs the same driver Dolphin uses).
- Mods can add up to 4096 new Pokemon, moves and items each (was 1024).
- Fixed: a crash at New Game when both the Battle Revolution and the Ultra Sun / Ultra Moon models were made;
  new Pokemon showing blank (no name) with Gen 5-7 and the Fairy type both on; Gen 4 Pokemon missing their
  Ultra Sun / Ultra Moon models and a very long "check your mods" box; endless restarts when a New Game's
  Pokemon could not be loaded (XG); a plainer message when an antivirus removed the game's program;
  Pokedex pictures no longer caught mid-blink.
"""


NEW_070 = """New in 0.7.0
------------
This is the big one. Parts that need a game disc or dump of your own are marked.
New:
- Gen 5, 6 and 7 Pokemon (314 of them, Victini to Zeraora), made from your own Pokemon Ultra Sun / Ultra Moon (3DS)
  dump: species, moves (261 new ones), abilities (about 110 new ones), cries, models and round face pictures. Alolan
  forms, Mega Evolution (a Z button row in the move menu; Mega Stones at the Poke Coupon desk) and Primal Groudon /
  Kyogre. Battle forms change in battle (Aegislash, Mimikyu, Wishiwashi, Minior, Darmanitan, Meloetta, Greninja).
  Not everything is complete: some new abilities and moves say so in their text, and Z-moves only do damage.
- Pokemon Ultra Sun / Ultra Moon models can also be used for the Gen 1-4 Pokemon, and the Gen 4 Pokemon can be made
  from that dump alone (no Battle Revolution disc needed). Gen 4 moves, abilities and items now show in French, German,
  Italian, Spanish and Japanese too.
- Rule sets on the New Game screen and in online rooms: XD, Gen 4, Gen 5, Gen 6, Gen 7 (each with its generation's
  numbers and mechanics), the Pokemon generations you want, and "Looks" (which models to show: XD, Battle Revolution or
  Ultra Sun / Ultra Moon, in your own order, with a pick per Pokemon). Each player sees his own Looks online.
- Pokedex (Enhanced): the PDA's Strategy Memo opens a real Pokedex for all 807 Pokemon: list, details, stats, moves,
  evolutions, where to find each one (Poke Spots, Shadow Pokemon, trainers) and Ultra Sun / Moon entry texts. Original
  keeps the game's own Memo.
- Native-looking menus: SETTINGS in the field menu looks like the bag, the title SETTINGS like OPTIONS, the EXTRAS
  box, the New Game window, the MODS page (switch on / off, pick up and move), a mod's question as a person talking.
- Battle replays: keep your battles (setting), play them back with Space (pause), [ and ] (speed), a replay bar and a
  free camera you can move while it plays. Online battles save a file on both PCs too.
- Online formats: six formats, Sleep clause, team preview, a battle clock, and plain refusal screens that say why a room
  cannot be joined. 0.6.1 players can still join a classic room.
- More Shadow Pokemon (New Game option, Enhanced): Off / A few / Many.
- Modding is much bigger: new moves, abilities and battle rules without code, sounds, textures and music, scripts
  (now Luau), stories and bigger Pokemon / move / item lists, a check-and-pack page in the launcher, and "Reload mods"
  to see changes without restarting. The Modding Guide and a guide for AI helpers are in the public repository.
- Smoother and faster: the graphics work is cheaper, fast-forward is lighter, fast-forward can keep the music at
  normal speed, frame rates above 60 and optional FXAA / MSAA / texture filtering (all off by default).
- Start options (--disc, --fullscreen, --data-folder, --save, --no-launcher...) and a clear choice of where your data
  is kept.
- Japanese text for all of the port's own screens (machine-made: corrections welcome).
Fixed:
- The thin grey line down the battle menu in widescreen.
- A rare crash while taking a save picture, and the picture maker for the launcher's icons no longer stops on a model that loads late.
Also: a battle rule that sets a level cap (rule sets, mods) never changes your real Pokemon's level or experience.
"""

NEW_061 = """New in 0.6.1
------------
New:
- Gen 4 Pokemon and the Gen 4 rules are now two separate choices: you can have the Gen 4 Pokemon (made from your own
  Battle Revolution disc) without the Gen 4 rules, and with the rules off the Gen 3 abilities work as before.
- Gen 4 Pokemon also work in Pokemon XG.
- A Performance option (Settings) for weaker PCs.
- Smoother play on weak PCs: the sound chip now runs on its own thread.
Fixed:
- Magmortar's colours: its body was all red. Re-make the Battle Revolution models in the launcher (Extra assets says
  "Out of date: make again").
- Deoxys was invisible with the Spanish language pack. Re-make the language pack in the launcher (Extra assets says
  "Out of date: make again").
"""

NEW_060 = """New in 0.6.0
------------
New:
- Pokemon XG (the fan romhack) is supported: play it from your own XG disc, with the randomizer, the challenges and
  online XG-to-XG battles and trades.
- Japanese language pack: build it from your own Japanese disc (Extra assets in the launcher) and play the game in Japanese.
- Japanese and European save import: saves from Dolphin or a GameCube memory card can be brought in (the Save page).
- Discord presence: if the Discord app is running, it shows what you are playing and for how long. It is a setting and is
  on by default.
- The port's own code is now under the MIT license (earlier releases stay CC0).
Fixed:
- Online double battles: the host can choose moves for both Pokemon again.
- Japanese name entry: the name now shows once, on its boxes.
- Pokemon XG: trainers judge their benched Pokemon the same way XG does on Dolphin.
- Pokemon XG: a Pokemon with Download no longer freezes the game when it comes out.
- The weather tint (Sunny Day and the others) now covers the whole picture in widescreen.
- The first picture after pausing the game is no longer sometimes black.
"""

NEW_05X = """New in 0.5.6
------------
- Fixed the game closing by itself at the start of some battles in randomizer games, when a trainer's Pokemon knew Conversion.
- Fixed the title screen never appearing (only clouds) when a language pack (Spanish, French, German, Italian) and the Gen 4 rules were both on;
  if a title ever fails to appear, the loading screen now says so after about 25 seconds.
- Fixed black ground (grass, paths, battle floors) when Resolution is set to Match the window and the window's height isn't a multiple of 5.
- Fixed the lightning at Kaminko's house.

New in 0.5.5
------------
- Mac: the launcher no longer closes right after opening when you have a save (it opens normally now).
  It also keeps a log file now.
- The Strategy Memo's cry screen shows the right waveform for every Pokemon (some showed none, or another
  Pokemon's).
- Mac: the first-run report no longer reports false problems when Apple's developer tools are not set up.
- Mac players: approve the new version once in System Settings > Privacy & Security > Open Anyway.

New in 0.5.4
------------
- Linux and Mac: the game no longer crashes when a Pokemon levels up and learns a new move while it
  already knows four (the "forget a move" screen). Windows was not affected.
- The loading screen could stay stuck after "Restart into ..." (the game never got past the title menu). The
  restart now presses NEW GAME again if the game did not take it, and hands the title over to you with a short
  note if it still does not start.
- A folder name with accents or other non-English letters (for example "Diagnostico" with an accent) no longer
  breaks creating the language pack or starting the game from that folder. Needs Windows 10 version 1903 or newer.

New in 0.5.3
------------
- Online battles: fixes the two PCs showing different stages and then drifting apart after the first turn
  (a "desync"). Both now agree on the arena and the random numbers before the battle starts, and the
  Pokemon are checked to be the same on both sides.
- Online battles: rooms with one Pokemon per side (singles) now really fight singles.
- Online battles: the friend who joins no longer sees the battle menus piled up in the middle of the screen
  with the widescreen edge menus on.
- Online battles: a save made with the randomizer or the Gen 4 rules can now host a room.
- Online battles: a loading screen (with the music) now covers the short time while the lobby's menus
  are pressed for you, so button mashing can no longer disturb it. It gives up and lets go after 90 seconds.
- Preparing the game for your PC (shaders and pictures) now runs hidden in the background, says so in
  plain words in the launcher, and is safe to interrupt: closing the launcher stops it, and the next
  start picks up cleanly. You can press Play while it is still working.
- Updater: a copy in a flat folder (as the old 0.4.0 download unpacked) is now offered a proper player
  folder beside it, and a game kept inside OneDrive or another synced folder gets a hint to move it.

New in 0.5.2
------------
- Online battles: making a room with the Gen 4 rules now offers "Restart into the room" (0.5.1 said a
  restart could not fix it and only offered Back).
- Linux: fixes "Could not place the game's memory at its GameCube addresses", which stopped about every
  second start on newer Linux versions (2024 and later, e.g. Arch).

New in 0.5.1
------------
- Fixes the quick black flashes some players saw every second or two while playing 0.5.0 (caused by the
  new save pictures in the save list).

New in 0.5.0
------------
- Online friend battles (VS MODE): one of you makes a room, the other types its code. Both PCs run the
  battle and only the button presses travel, encrypted, straight between the two PCs (no server of ours).
  Teams: a preset, your own save's party or PC boxes, or any Pokemon you pick; the host chooses the rules
  (Classic / Gen 4 / modern types), Shadow Pokemon on or off, and the levels. If your router does not let the
  two PCs connect, the game says so.
- Online trading with friends: at the Pokemon Center PC in the story and from ONLINE on the title screen.
  Every Pokemon is checked before it is offered; both of you say Yes before anything changes; a dropped
  connection changes nothing. Pokemon that evolve by trade evolve in the game's own scene.
- Modern types (New Game option): the Fairy type and the later type chart.
- Randomizer: randomize the starter (random, pick 1 of 3, or the Eevee family).
- Other languages: German, French, Italian and Spanish from your own PAL disc (Extra assets
  page, then Language on the Play page). The port's own texts in French, German, Italian and Spanish are
  machine-made: corrections are welcome.
- Launcher: import saves from Dolphin / GameCube, trade with a Game Boy Advance save, import a Colosseum
  save; every page works with a controller (Steam Deck).
- HD texture packs (Dolphin-style), a speedrun timer, skipping the logo movies and play statistics
  (battles, bosses, time; caught / snagged / purified counts and steps are NOT done yet).
- The port's own screens look like the game's, with a loading screen. New Game and the save picker restart
  straight into the playthrough. The physical/special split is chosen per playthrough. The in-game
  SETTINGS page has a 60 fps row. Leafeon and Glaceon have full-body pictures in the Eevee offer.
- Fixed: the crash in the Eevee offer with Leaf Stone / Ice Stone (Gen 4); the battle menu in widescreen;
  black pictures in the launcher; menus that ran too fast on high-refresh monitors; B now backs out of the
  New Game setup screen.

Older versions (0.4.2 and before)
---------------------------------
The full history is on the GitHub releases page: """ + RELEASES_URL + """
"""


def new_in():
    return NEW_0912 + chr(10) + NEW_0911 + chr(10) + NEW_0910 + chr(10) + NEW_099 + chr(10) + NEW_098 + chr(10) + NEW_097 + chr(10) + NEW_096 + chr(10) + NEW_095 + chr(10) + NEW_094 + chr(10) + NEW_093 + chr(10) + NEW_092 + chr(10) + NEW_091 + chr(10) + NEW_090 + chr(10) + NEW_0817 + chr(10) + NEW_0816 + chr(10) + NEW_0815 + chr(10) + NEW_0814 + chr(10) + NEW_0813 + chr(10) + NEW_0812 + chr(10) + NEW_0811 + chr(10) + NEW_0810 + chr(10) + NEW_089 + chr(10) + NEW_088 + chr(10) + NEW_087 + chr(10) + NEW_086 + chr(10) + NEW_085 + chr(10) + NEW_084 + chr(10) + NEW_083 + chr(10) + NEW_082 + chr(10) + NEW_081 + chr(10) + NEW_080 + chr(10) + NEW_077 + chr(10) + NEW_076 + chr(10) + NEW_075 + chr(10) + NEW_074 + chr(10) + NEW_073 + chr(10) + NEW_072 + chr(10) + NEW_071 + chr(10) + NEW_070 + chr(10) + NEW_061 + chr(10) + NEW_060 + chr(10) + NEW_05X


def known_issues(system):
    return """Known issues in this build
--------------------------
- Timing is a few frames off the GameCube in some loads and scene starts (not visible in normal play;
  it matters for speedruns). The "Original" preset is not yet frame-exact.
- Sound is very close to the GameCube, but not bit-for-bit identical.
- Widescreen (an improvement, off in Original): people standing in the wide side areas keep still until
  they come back into the middle (the GameCube never animates them there); some lists and popups don't
  move to the sides yet. Please press F10 when something looks wrong.
- Rarely, a new game can get stuck at the HQ Lab when Professor Krane should hand over the Snag Machine. If it
  happens to you, press F10 right there and send the report.
- Japanese pack: the trainer's name entry is checked, the Eevee nickname entry has not been looked at yet.
- A few options in the Settings page are marked "doesn't work yet" (Anti-aliasing, Texture filtering, Original fog
  and glow, Battle speed, Run button, Fix original bugs, Purification speed): they are planned and do nothing so far.
"""


def to_markdown(text):
    """Plain Read me text as Markdown for the GitHub page: a line underlined with --- or === becomes a heading."""
    lines = text.rstrip(chr(10)).split(chr(10))
    out = []
    i = 0
    while i < len(lines):
        if i + 1 < len(lines) and re.fullmatch(r'[-=]{4,}', lines[i + 1]) and lines[i].strip():
            level = '##' if lines[i + 1][0] == '=' else '###'
            out.append(level + ' ' + lines[i])
            i += 2
            continue
        out.append(lines[i].replace('<', '&lt;').replace('>', '&gt;'))
        i += 1
    return chr(10).join(out) + chr(10)


def mac_block():
    """The shared sections as they go into the Mac Read me (between its own status text and its system notes)."""
    return presets() + chr(10) + howto('mac') + chr(10) + new_in() + chr(10) + known_issues('mac')


MAC_MARK_BEGIN = '=== SHARED TEXT BEGIN (made by tools/readme_text.py --write-mac; do not edit here) ==='
MAC_MARK_END = '=== SHARED TEXT END ==='


def write_mac():
    text = open(MAC_README, encoding='ascii').read()
    block = MAC_MARK_BEGIN + chr(10) + mac_block().rstrip(chr(10)) + chr(10) + MAC_MARK_END
    if MAC_MARK_BEGIN not in text:
        sys.exit('The Mac Read me has no shared-text markers yet: add the BEGIN and END lines where the block belongs.')
    text = re.sub(re.escape(MAC_MARK_BEGIN) + r'.*?' + re.escape(MAC_MARK_END), lambda m: block, text, flags=re.S)
    with open(MAC_README, 'w', encoding='ascii', newline=chr(10)) as f:
        f.write(text)
    print('wrote', MAC_README)


GUIDE_MD = os.path.join(ROOT, 'docs', 'RANDOMIZER_GUIDE.md')
GUIDE_TXT = os.path.join(ROOT, 'docs', 'RANDOMIZER_GUIDE.txt')


def guide_text():
    """docs/RANDOMIZER_GUIDE.md as the plain text the players get ("Randomizer guide.txt": next to the Read me and in game/,
    opened by the launcher's Randomizer guide button). The .txt in docs/ is made by:  python tools/readme_text.py --write-guide"""
    import textwrap
    raw = []
    for line in open(GUIDE_MD, encoding='ascii').read().split('\n'):
        line = line.rstrip()

        if raw and line.strip() and raw[-1].strip() and not line.startswith('#') and not raw[-1].startswith('#') \
                and not re.match(r'\s*- ', line):
            raw[-1] += ' ' + line.strip()
        else:
            raw.append(line)
    out = []
    for line in raw:
        line = re.sub(r'`([^`]*)`', r'\1', line)
        line = re.sub(r'\*\*([^*]+)\*\*', r'\1', line)
        line = re.sub(r'(?<![\w*])\*([^*\n]+?)\*(?![\w*])', r'\1', line)
        m = re.match(r'(#+) (.*)', line)
        if m:
            title = m.group(2)
            under = {1: '=', 2: '-', 3: '~'}[min(len(m.group(1)), 3)]
            out += ['', title, under * len(title), '']
            continue
        m = re.match(r'(\s*)(- +)?(.*)', line)
        indent, bullet, body = m.group(1), m.group(2) or '', m.group(3)
        if not body:
            out.append('')
            continue
        out += textwrap.wrap(body, 100, initial_indent=indent + bullet, subsequent_indent=indent + ' ' * len(bullet)) or ['']
    return re.sub(r'\n{3,}', '\n\n', '\n'.join(out)).strip('\n') + '\n'


def write_guide():
    with open(GUIDE_TXT, 'w', encoding='ascii', newline='\n') as f:
        f.write(guide_text())
    print('wrote', GUIDE_TXT)


def android_readme(version='0.8.0'):
    """The Read me for the Android test build (an APK; docs/ANDROID.md). Plain ASCII."""
    return """Pokemon XD PC """ + version + """ - Android (TEST BUILD)
=====================================================

This is a first test build of the port for Android phones, tablets and BlueStacks. It plays the same game as
the PC version, with touch buttons. It may still have problems; your reports help (see the end).

What you need
-------------
- Android 9 or newer (64-bit phone or tablet, or BlueStacks 5 with a "Pie 64-bit", Android 11 or Android 13
  instance). About 3 GB of free memory and 4 GB of free storage. A fairly recent phone is best.
- Your own disc image of Pokemon XD: Gale of Darkness (USA): an .iso, .gcm or .rvz file. The game is not
  included and never will be. Copy the file to the phone (any folder, Downloads is fine).

Installing
----------
1. Download "Pokemon-XD-PC-""" + version + """-android.apk" from the releases page:
   """ + RELEASES_URL + """
2. Open the file. Android says it may not install apps from this source: tap Settings, switch on "Allow from
   this source", go back, and tap Install. (The words differ a little on each phone: it is Android's own
   "install unknown apps" permission, which belongs to the app you opened the file with, for example your
   browser or file manager.)
3. Google Play Protect may say the app is unknown or ask to scan it. The app is not in the Play Store; tap
   "More details" and "Install anyway" (or "Scan app" and then install). Nothing is wrong: it only means
   Google has not seen this app before.
4. Open "Pokemon XD". Updates later: the launcher asks (once) if it may look for updates, and then offers a new
   version with its notes; you confirm, Android asks again, and the app is replaced. Your saves and settings stay.

First start
-----------
The app asks three things, one at a time: choose your disc image (Android's file window opens: find the file;
it is read where it is, not copied), the app checks it (about a minute the first time), and a page explains
the touch controls. Then choose Original (exactly the GameCube game) or Enhanced (the port's improvements).
Then press Play.

Playing
-------
- The GameCube buttons are on the screen. Touch the pause button (two bars) for the game's SETTINGS, and
  BUTTONS there to move or resize the touch buttons. The Controls page of the launcher has the layouts.
- A Bluetooth or USB controller works too; the touch buttons then hide.
- The launcher's pages (Disc, Preset, Settings, Controls, Mods, Save, Reports) are the same as on the PC.
  Scroll by dragging with a finger.
- The launcher turns with the phone: held upright it is one column with a menu button for the pages; held sideways it
  has the page list on the left. The game itself always plays sideways.

Where things are kept
---------------------
- Saves, settings and logs live inside the app's own storage, which other apps and file managers cannot see.
  To take a copy out: launcher, Save page, choose the save, Export...: Android's window asks where to put the
  file. To bring a save in (from a PC, Dolphin or another phone): Save page, "Import a save...".
- Uninstalling the app deletes everything inside it: export your saves first.
- Mods: copy a mod's .zip to the phone, then Mods page, "Add a mod (.zip)...".
- Extra assets (the Gen 4 / battle-model packs and other made-from-your-disc packs): the converters run only on
  a PC. On a PC make the pack with the PC launcher (Extra assets page), zip the pack's folder from the data
  folder's extra_assets, copy the zip to the phone, and on the Extra assets page choose "Use a pack from a PC
  (.zip)...".

Problems and reports
--------------------
If the game stops, crashes or looks wrong, it saves a report by itself. Open the launcher, Reports page: the
list shows them. "Save my last play session..." (or Export on a report) writes a zip where you choose, hiding
your user name. Nothing is ever sent anywhere: you send the zip yourself, on the Discord (""" + DISCORD_URL + """) or the
releases page. Please also tell us: your phone or tablet model, the Android version, how much memory it has,
which graphics chip if you know, and what you did just before.

On BlueStacks 5 (Windows)
-------------------------
1. Make a new instance of type "Pie 64-bit" (or Android 11 / 13): Multi-instance Manager, New instance, Fresh
   instance. The older "Nougat" instances cannot install this app.
2. Instance settings: Graphics renderer "Vulkan" (or "Vulkan & OpenGL"; if the game does not start, try
   "OpenGL"); Performance: at least 4 CPU cores and 4 GB of memory.
3. Drag the .apk file onto the BlueStacks window (or Ctrl+Shift+B, "Install apk"). It installs like on a phone.
4. Put the disc image where the instance can see it: BlueStacks side toolbar, "Media Manager", "Import from
   Windows", choose the .iso. In the app's file window look in the instance's Pictures, Documents or Download
   folder (BlueStacks puts it in one of them).
5. Use the mouse as a finger. A keyboard or a controller attached to the PC may work through BlueStacks'
   own key mapping; the touch buttons are always there.

Not working yet on Android
--------------------------
- Making extra packs on the phone itself (use a PC and copy, above).
- The Colosseum import and the GBA link pages are not tested on phones.
- Vibration, and a few touch-button details (some screens may not hide the buttons).
- Only the arm64 and x86_64 builds exist; 32-bit phones are not supported.
"""


def android_release_lines(version='0.8.0'):
    """The lines about Android for the release text (a TEST build, in a file of its own)."""
    return """Android (TEST build)
--------------------
- New: Pokemon XD PC for Android phones and tablets: one file, "Pokemon-XD-PC-""" + version + """-android.apk"
  (arm64 and x86_64). The same launcher, touch buttons, a controller, saves, mods and settings as on the PC.
  This is a first test: please report what you find.
- You need your own disc image on the phone. The app is not in the Play Store: allow "install unknown apps" for the
  app you open the file with, and tap "Install anyway" if Play Protect asks.
- Works with Android 9 and newer, and in BlueStacks 5 on a 64-bit instance (Pie 64-bit, Android 11 or 13).
- The app updates itself the same way the PC version does: it asks, shows what is new, and Android asks you to
  confirm.
"""


if __name__ == '__main__':
    if '--write-guide' in sys.argv:
        write_guide()
    elif '--check-guide' in sys.argv:
        ok = os.path.isfile(GUIDE_TXT) and open(GUIDE_TXT, encoding='ascii', newline='').read() == guide_text()
        print('guide: ok' if ok else 'guide: docs/RANDOMIZER_GUIDE.txt is out of date: python tools/readme_text.py --write-guide')
        sys.exit(0 if ok else 1)
    elif '--write-android' in sys.argv:
        out = sys.argv[sys.argv.index('--write-android') + 1]
        ver = sys.argv[sys.argv.index('--version') + 1] if '--version' in sys.argv else '0.8.0'
        with open(out, 'w', encoding='ascii', newline=chr(13) + chr(10)) as f:
            f.write(android_readme(ver))
        print('wrote', out)
    elif '--write-mac' in sys.argv:
        write_mac()
    else:
        print(mac_block())
