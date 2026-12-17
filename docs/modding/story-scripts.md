# Story and event scripts
> Early version: the format can still change.

**What this page covers:** how to change the game's story: what people say and do, cutscenes, doors, flags, battles, gifts and new rooms. It
describes the story tool, the text format of a room script, the functions a Luau script can call from the story, and the limits.
Story scripts, new rooms and the story functions belong to XD's script engine. In a mod that also names Colosseum, keep them in `games/xd/`
(see [two-games.md](two-games.md)). They are not available on Pokémon XG.

## What a room script is

Every room in the game has a **script**: a small program that runs what NPCs say, cutscenes, doors, flags and
battles in that room. The game calls the format "Tiga" bytecode. It is not human-readable. The story tool turns it
into a text file (`.xds`) you can edit, and turns your text back into the game's bytes.

Scripts are game data. The tool reads them from **your** disc and writes them to a scratch folder. Never put an
extracted or decompiled script in a mod you share, and never commit one to a repository. See
[sharing.md](sharing.md) for how to share a story mod safely.

## What is available

| Step | Command | State |
|---|---|---|
| Extract every room script from your disc | `extract` | Available |
| Turn a script into text | `decompile` | Available |
| Turn text back into a script | `compile` | Available |
| Prove the round trip on the whole disc | `selftest` | Available. 235 of 235 scripts come back byte for byte |
| Edit one script and check it parses back | `edittest` | Available |
| Write a mod folder from edited text | `mod` | Available |
| Read a mod's scripts back and report mistakes | `check` | Available |
| Run an edited script in the game | | Available |
| New message text in a room | `text @name` | Available. Only in rooms that have a text bank |
| Change the "common script" (shared by all rooms) | `mod` (a `script common_script` text) | Experimental. Installed from `common_script/` in the mod: see "The common script" below |
| Flags of your own, with names, saved in the normal save | `flag @name` | Experimental. Tested in the game: set, saved, continued |
| New rooms (a copy of an existing room with a script of its own) | `newroom`, `floor @name` | Experimental. Tested in the game: warp in, the room loads, warp back, saved |
| Lua called from a script | `lua "name" a b c` | Experimental. Tested in the game: the script asks a mod's Lua function and uses the answer |
| Trainer battles, items and Pokémon gifts from a script (and from Luau) | `trainer_battle`, `give_item`, `give_pokemon`, `battle_won` | Experimental. See "Battles, items and gifts" below |
| Wild battles and Shadow Pokémon gifts from a script (and from Luau) | `wild_battle`, `give_shadow_pokemon` | Experimental. See "Wild battles and Shadow Pokémon" below |
| Safari battles (Ball / Bait / Rock / Run, your own Pokémon not shown), money from a script | `safari_battle`, `safari_result`, `money`, `pay` | Experimental. See "Safari battles and money" below. The Safari Zone example mod uses them |
| P*DA mail from a mod (shown in the MAIL list like the game's own, kept in the save) | `send_mail`, `mail_received` + a data file's `"mails"` | Experimental. See "P*DA mail" below. The Safari Zone and the Battle Tower use it |
| Text in rooms that have no text bank (77 rooms) | `text @name` | Experimental. The mod ships `texts/<room>.json`, the game adds a bank to the room |
| People, zones, chests, music and doors in a room | `person @name`, `zone @name`, `mod --objects` | Experimental. Works in the game (a person, an area zone and a chest): [story-objects.md](story-objects.md) |
| Names for the game's own flags and variables | `flag game.NAME` | Experimental. A names file that can grow; in `.xds` only the code-named flags so far, in Luau about a thousand (see [lua-names.md](lua-names.md)) |

`person @name` and `zone @name` are two more words of the script text, for people and area zones added by an `objects/<room>.json` file: see [story-objects.md](story-objects.md).

`song @name` is one more word: it stands for the number of a **song your mod adds** (`sounds/songs.json`, see [music-and-sound.md](music-and-sound.md) "Adding a NEW song"),
for the command that starts a sound (`Sound.openPlay <number> ...`). The number is filled in when the game starts. A room's own music is set
in `objects/<room>.json` (`"music": { "bgm": "<song name>" }`) and needs no script. Without the mod, the number points at nothing and the song is not played.

The tool is a Python program in the repository, `tools/story/xdscript.py`. Run it with `python -I`.

```
python -I tools/story/xdscript.py extract   <disc> <outdir>
python -I tools/story/xdscript.py decompile <script.bin> <out.xds> [--disc <disc>]
python -I tools/story/xdscript.py compile   <in.xds> <out.bin>
python -I tools/story/xdscript.py mod       <in.xds>... --out <mod folder> --name <mod id> --disc <disc>
python -I tools/story/xdscript.py check     <mod folder>
python -I tools/story/xdscript.py check     <mod folder>
python -I tools/story/xdscript.py selftest  <disc> [workdir]
python -I tools/story/xdscript.py edittest  <disc> [workdir]
```

- `extract` writes one `<room>.bin` per room script, plus `common_script.bin` and a `manifest.tsv`.
- `decompile` with `--disc` shows message text as comments next to the message numbers, and also on the call lines (`Menu.winMsgOpenField(preset40, 50405, 1, 0)  text 50405: "..."`). With `--tool <xd_data_mods.exe>` too it shows the names of items and Pokémon next to their numbers (`Hero.scriptAddItem(4, 1)  = item POKé BALL`).
- `mod` writes a ready mod folder (`mod.json` and `fsys/<room>.fsys/#N.bin`) from your edited `.xds` files. Each room can
  be changed by one `.xds` file per mod.
- Write the extracted files under a scratch folder, **never** inside the repository.

## The `.xds` text format

One instruction per line. `;` starts a comment. A file has a header, tables, and functions.

```
xds 1
script D1_labo_B1            ; the room this script belongs to
ftbl_id 0x30042306           ; keep as is

func preprocess              ; a function; it runs until the next func
    line 97
    push.str "hello"         ; strings are written inline
    method G.fncPrintf       ; a command: Class.method
    pop 1
  L1:                        ; a label (any name)
    jz L1
    call modify_floor        ; call another function by name
    return
```

- The script is a **stack machine**: push the arguments, then call a method. The argument pushed *last* is the first
  argument (for class methods, the object).
- After each `method` line the decompiler adds a comment showing the call with its arguments when they are plain
  pushes, for example `method People.setDisp  ; People.setDisp(gvar1, 0)`.
- Instructions you will meet: `push.int`, `push.float`, `push.str`, `push.vec`, `push.people`, `load` / `loadref` /
  `store`, `pop`, `reserve`, `call`, `jmp`, `jz`, `jnz`, `method`, `return`, `end`.
- Method names (`People.setDisp`, `Menu.winMsgOpenField`, ...) are hints taken from the decompilation's function
  names. There are 24 classes and about 500 methods. A name like `Class.m0x1f` always works for a raw method id.
- Global variables of a script have no names on the disc; `decompile --gvar-names` makes guessed ones (`gvarname`, see "Names for a script's own variables" below). Without it they stay `gvar N`.
- Story flags: about a thousand have names in Luau ([lua-names.md](lua-names.md)); in a `.xds` file only the ones named by the game's
  code can be written by name so far (964 is story progress: `flag game.STORY_PROGRESS` where a flag number goes). Those names are in
  `games/xd/data/story_flag_names.txt`; the decompile shows `= game.NAME` next to a flag number it knows. The rest: write the number.

### Editing

You can change numbers, strings and jumps, add or remove lines, and add new functions (anything after a new
`func name` line). Add new `global`, `people` and `array` lines at the end of their lists. The compiler rebuilds the
tables and recomputes every size. It reports the line of an error, and unknown labels, functions and methods.

### New message text

A story mod can declare its own message texts in the `.xds` file and use them by name (in **every** room: rooms that have no text bank
get one from the mod, see "Rooms with no text bank" below):

```
text @machine_greeting "{07 00}Story mod says hello!{00}Want to use the HEALING MACHINE?"
...
    push.int @machine_greeting
```

The `mod` command gives them message numbers and adds them to the room's text bank.

### Rooms with no text bank
77 rooms of the game have no text of their own. A mod can still give them words: when the tool finds `text @name` in the script of such
a room, it writes **`texts/<room>.json`** instead of a changed copy of a bank (so the mod holds only your own words, no game data):

```json
{ "texts": { "900000": "{07 00}Hello from a room with no bank!{02}" } }
```

When the mods load, the game makes a text bank of those words and adds it to the room's archive (a new file inside it, the way the game's
own rooms with text have one). The numbers start at 900000: no bank of the game uses numbers that high, so yours never clash with the
game's. The bank takes its font and language from a bank of the game's rooms. One language per mod today (the one the words are in).
Rooms your mod adds with `newroom` work the same. The log says `Text of the room "..." ... a new text bank`.

## Make your first story mod

You will change the healing machine in the lab's first floor (room `D1_labo_1F`; the machine is in the room left of the
main hall). Two things change: the machine's question gets new words, and a new function you write shows a new line
before it. Your own disc gives the script; nothing of the game goes into the repository. `<disc>` is your own ISO and
`<work>` is any scratch folder outside the repository.

**1. Get the script as text.**

```
python -I tools/story/xdscript.py extract   <disc> <work>/bins
python -I tools/story/xdscript.py decompile <work>/bins/D1_labo_1F.bin <work>/D1_labo_1F.xds --disc <disc>
```

Open `D1_labo_1F.xds`. The function `tako_machine` is the machine. Its first `push.int 50405` has a comment with the
question the machine asks today.

**2. Declare two new lines of text.** Put them before `func preprocess`, then use the first one in place of `50405`:

```
text @machine_greeting "{07 00}Story mod says hello!{00}Want to use the HEALING MACHINE?"
text @bonus_line "{07 00}This line is new: a function the{00}mod added to the room's script.{02}"
...
    push.int @machine_greeting          ; was: push.int 50405
```

`{07 00}` starts a message window, `{00}` is a line break, `{02}` waits for a button. (More control codes:
[change-data.md](change-data.md).)

**3. Add a function** at the very end of the file. A message window opens with `Menu.winMsgOpenField` and closes with
`Menu.winMsgCloseField`, as in the machine's own code:

```
func bonus_line
    reserve 0
    push.int 0
    push.int 1
    push.int @bonus_line
    loadref preset[40]
    method Menu.winMsgOpenField
    pop 4
    push.int 1
    loadref preset[40]
    method Menu.winMsgCloseField
    pop 2
    cleartop 0
    return
```

Then call it as the first line of `tako_machine`, right after `reserve 2`:

```
    call bonus_line
```

(`tools/story/examples/healing_machine.py` makes exactly these edits to your decompiled file, for a repeatable test:
`python -I tools/story/examples/healing_machine.py <work>/D1_labo_1F.xds <work>/D1_labo_1F.edited.xds`. All its words are
its own.)

**4. Make the mod and check it.**

```
python -I tools/story/xdscript.py mod   <work>/D1_labo_1F.edited.xds --out <mods folder>/story-healing-machine --name story-healing-machine --disc <disc>
python -I tools/story/xdscript.py check <mods folder>/story-healing-machine
```

`<mods folder>` is the game's mods folder (see [getting-started.md](getting-started.md)). It is a new-playthrough mod:
switch it on in the launcher's Mods page and pick it on the New Game setup screen.

**5. Play.** Start a New Game, go to the lab (to skip the walk, the test switch `XD_WARP=0x7` starts you in that room),
and talk to the machine. First your new line appears, then the machine's question with your words.

### Mistakes the compiler stops

A mistake in the `.xds` is stopped by the compiler, with the line, before any mod is written:

```
error: bad.xds: line 180: call bonus_lne: no function or label of that name in this script
error: bad.xds: line 264: unknown method Menu.winMsgOpenFeild (use Menu.m0xNN for a raw id)
error: bad.xds: line 262: unknown text @bonus_lin (declare it: text @bonus_lin "words")
error: bad.xds: line 18: text @bonus_line: bad control code {zz}
error: bad.xds: line 155: expected num, found 'four'
```

### What the game does with a bad script

The tool is the first line of defence: `check` reads every script and text entry of a mod back and reports (exit code 1
when something is bad; unknown command numbers are only warnings).

```
BAD: D1_labo_1F.fsys/#1.bin: neither a script (TCOD) nor a text bank; the game switches this file off and keeps its own script
warning: D1_labo_1F.fsys/#1.bin: method Menu.m0x7fff is not a command the tool knows
ok: D1_labo_1F.fsys/#1.bin: script, 1776 bytes
```

A script that is not a valid script at all is switched off by the game when mods load, with a message naming the mod
and the file; the original script stays. A script that is well formed but calls a command the game does not know is
**not** caught: the game skips that call without a message and goes on. Use `check`.

## Battles, items and gifts
Four more words of the script text. They are written as one line and the tool turns them into the game's own commands, so a
battle, an item or a gift goes through exactly the code the game's own story uses. Every one leaves its answer in `reg[0]`.

```
    trainer_battle @side_rival          ; or a battle number: trainer_battle 268
    battle_won                          ; reg[0] = 1 when the player's side won the last battle
    give_item @side_gel 2 on_full too_full
    give_pokemon @side_pal 8 33 0 0 0 party_only on_full no_room on_pc sent_to_pc
```

| Word | What it does | `reg[0]` afterwards |
|---|---|---|
| `trainer_battle <battle>` | Starts a trainer battle with the fade the game's own story battles use (`Fight.scriptEncount`). A battle is a **row of the battle table**: the game's rows, or a row your mod adds (see [change-data.md](change-data.md) "New trainers and battles"). `@name` is a battle your mod adds; a number is any row of the game. | The game's result number of the battle (2 or 3 mean a side won) |
| `battle_won` | Asks whether the player's side won the last battle. | 1 or 0 |
| `give_item <item> <count> [on_full <label>]` | Gives items (`Hero.scriptAddItem`). The item is a number (`xd_data_mods <disc> --names item`) or `@name` for an item your mod adds. The count must be 1 or more: the game's own command gives back garbage for 0, so the tool refuses it. `on_full` jumps to the label when something did not fit. | How many did **not** fit: 0 = all given, 1 or more = bag (or that stack) full, -1 = no such item |
| `give_pokemon <species> <level> [move1 move2 move3 move4] [party_only] [on_full <label>] [on_pc <label>]` | Gives a Pokémon the way the game's own gifts do (you are its trainer, friendship 70, a Poké Ball, the Strategy Memo gets its entry). Moves left out (or 0) keep the level-up moves. `party_only`: never the PC. `on_full` jumps when there is no room at all, `on_pc` when the party was full and it went to the PC box. | 0 to 5 = the party slot, -1 = sent to the PC box, -2 = no room anywhere, -3 = not a Pokémon or a level outside 1 to 100 |

Use `reg[0]` the usual way to say "your bag is full" yourself:

```
    give_item @side_gel 2
    load reg[0]
    push.int 0
    expr ne
    jz all_given                         ; 0 left over: it all fit
    ...                                  ; show your "your bag is full" message here
```

Notes that come from the game:

- A battle needs a **battle row**, a trainer in a deck and a battle floor that exists. Your mod can add the row and the trainer; the
  battle floor is one of the game's (copy it from a battle you like). A new battle that is not "must win" does not send the player
  back when lost.
- The game remembers nothing about a gift or a battle but what the gift or battle itself changes: a script that runs again gives again.
  Keep a flag of your own (`flag @name`) for "already given".
- `trainer_battle` must be run from a script that can wait (a talk or event script). Not from `preprocess`.

### The same from Luau

A story function can do all of this too (names without game words, so a later port of the game keeps them):

```lua
story_function("reward", function()
  local r = give_item(ITEM.SUPER_POTION, 2)          -- {status = "ok" | "bag_full" | "no_such_item" | "refused", given, left}
  if r.status == "bag_full" then notice("Your bag is full.") end
  local g = give_pokemon(SPECIES.EEVEE, 8, MOVE.TACKLE) -- {status = "party" | "pc" | "no_room" | "bad", slot}
  start_battle("side_rival")                         -- starts when the function returns
  return 1
end)
```

- `give_item(item, count)`: a count of 0 or less is **refused** (status `"refused"`, a line in the log), not passed to the game.
- `have_item(item)`: 1 when the player has the item, else 0 (the game's own question; it does not count).
- `item_count(item)`: how many of the item the bag holds, all its slots together (reading only; `games/xd/src/script_store.cpp`). the example mod tops its POKé BALLS up to 5 at a climb's start with it.
- `give_pokemon(species, level, [move1..move4], [party_only], [shiny])`. `shiny` = true: the gift is made shiny (its own random number is changed so that the game counts it as shiny; nature, gender and ability stay as the gift made them); the answer then also has `shiny = true`.
- `start_battle(battle)`: a battle number or the name of a battle your mod adds. The battle begins when the Lua function that called it
  **returns** (the script command that called the function runs it). Afterwards `battle_result()` says how it went:
  `{battle, result, won, lost}` (`won` = 1 when the player's side won, `lost` = 1 when a must-win battle was lost and the player was
  sent back). `battle_id("name")` is the row number of one of your battles. A battle cannot be started from a field hook (below).
- `enter_room(room, entrance)`: the hero goes into a room with the game's own room change **when the story function returns** (as `start_battle` starts a battle). `room` = the name of a room your mod adds, or a floor number of the game; `entrance` = the room's entrance number (0 if you leave it out). Only from a story function a person's talk or a zone's `run_lua` started ([story-objects.md](story-objects.md)); `true` when it will happen. The way back is your room's exit (a town recipe's entrance with `"exit_of"` puts the hero at a spot of the street, [rooms.md](rooms.md) "Adding to a room of the game").
- `notice("text")`: from a story function (a person talks: the talk script's own thread), the words in the game's own field message window,
  letter by letter, read with A, as the person's own words. Anywhere else (a hook such as `on_room_ready`, a battle hook) a short note at the
  top of the screen.
- `place_name("NAME", "second line" [, "plate" | "window" | "band" [, seconds [, delay]]])`: a place's name at the top left for a few seconds (default 3), drawn with the game's own window pieces and font: `"plate"` (default) a small pane of the game's message window, the name in white and the second line in the game's gold; `"window"` the window of the game's OPTIONS screen; `"band"` the black header band of the game's menus. It slides and fades in as the game's menus do and fades out; `delay` is in game frames (30 a second), e.g. 20 to wait for a room's fade-in. No freeze, no input; nothing the game reads changes. The Battle Tower example shows "BATTLE TOWER / FLOOR 2" as the hero comes up the stairs.

## Wild battles and Shadow Pokémon
Two more words of the script text, and the same two in Luau. They were traced in the game first, so a gift or a battle goes through the code the game's
own story uses.

```
    wild_battle 2 @pal 9                       ; spot 1-3, a Pokémon (number or @name of your own), a level
    give_shadow_pokemon 81 on_full no_room on_have got_it     ; the Shadow's row; optional: level 30
```

| Word | What it does | `reg[0]` afterwards |
|---|---|---|
| `wild_battle <spot> <species> <level>` | Starts a wild battle **like the Poké Spots'**: the wild Pokémon is that species at that level (spot 1 = the Rock spot's battle, 2 = Oasis, 3 = Cave; the spot only chooses the battle's background and music). Balls, catching, the Pokédex and the end of the battle are the game's own. Nothing about the real spots changes: they keep their own species. | The battle row it started, 0 when it did not start (a bad species or level) |
| `give_shadow_pokemon <row> [level <n>] [on_full <label>] [on_have <label>]` | Gives a Shadow Pokémon **with its whole Shadow record**, the way the game gives its own Shadow gift: its Shadow moves, its Dark Point gauge, its place in the Shadow list and the Strategy Memo. `<row>` is the Shadow's row number in the game's Shadow list (1 and up; `shadow_species(row)` in Luau says which Pokémon it is). `level` left out = the Shadow's own level. | the party slot 0-5, `-2` the party is full, `-3` no such Shadow row or level, `-4` the player already has that Shadow |

How the game does these (so you know what to expect):

- **A wild battle.** A Poké Spot keeps one species as a story flag. A wild battle reads it, looks it up in the spot's list for the level range and makes the
  Pokémon. A `wild_battle` puts your species and level in place of that for **one** Pokémon of **one** battle: it is put away when the Pokémon is made, and again
  when the battle ends. If the battle never makes its Pokémon (a cancelled battle), the end of the battle still puts it away. A battle that starts from
  somewhere else never sees it.
- **A Shadow gift.** A Shadow Pokémon is a normal Pokémon plus a **Shadow record** in the save (its status, the order it was met, its place, the six stat
  randoms). The gift fills in the record exactly as the game's own gift does. It refuses what would damage a save: a row that is not in the game's Shadow list;
  a Shadow the player **already has** (snagged or purified: two Pokémon on one record), and a full party (the record's place can only be a party slot).
  Nothing else is changed; if the player had met that Shadow in a battle before, it keeps its place in the order of meeting.
- Saves: a Shadow gift writes the Shadow's record the way the game's own gift does (checked: after a save, the save reader shows the Pokémon as `[SHADOW #1, heart gauge 3000]` and the Shadow list with 1 snagged). A `wild_battle` writes nothing of its own: what the player catches is a normal Pokémon of a species the game has (or a species your mod adds, with the usual rules for added rows).
  species the game has, in a Shadow slot the game has).
- Like `trainer_battle`, `wild_battle` must run from a script that can wait (a talk or event script).

From Luau (story functions; names without game words, so a later port keeps them):

```lua
story_function("wild", function(spot, species, level)
  return wild_battle(spot, species, level) and 1 or 0     -- queued: it starts when the function returns, like start_battle
end)

story_function("shadow", function(row, level)
  local r = give_shadow_pokemon(row, level)             -- {status = "party" | "no_room" | "already_have" | "bad", slot}
  return r.slot
end)
```

`shadow_species(row)` is the Pokémon species number of a Shadow row (nothing when there is no such row). `tools/examples/script_mods/wild-and-shadow` has both.
Test them in the game with the dev menu action `lua wild 2 133 7` / `lua shadow 81 0` (`XD_DEV_ACTIONS=<frame>:lua wild 2 133 7`).

## Safari battles and money
`safari_battle{ battle = 2, species = SPECIES.DODUO, level = 20, balls = 30 }` queues a **wild battle played by the Safari Zone's rules** (it starts when the story function returns, like `wild_battle`, and must run from a script that can wait: a talk script, or the room's `hero_main` loop). `battle` is a Poké Spot number 1-3 (the spot only chooses the backdrop and music) or the name of a battle row your mod adds (a copy of a Poké Spot's wild battle row, kind 12, with `"zenmetuFlag": 0`: the Poké Spots' own rows count running away as a lost battle and send the player to the last resting place; the Safari Zone example has the row: `data/safari_battles.json`). What changes in that one battle:

- **Your own Pokémon is not shown.** No ball throw, no "Go!", no status box, its model is hidden. (It is still "out" in the battle's data, as the game needs.)
- **The menu is BALL / ROCK / BAIT / RUN** (the BALL button says how many balls are left: "BALL x29"). BALL throws a SAFARI BALL from the mod's own count (`balls`): the bag is never touched. RUN always gets away.
- **The wild Pokémon never attacks.** After each of your throws it watches, eats or is angry, and may run away: the Red/Blue chance, its base Speed x 2 out of 256 (x 2 when angry, / 4 when eating).
- **BAIT**: it eats for 1 to 5 turns, runs away a quarter as often, and the catch rate is halved (at most twice). **ROCK**: it is angry for 1 to 5 turns, runs away twice as often, and the catch rate is doubled (at most twice). The other kind cancels the first.
- **`catch = <percent>`** (optional, 10 to 400, default 100) scales the species' own catch rate for this battle before BAIT / ROCK: the Safari Zone makes first stages easier (130) and fully evolved Pokémon harder (60) to catch.
- **`shiny = true / false`** (optional): the wild Pokémon is shiny, or is not, whatever the game's own draw said (left out: the game's draw, 1 in 8192). For a mod that decided it earlier, for example because the Pokémon was already walking about in the field in its shiny colours. Only the high half of its personality number changes (its sex stays; its nature may change); no random number of the game's is drawn. `shiny_odds()` answers the odds in force as N of "1 in N" (8192 = the game's; the New Game's shiny odds or the cheat when better), so a mod can roll at the same odds.
- **A SAFARI BALL counts 1.5 times a Poké Ball.** The shakes, the catch message, the Pokédex, the nickname screen and the PC box are the game's own. A caught Pokémon keeps the SAFARI BALL as its ball.
- When the balls run out after a miss, the battle ends as if you had run. The battle is the game's own battle otherwise (same random numbers: a recording plays back the same).

`safari_result()` tells how the last safari battle went: `{ balls = <left>, caught = 0 | 1, ended = "caught" | "fled" | "ran" | "no_balls", turns = <n> }`. Call it from `on_battle_end`. The mod keeps the count between battles with `value_set` and gives the next battle `balls = value_get("balls")`.

```lua
story_function("grass", function(species, level)
  return safari_battle{ battle = 2, species = species, level = level, balls = value_get("balls") } and 1 or 0
end)
on_battle_end(function(battle, result, lost)
  local r = safari_result()
  if r.ended ~= "" then value_set("balls", r.balls) end
end)
```

`money()` is the player's money; `pay(n)` takes `n` (1 to 9999999) when the player has that much and answers `true`, otherwise it takes nothing and answers `false` (the log says which). It uses the game's own hero record, so `on_money_changed` hears it.

Try a battle without a whole mod: `tools/examples/script_mods/safari-battle`, dev menu action `lua safari 2 84 20 30` (spot, species, level, balls). The finished example is the Safari Zone: [safari-zone.md](safari-zone.md).

## Pokémon in the field
`field_pokemon{ slot = 1, species = SPECIES.EEVEE, x = 120, z = -40, angle = 90, moving = true }` shows a Pokémon **walking about a room**: the
game's own battle model of the species (as the summary screen loads it; a model of the Battle Revolution / Ultra Sun packs too), drawn where
the hero is drawn, standing at x, z (y = the hero's height unless given) and turned `angle` degrees. Up to 4 slots. Call it every frame with
the new place to move it (the Safari Zone does: its roaming Pokémon). It walks and runs **exactly as a follower does** (one shared piece,
`games/xd/src/pack_locomotion.cpp`): `moving = true` says it moves, `speed = 45` how fast the script moves it, in hundredths of a unit a frame (a
follower walks about 75 and runs about 120). The speed picks the motion: a pack model's kept walk, its run above 1.15 units a frame (a model that
keeps only a run, every Battle Revolution one, runs only where its feet keep up at a natural rate and walks with the port's legs below that), played
at the rate where the feet stay on the ground (the stride measured on the model's feet as it plays, kept per species); a model without them walks
with the port's legs where its joints show legs, else with a little bounce. `running = true` is still read but no longer needed (the speed decides).
The whole-unit places a script gives are drawn gliding at the script's speed (draw only), so the feet see an even speed.
`shiny = true` shows the game's shiny colours (as the summary screen shows a shiny; a pack's own shiny colours for pack models) and a short
sparkle when it comes into view (and again when it comes back into view after a while out of it). `height = <units>` makes it that tall (the hero
is about 17; left out = the model's own size, but at least 7 and at most 40); `species_info(n).height` is the species' real height in tenths of
a metre (as the Pokédex shows it) for a size of your own (the Safari Zone's curve: [safari-zone.md](safari-zone.md) "Roaming Pokémon").
`play_cry(species [, volume])` plays that species' own cry once (volume 1 to 100, default 100; the player's cries volume applies). It answers `"ok"`, `"busy"` (a cry started by this call is still sounding: never two at once, ask again later) or `"bad"` (no such species, or no cry of its own). Sound only: no game state, no random numbers (the Safari Zone's roaming Pokemon use it, with the volume falling with the distance).
`field_in_view(x, z [, y [, margin]])` answers whether a point is in the picture now (the game's camera; `margin` in degrees widens the edges, may
be negative): for things that should appear out of sight. It answers 1 (shown), 0 (its model is still loading: it appears when loaded) or -1 (no model for that species, or a bad slot).
`field_pokemon_hide(slot)` hides one, `field_pokemon_clear()` gives every model back: call it before you start a battle (the models are freed
by themselves when the room changes or a battle takes the hero away). The models are **draw-only**: they have no collision and decide nothing;
the script decides when one is touched (compare `position()` with where it put it) and starts the battle itself (`safari_battle{...}`). With no
mod calling it nothing is loaded (the plain game is unchanged).

`camera_arena(on [, snap])`: while `on`, the controller's C stick moves the field camera round
the hero (left / right turns it round him, up lifts it, down lowers it) and the camera eases back to the game's own spot when the stick is let go. **Draw
only**: the game's camera is turned only while the game draws its picture (models, shadows, effects all follow it; nothing is drawn twice) and is the
game's own again before any game logic runs; positions, random numbers, collisions and the game's own camera are not touched. While on, the live C stick
is kept from the game (the game would walk the hero with it); replays are untouched. A script switches it on only while the hero is in the place it is meant for and off everywhere
else (`on = false` lets the camera ease back, `snap = true` puts it back at once: before a battle or a change of room). No script calling it = the plain game.

## Hooks for the field
Lua can also be told about things that happen while the player walks about. They are written like this (the same words work in every
Lua file of the mod):

| Hook | When | Your function gets |
|---|---|---|
| `on_room_ready(function(floor, mode) ... end)` | A room is set up: the hero stands in it, people, doors and chests are ready. The room's own script may still be starting: wait a frame if you need it. | `floor` = the room number, `mode` = 0 normal entry, 1 pushed room, 2 back after a battle, 3 CONTINUE |
| `on_battle_start(function(battle) ... end)` | Any battle (story, Colosseum, Bingo, Battle CD, Mt. Battle) was chosen, before the screen wipe | the battle row number |
| `on_battle_end(function(battle, result, lost) ... end)` | Back in the field after a battle | the row, the game's result number, `lost` = 1 for a must-win battle that was lost |
| `on_item_use(function(item) ... end)` | The player uses an item from the bag outside battle. Return `ITEM_USE.GAME` (or nothing) to leave it to the game, `ITEM_USE.REFUSE` ("it won't have any effect": stays in the bag), `ITEM_USE.CONSUME` (used, one is taken) or `ITEM_USE.KEEP` (used, kept, like a key item). To only watch, return nothing. | the item number |
| `on_step(function() ... end)` | Once per step of the hero (every 7 units walked in the story, not while the hero is locked) | nothing: use `position()` |
| `on_flag_changed(function(flag, old, new) ... end)` | A story flag **changed value** (a flag set to the value it already has does not count). Fires for every flag, the game's and your own (a handler that sets a flag of its own does not start itself again). | the flag's number (`FLAG.NAME` names it), the old and the new value |
| `on_money_changed(function(old, new) ... end)` | The player's money changed (shops, prizes, scripts, the dev menu) | the old and the new amount |
| `on_pokemon_caught(function(species, level, slot, shadow) ... end)` | A Pokémon was caught in a battle (a ball; a Shadow Pokémon snag too). Not gifts (they are yours: you know about them) | species, level, `slot` 1-6 = the party place, 0 = it went to the PC box; `shadow` = 1 for a Shadow snag; a 5th argument `e` holds them all plus `box` / `box_slot` (where a Pokemon sent to the PC box landed), `ivs`, `shiny`, `shadow_row` ("Party and PC box") |
| `on_input_changed(function(device, previous) ... end)` | **Needs 0.9.13.** What the player's buttons are called changed: they picked up another controller or went back to the keyboard (the Button pictures setting on "auto"), they changed that setting, or they changed their controls. Only to refresh what you show (see "Button names and pictures" below). | `device` = the new device ("xbox", "keyboard"...), `previous` = the one before |
| `on_menu_open(function(menu) ... end)` | A menu is about to open. Today only the field menu (the Start button): `MENU.FIELD`. More menus come with their own names | `MENU.FIELD` |

Rules: no clock, no random numbers, the same instruction limits as battle scripts. Everything in this step is for the US game (XD); the Pokémon XG disc does not take added rows, so new battles, trainers and room text are not used there (the log says so). A hook only exists when a mod has a function for it:
the plain game is not touched. A custom item use must do its own work (`give_item`, `set_flag`, ...) and say what it did with `notice`.
The four new hooks only **tell** your function; they cannot change or stop what happens (use `on_item_use` for that). They are wired into the game only while a mod has a handler for them, so the plain game never calls them. All of them are in the same sandbox as the other hooks; scripts of all mods together share a **step budget per game frame** (see [battle-scripts.md](battle-scripts.md) "The budget").

Two mods may both answer `on_item_use`: the one lower in the mod list that answers something other than `ITEM_USE.GAME` wins.

**Walking Pokémon.** The model packs made on the Extra assets page (Battle Revolution converter 1.3.0,
Ultra Sun / Ultra Moon converter 0.2.11) keep each Pokémon's real walk and run next to its battle motions, where the game never
looks: the plain game and its battles are unchanged. `field_pokemon{... moving = true, speed = n}` and a follower play them, looped
at the rate that keeps the feet on the ground (`games/xd/src/xd_locomotion.h`, on `xd_pack_motions.h`: `Has`, `Play`, `Stop`, `RateFor`;
format and limits in the port's notes on pack motions). The Battle Revolution models keep only a run (no PBR model has a walk): they
use it only at a run. Models from the disc or from packs made before have none: they walk with the port's legs or a bounce.

## Two players, first steps (0.9.0, early: the names can still change)
Two small building blocks for a mod that wants a second person at the controls. Both do nothing until a mod uses them, and a game with no such mod is exactly the plain game.
They need a second controller (a gamepad, or keys set for controller 2 on the launcher's Controls page: controller 2 has no keys by default).

### Who answers in a battle: `battle.controller`
In a battle the game asks the player for each of his Pokémon in turn (in a double battle the left one, then the right one). Without a mod, **controller 1 answers every
Pokémon**. A script can say that controller 2 answers for a Pokémon:

```lua
on("battle.controller", function(e)
  if e.double and e.slot == 1 then      -- the right-hand Pokémon of a double battle
    return CONTROLLER.TWO               -- is chosen with controller 2
  end
  return CONTROLLER.ONE                 -- everything else: controller 1 (this is also what returning nothing means)
end)
```

- It is asked **when a Pokémon of the player's side starts choosing** its command (and again if the player steps back to the Pokémon before with B). `e` holds `slot` (0 = left, 1 = right),
  `species`, `level`, `hp`, `max_hp`, `side` (0), `double` (true / false), `turn` and `online` (always false: see below).
- While controller 2 answers, **every menu of that Pokémon** (the command menu, moves, targets, bag, switch) listens to controller 2 and ignores controller 1. When the player's choice is
  complete (or the battle ends) controller 1 is back.
- It only changes **who types**: no battle number and no random number is touched, so the result is the same as if one person had pressed the same buttons. Battle replay files (`.xdreplay`) hold the choices, not
  the buttons, so they work as before; a button recording (`XD_REPLAY`) holds what the game saw and replays exactly without the mod.
- **"Not your turn" (0.9.0):** while a mod's `battle.controller` has answered for a Pokémon, A on the controller that is **not** choosing now (live play, both controllers plugged in) plays the field menu's back sound and shows the line "It is the other controller's turn." (at most once a second). Without a `battle.controller` handler the same happens in the co-op rule's double battles (below); otherwise nothing is asked or shown. It only reads the controllers: the game still sees what it saw before.
- Not used (the game's own rule stays): the trainer AI's side, **online rooms** (each PC has one human), and the two-controller "Battle Now" battles (one controller per side by the game's own rule).
- If controller 2 is **not plugged in**, the swap is skipped (the log says so once) and controller 1 answers: a mod should not leave the player with no controller at all.
- Placeholders (they can still change): the name, the event fields, "controller 2 sees the same menus as controller 1" (a co-op battle shows a PLAYER 1 / PLAYER 2 tag on the menu plate: see Player 2 below).

The port's example mod `coop-right-pad2` does exactly this. For tests, `XD_INPUT_SCRIPT` can press controller 2's buttons too: write `p2_a`, `p2_up`, `p2_start` ... (and `p2_cup`, `p2_sleft` for the sticks)
like the first controller's names, e.g. `XD_INPUT_SCRIPT=600:a,720:p2_a+p2_up:10`.

### Followers: `follower_set`, `follower_clear`, `follower_get`
The game can show **one follower** behind the hero (the partner who joins you in the story). Its model sits in one of **three slots** (1, 2, 3; the story uses them). A mod can put another person model in a slot
and take it out again:

```lua
local r = follower_set(1, 10)      -- slot 1 gets the model of row 10 of the game's people table (the same number a story object's "model" uses)
local r = follower_set(1, {pokemon = SPECIES.EEVEE})   -- or a POKEMON: its own model walks (hops) behind you (see below)
-- r = {status = "ok" | "later" | "story" | "bad" | "no_room", slot}
follower_clear()                   -- takes the mod's follower out again: {status = "ok" | "none" | "story"}
local f = follower_get()           -- {slot = 0 | 1..3 (what the game shows now), mine = 1 when a mod put it there, pokemon = the species shown, 0 for a person}
```

- **A mod never takes a slot the story is using.** If the game shows a follower that the mod did not put there, `follower_set` answers `"story"`, changes nothing and logs the refusal (and `follower_clear` leaves the story's follower alone). **A Pokemon follower** (`{pokemon = ...}`) is then not lost: it is only drawn, walking along the partner's own footsteps 14 units behind him (the game holds one follower, so it is no slot of the game). It does the same when the story's partner joins while it is already out (it steps aside at once, so it is never drawn over him), and when the partner leaves it takes the follower place again by itself, without waiting for the next room. The log says `[follower] companion: ...`. The game's own "follower number 1" is Jovi's: the world map's ride shows Jovi on the scooter for it, so a follower a MOD put in that slot counts as none there.
- The dev menu action `partner <1..3 | 0>` runs the story's own follower command (tests: `XD_DEV_ACTIONS=5600:partner 1`).
- Call it from `on_room_ready` (not before a room exists: `"no_room"`). A room is still being made while `on_room_ready` runs and hides people at its end, so the follower **joins a few frames later**: the answer is `"later"` (accepted) and `follower_get()` shows the slot from then on. Each new room hides it again: call `follower_set` again in the next room's `on_room_ready` (`follower_get().slot == 0` says it is needed).
- The follower walks 12 units behind the hero, keeps up and runs when the hero runs, and is put 10 units behind him after a door.
- `follower_set` only knows **person models that the game can load in that room** (the shared people archive or the room's own): a model from some other room's archive does not appear (the log says so).
- A follower is part of the saved game (the game keeps its number in the hero's record). A save made while a mod's follower is out holds a normal follower number: with the mod off, the game then shows the ordinary partner of that number. Clear it (`follower_clear`) when your mod's condition ends.
- **A Pokémon follower** (`{pokemon = species}`) is the Pokémon's own model over the hidden follower person (a Gen 4 / Gen 5-7 species from the packs uses its pack model when the pack is installed). Its size comes from the species' Pokédex height against the hero's (taken as 1.6 m): small and medium Pokémon are drawn true to size (very small ones a little bigger, so they still show: Eevee about a third of the hero), big ones bigger than the hero but growing ever slower above 1.5 heroes and topping out at about 2.5 heroes (Arcanine 1.2, Snorlax 1.3, Lugia 1.9, Steelix 2.5). For long bodies (snakes, eels, dragons) the Pokédex number is their length, so they are fitted by length. Nothing is drawn longer or wider than 3 heroes. A model that floats in its wait pose (ghosts, gas, hovering fliers) is drawn at 65 % of that, never taller than 1.2 heroes, and hovers at about knee height. The models have no walking motion. **Legs:** the port looks for the legs in the model's joints (feet near the ground, each traced up to where it meets the body): four legs (two in front, two behind, one of each pair on each side) walk in diagonal pairs, two legs under an upright body walk one after the other; each foot is moved along a step (on the ground it stays where it is while the body moves on, in the air it swings forward and up) and the hip and knee are turned so the foot reaches it, the steps getting longer and the feet on the ground a shorter time when the hero runs. This needs the decomp's model hook (PortXD_ModelAfterAnim, decomp 2dfe5501 or later). Where no legs are found (no clear rig, a snake, a floater, a body without legs on the ground) it moves as before: it trots: a low bounce timed to the ground covered (two-legged / upright bodies take small hop-steps without pitching; bodies taller than the hero take slower strides with less bounce), leaning into turns, easing in and out over a few frames, turning smoothly, and its own wait motion played a little faster while it moves.

**Talking to it** (`{pokemon = species, talk = true}` or `talk = "{name} looks happy!"`): the player faces the Pokémon and presses A: it plays its cry (the game's own; a species without one uses Eevee's), turns to the hero with a little hop, and when the cry is over the game's own field message window shows the line (`{name}` = its name) with the game's own choice box ("Stay out" / "Come back"). Only while the hero walks freely (never in a script, a menu or a battle), and never when the game itself would talk to a person or examine something with that A. As when the hero talks to a person (0.9.0): only the hero is held; the world goes on (people walk, the music plays, the Pokémon keeps moving) while the window is up. (The game's font has no music note, so the line has none.)
**In its ball / out again**: the player can put a Pokémon follower away and bring it back at any time while walking freely in the field: the controls action **"Follower out / back"** (V on the keyboard, the left stick's click on a PC controller; the launcher's Controls page changes it), or face it, press A and choose **"Come back"** under its message ("Stay out" or B keeps it out). Going back it shrinks into its ball toward the hero; coming out it is put just behind the hero and grows out with a little hop (both with its cry; placeholder until the game's own ball sound is found). In its ball the follower slot is empty (the game's own "no follower"); the port keeps that choice as the mod's saved number `follower.away` (with the save, back at CONTINUE, none at New Game), so it lasts through doors, saves and CONTINUE. While it is in its ball `follower_set` answers `"away"` and only remembers the species; `follower_get()` has `away = 1` and `pokemon` = the species in the ball (the example mod then does not ask again).
- **Never in the way**: while the hero walks freely the follower Pokémon's person is left out of the walk collision, so the hero walks through it in a narrow spot. When it is left behind (more than 48 units away for a second: stuck at a corner) it is put back on the hero's own path behind him and grows in again.
- **Legs**: Pokémon whose legs are one short bone each (Mareep, Skitty) hop-trot with the whole body and swing the stubs in pairs. Long-tailed two-legged Pokémon (Tyranitar, Charizard, Pikachu, Nidoking ...) walk on two legs when nothing but the feet and the tail touches the ground. **Pack models** that keep their walk / run (the Battle Revolution and Ultra Sun / Ultra Moon packs made again) play them instead of the port's legs, at the speed their feet keep up with the ground; models without them keep the port's legs (no extra files are ever needed).
- **Pokémon that should not follow**: the example mod `lead-follows` keeps its own list in `scripts/no_follower.luau` (`NO_FOLLOWER = {"ONIX", ...}`, SPECIES names, looked up with `find`; names the disc or packs do not have are skipped). When the lead is on the list the next Pokémon that can fight follows instead (`NEXT_IF_EXCLUDED` in its `main.luau`; `false` = no follower).
- Placeholders: names and the row-number form, the size rule and the trot (trial).

### Player 2 (light): `player2_enable`, `player2_get`, `player2_to_player1`, `player2_disable`, `triggered_by`, `battle_partner`
A second person walks beside the hero, steered by **controller 2**. Player 2 is one of the follower slots (so it keeps the follower's model, collision, the re-placing after a door and the hiding in cutscenes), but it
does not walk the hero's trail: it walks by its own stick. It can **talk to people** with its A button, and the camera keeps both players in view.

```lua
on_room_ready(function(floor, mode)
  if player2_get().on == 0 then
    local r = player2_enable(2, 2, 45)   -- slot 2 (2 or 3: the field menu can take slot 1 away), model = row 2 of the people table, tether 45
    -- r = {status = "ok" | "later" | "story" | "bad" | "no_room", slot}
  end
end)
local p = player2_get()          -- {on, slot, x, y, z, distance}  (whole numbers; distance from Player 1)
player2_to_player1()             -- puts Player 2 beside Player 1 (a "come here" button)
player2_disable()                -- Player 2 goes away (the follower slot is cleared)
local who = triggered_by().player  -- 1, or 2 while a talk script that Player 2's A button started is running
```

- **Who does what:** **both** players start doors, walk-on zones, fights (a trainer who sees either player challenges) and talks, and either opens the field menu with Start. Steps (poison, eggs, encounters) still count Player 1 only. Battles are fought with Player 1's team. **Who chooses in a battle (0.9.6, the co-op rule):** while Player 2 walks with you (`player2_enable`) and controller 2 is plugged in, controller 1 always chooses for the first (left, slot 0) Pokémon and, in a double battle, controller 2 for the second (right, slot 1) one; a single battle is chosen with controller 1. Whoever started the battle (Player 1 or Player 2 talking to a trainer) makes no difference. A `battle.controller` handler (see above) replaces this rule with its own answers. (0.9.0 to 0.9.5: a battle Player 2 started was chosen with controller 2, and without a handler every battle had one controller.) A door's script still walks Player 1 through the door; after a door both players stand in the new room (Player 2 behind Player 1).
- **The tether (0.9.0):** Player 2 stops where the tether (or the picture's edge) holds it, with no message and no sound. No step, random number or script differs.
- **Menus and text belong to whoever started them:** a talk or a menu (Start) that Player 2 started is answered by controller 2 (controllers 1 and 2 trade places for the game until it is over); one Player 1 started is answered by controller 1. Not the battle a talk starts: in battles the co-op rule above decides (0.9.6; the talk's text windows before and after the battle stay with controller 2).
- **Camera (light touch):** co-op never changes a battle's camera, a cutscene's, a scripted camera move or a room whose camera stands still or has no camera zones: those are the game's own camera exactly. Only the room camera that follows the hero (the game's camera kind 0 with the room's camera zones on, while the hero walks freely) is touched, and only a little: its aim moves from Player 1 toward the middle of the two by at most 10 units, and it goes back by at most 10 % when the two stand more than 25 units apart. `XD_PLAYER2_LOG=1` prints a `[player2] camera:` line whenever co-op starts or stops touching it (room, camera kind, zones). **Edges:** neither player can walk farther than the tether (default 45 game units) from the other, nor off the picture (both players, feet and head, stay in the inner 85 % of the picture as the camera will show it). A step that would cross an edge is stopped, or only its part along the edge is kept; nobody is ever pulled along or moved by the other's walking. Only when a script or a door puts the two more than twice the tether apart does Player 2 come over beside Player 1. Placeholder numbers.
- **Talking:** Player 2's A button talks to the person (or Pokémon) Player 2 faces.
- **Looks:** the model argument is a row of the people table or `{pokemon = species}` (see Followers). The optional mod Co-op: Player 2 lets the player pick Player 2's look on the New Game setup screen (its mod.json choice `look`, read with `mod_choice`, below; `"change_later": true`, so it can also be changed later on the MODS page or the launcher's Save page): thirteen trainer looks, from Jovi to the Cipher Peons, each with its field model and the matching battle model. (The Ruby / Sapphire / Emerald / FireRed heroes' field models in the people table have no walking motions: they stand in a T pose.)
- **Beside Michael in battle: `battle_partner(model)`** (0.9.0): `model` = a battle trainer model of the game (the rows `Sequence_LoadTrainer` takes: 1 = Michael, 11 / 12 Cipher Peons, 36 Hunter, 48 Researcher, 49 Rider, 59 / 60 Cool Trainers ...; the list with the matching field rows: the decomp's `xd_trainer_pkx.tsv`); 0 = nobody. In every battle where the player's side has only Michael (not Battle Mode, not Battle CD battles) that model stands one trainer step beside him for the whole battle, in its own standing pose. **Draw only:** the battle's data, its random numbers, Michael, his Pokémon and the battle cameras are exactly the game's (cameras that frame "the trainer" frame Michael). Loading one more model does make the battle's start load a little more from the disc, as any added model does. Answers `{status = "ok" | "off" | "bad"}`. Call it once (it lasts until the scripts are loaded again).
- **The PLAYER 1 / PLAYER 2 tag and who makes the motion (0.9.0):** in a battle where a `battle.controller` script or the co-op rule (a double battle with Player 2) splits the choices (a co-op battle), the command menu's name plate shows "PLAYER 1" or "PLAYER 2" in that player's colour (blue / red) with the plate's rim in the same colour, for whoever is choosing; the move menu's plate too. Draw only. With `battle_partner` on, only the player whose Pokémon is sent out (the "Go!" motion), or who throws a ball at a Shadow Pokémon or uses CALL, does the throw motion: when the script (or the co-op rule: the right Pokémon of a double battle) answers controller 2 for that Pokémon the partner model (Player 2) makes the motion and Michael stands, otherwise Michael does it and Player 2 stays in his standing pose. The port asks the `battle.controller` script once more for this when the Pokémon is sent out (no menu opens). Player 2's height is the model's own (the game never scales trainer models).
- **A mod's own New Game choices: `mod_choice("id")`** answers the value the player picked for that choice of your mod.json `"choices"` (kept with the playthrough), or the choice's default when none was picked; nil for an id your mod.json does not have. Reading only. An option is offered on the setup screen when it is the default or the folder `choices/<id>/<value>/` is in the mod (it may hold only a read me when the script does all the work, as in the co-op example).
- Like `follower_set`, `player2_enable` is accepted in `on_room_ready` and Player 2 appears a few frames later (`"later"`). Call it again in every room (check `player2_get().on`).
- Controller 2 not plugged in: Player 2 walks behind Player 1 as the game's own follower, and nobody is held by the tether (changed after 0.9.2: before, Player 2 stood still and the tether held Player 1 near her, which looked like a freeze). Plugged in again, the edge rule is back.
- A story follower in the same slot wins: `player2_enable` answers `"story"` and does nothing.
- **Player 2 and a mod's follower together (0.9.4):** Player 2 as a person model keeps its own place and the hero's follower record (the game re-makes that person in every room; the port puts the chosen model back after every room set-up, also after a menu, so the mod does not have to ask again). A `follower_set` from another mod (Pokemon Follow) takes another place: when it asks for Player 2's slot it is moved to a free one, and its person is walked by the port 22 units behind the hero (the game itself walks only the record's follower). `follower_get()` never reports Player 2 as a follower. Player 2 shown as a Pokémon (`{pokemon = ...}`) still shares the one follower with `follower_set`, as before.
- Recordings hold both controllers; a recorded two-player run replays the same.
- Test switch: `XD_PLAYER2_LOG=1` prints where both stand every 30 field frames. `XD_INPUT_SCRIPT` can steer controller 2 (`p2_sup`, `p2_sright`, `p2_a`...).

The optional mod Co-op: Player 2 is the example above. Not built yet: a separate team for Player 2, a fourth slot, the models' own walking motions (the Pokémon's legs are moved by the port, see Followers).

## Data API: read the game's tables from Luau
```lua
local s = species_info(SPECIES.EEVEE)   -- {hp, attack, defense, sp_attack, sp_defense, speed, base_exp, catch_rate, height, weight (tenths of a metre / kg),
                                        --  types = {a, b}, abilities = {a, b}, egg_moves = {...}, dex, regional_dex, national, gen, form_of,
                                        --  evolutions = { {kind, value, species}, ... } (kind = the game's way: 4 = by level, value = that level)} or nil
                                        -- (dex: the national Pokedex number, regional_dex: the Hoenn one, as the game's table holds them; sort by dex for Pokedex order)
local m = move_info(MOVE.TACKLE)        -- {power, type, pp, priority, accuracy, range, category = "physical" | "special" | "status", description} or nil
                                        -- (description: the game's own text of the move, one line of words)
local l = species_moves(SPECIES.EEVEE)  -- every move it can learn in this playthrough: { {move, how = "level" | "machine" | "tutor", level}, ... } or nil
```

`species_info` also says `national` (the National Dex number), `gen` (3 = a Pokémon of the game itself, 4 to 7 = one of the Gen 4 / Gen 5-7 packs' new
Pokémon in this playthrough) and, for the row of a form (Mega, Alolan...), `form_of` (the base species). `species_moves` is the list the Pokédex shows: the
species' level-up moves, the TMs it can learn (the game's own and the Gen 4 pack's extra TMs) and the tutors' moves. A move's `category` is how a
battle of this game counts it: by its type as in the GameCube game, or by the move itself when the physical/special split is on (the Gen 4 rules or the
setting); `"status"` for a move without power. The Battle Tower builds the sets of the packs' Pokémon from these three (tools/story/examples/battle_tower).

These read the game's **live tables**, so a number a data file changed and the rows your mod adds are what you see. A number that does not exist gives `nil`. Together with `party()`,
`flag(n)`, `have_item(item)` and `position()` (see "The same from Luau" above) this is what a script can **read**. It is the same on every PC and in every replay: the tables
do not change while the game runs. `tools/examples/script_mods/data-api-demo` prints a few.

**Writing tables from a script: only for one battle, and only what no save keeps** (`battle_tables`, see "More script power" below). A table is part of what a save and a replay depend on, so a change that
lasts is a data file's job (see [change-data.md](change-data.md)): it changes a table the same way for every player and every replay, and the game checks it when it starts. The writes a script can do are named and
checked, one by one: `give_item`, `give_pokemon`, `give_shadow_pokemon`, `set_flag` (your own flags), `wild_battle`, `start_battle`, `value_set` (your own saved numbers), `save_game`, and for one battle
`set_trainer_team`, `lend_team`, `battle_rules` and `battle_tables`. If you need another one, say what you want to make (see [roadmap.md](roadmap.md)): each new write is built the same way (the game's own function, a plain
answer, a log line).

**A menu entry for a mod:** `add_menu_entry` puts an action on the MODS page inside the field menu's SETTINGS (see "Pages, picks and shops" below). The PC and PDA screens are the game's own and have no entry for mods. `where = "vs_mode"` makes a row in the title's VS MODE instead (see "A mode of your own").

## The common script
Every room's script can call functions of one shared script: doors, elevators, fades, the TVs, the shops' flag checks. The game does not keep it in a file of an archive (it is a resource inside
its program module), so a mod could not replace it. Now it can, from a folder of its own:

```
mods/my-mod/
  mod.json
  common_script/common_script.bin     the changed shared script (one file; any name)
```

How to make one (nothing of the game goes into the mod except your changes):

```
python -I tools/story/xdscript.py extract   <disc> <work>/bins
python -I tools/story/xdscript.py decompile <work>/bins/common_script.bin <work>/common.xds
(edit common.xds)
python -I tools/story/xdscript.py mod <work>/common.xds --out <mods folder>/my-mod --name my-mod --disc <disc>
```

`mod` sees `script common_script` at the top of the text and writes `common_script/common_script.bin` (it can be given together with room scripts, flags and Lua in one run). The game checks
the file exactly as it checks a room script (the layout; your own `flag @name`, `battle @name`, `item @name` words get their numbers), and a file that fails is **not used**: the game keeps its
own common script and says why in the log. Two mods with a common script: the lower one in the list wins (a message says so). `xd_mod_check` reports a broken one without a disc.
The mod needs "applies": "new_playthrough" (the default), like every story mod.

Good to know: the shared script is big (about 15 KB, 25 functions); change the one function you need. `tools/story/examples/common_script.py` is a small example (it adds a call to your Luau
function in `fade_in`; the proof is `tests/checks/mods_later_common_script.txt`: the game installs the mod's bytes and runs the function). Of the 25 functions the game itself only runs some
(`fade_in` and the like, not `preprocess` / `postprocess`): look at which a room really calls before you change one.

## Names for a script's own variables
A room script has a few variables of its own (`gvar 0`, `gvar 3`). They have no names on the disc. The decompiler can make a name for each one from how the script uses it:

```
python -I tools/story/xdscript.py decompile <script.bin> <out.xds> --gvar-names
python -I tools/story/gvarnames.py <script.bin>... [--out names.tsv]       a list: room, number, name, meaning
```

A name looks like `GV0_EVENTCTRLDOOR` (the variable is mostly handed to `Floor.eventCtrlDoor`) or `GV1_USE_PCBOX` (it is only set, in `use_pcbox`). Every name comes with a meaning line that
starts with `check:` and says where it starts, is set, is read and what it is handed to. **They are guesses made from the script itself**: read the meaning before you rely on a name. The text
then has `gvarname 0 GV0_EVENTCTRLDOOR` lines under the header and writes `gvar[GV0_EVENTCTRLDOOR]`; the compiler reads both and the bytes come out the same as with the numbers. Nothing is stored
anywhere: the names are made every time from your own script, like the flag names.

## Teams for one battle
Two Luau calls change who fights in the NEXT battle. Both touch only that battle's own copy of the trainer data, never your save, and neither draws a random number.

```lua
on_battle_start(function(battle)
  if battle == 225 then
    set_trainer_team(1, {                                   -- slot 1 = the first opponent
      { species = SPECIES.EEVEE, level = 10, item = ITEM.LEFTOVERS, moves = { MOVE.TACKLE, MOVE.QUICK_ATTACK },
        nature = NATURE.ADAMANT, ability = 1, ivs = 31, evs = { 252, 0, 0, 0, 0, 252 } },
      { species = SPECIES.PIKACHU, level = 11, item = ITEM.ORAN_BERRY, moves = { MOVE.THUNDERBOLT, MOVE.PROTECT } },
    }, { ai_items = { ITEM.FULL_RESTORE } })                -- (the third argument is optional: items the AI may use)
  end
end)

local ok = lend_team({ { species = SPECIES.EEVEE, level = 50, moves = { MOVE.TACKLE } } })   -- the PLAYER's side, for the next battle
```

- A **member** is a table: `species` (needed), `level` (1-100, default 50), `item`, `moves` (a list of 1 to 4; at least one), `nature` (0-24), `ability` (0 or 1: which of the species' two abilities),
  `friendship`, `ivs` and `evs` (a list of 6 in the order HP, Atk, Def, SpA, SpD, Spe, or one number for all six; defaults: IVs 15, EVs 0). A field the game does not know is an error with its name, so a typo cannot pass quietly.
  Teams have 1 to 6 members. The calls return `true`, or `false` with the reason in the log (not a real species, move or item, a level out of range...).
- **`shadow = <row>`** (a foe's member only; EXPERIMENTAL, branch climb): the member fights as a **Shadow Pokémon**: the Shadow of that row of the game's Shadow list (1 and up; `shadow_species(row)` says which it normally is) with the member's species, level, moves and the rest. The row gives what a Shadow has besides the Pokémon: its heart gauge, Shadow moves, catch rate and its record in the save, so a snag is recorded on that row as for the game's own Shadows. For this battle the row's Pokémon entry and the Shadow list's species are the member's; both are put back when the battle ends. Pick rows the player cannot meet otherwise (a mode with a save of its own, or rows your mod owns): a row the player already snagged is a Shadow the game thinks it has. A lent team cannot have Shadow members. Two Shadow members of one battle need rows that name **different** Pokémon entries (`deckPokemonID`): a member whose row shares the entry of an earlier member's row is left out with a log line (both would be built from the last one written). A mod can fill the disc's empty Shadow rows 84-127 for this (`shadow_pokemon` + `shadow_species` in a data file, each row naming a `trainer_pokemon` row the mod adds: [change-data.md](change-data.md) "Trainers and Shadow Pokémon"). Example `tools/examples/script_mods/shadow-team`, proof `tests/checks/climb_shadow_pair.txt`; a whole area of pads built on it: `tools/story/examples/battle_run.py` (the battle run's step 2: a copy of Mt. Battle's first zone, made by `tools/story/make_battle_run_mod.py`), proof `tests/checks/climb_battle_run.txt`.
- **`catch_rate = n`** (a Shadow member only, 1 to 255; EXPERIMENTAL, branch climb): the Shadow row's catch rate for this one battle (what the game's snag throw
  uses; the row's own number comes back with the row when the battle ends). the example mod's Snag Machine parts raise it. Without it the row's own number counts.
- **`shiny = true`** (a foe's member only; EXPERIMENTAL, branch climb): after the game has built the member (its own random numbers, as always) its personality is changed so the game's shiny test passes for
  the **player's** trainer id, and its trainer id becomes the player's (a snag gives it the player's id anyway, so a snagged shiny stays shiny). Gender (the personality's low byte), nature (personality mod 25) and
  ability are kept, so its stats do not change. The battle shows it with the game's own shiny colours and sparkle. Log: `[teams] set_trainer_team: member N made shiny: yes`. The battle run's wild Shadows use it at 1 in 128.
- **When**: call them before the battle starts (a story function before `start_battle`, or in `on_battle_start`, which runs before the game builds the trainers). The team lasts for **that one battle**:
  when it ends the call is forgotten, and the game's data was never changed for the next one.
- **Slot**: the place in the battle row's list of trainers (the log line `[teams] set_trainer_team: trainer N (place P of battle B)` tells which place was used). The player's own place is 0; the opponent of a one-on-one or a plain double battle is 1 (proven in battle 225, a double battle against one trainer); battles with more trainers continue the list (2 and 3), not tried yet. The Pokémon the foe had beyond your team are left out. A battle with a Shadow Pokémon on the foe's side loses
  it when you replace that slot (a plain Pokémon is made). If the game has no free place in its data for a team that long, the team is shorter and the log says so.
- **How it stays honest** (for the curious): the game builds a trainer's team from rows of the battle's trainer data (the Pokémon table of the trainer's deck). Before it does, the port writes your team into those rows
  in memory (empty places get rows nobody uses), the game builds the team exactly as for any other trainer (every random draw is the game's own, in the game's own order), and when the battle is over the game loads its data
  fresh (or the port puts the rows back). Your script draws nothing. With no mod using these calls, the game's own function runs and nothing else.
- **`lend_team` is a rental**: the player's side is built from your list in a new, empty Hero (no bag), the way the game's own Battle Bingo does it. The player's **real party and bag are never touched**:
  at the end of the battle the game copies the battle's player back into the save (HP, experience, evolutions), and that one copy is skipped for a lent team, so there is nothing to give back, even after a reset.
  Experience and level-ups of the lent Pokémon are lost with them. (Online rooms and the VS menu have their own rules and are not touched.)
- `tools/examples/script_mods/trainer-team` and `rental-team` are the examples; the proofs are `tests/checks/mods_later_trainer_team.txt` (battle 225 with a three-Pokémon team: species, level,
  item, nature read back from the running battle) and `mods_later_rental_team.txt` (the player fights with the lent two, the real party is the same before and after).
- XD only for now (the names are neutral; another game's port would give the same calls). `xd_mod_check` lists `set_trainer_team` and `lend_team` as XD-only.
- Not built: setting a trainer's *other* data (name, AI strength, trainer class). Pick a trainer row that already has what you want and change only the team.

## P*DA mail

A mod can send the player a **mail on the P*DA**, shown in its MAIL list like the game's own (sender, subject, text) and kept in the save.
Declare it in a data file of the mod, then send it from Luau when the moment comes:

```json
{ "add": { "mails": { "grand_opening": { "text": {
    "senderName": "SAFARI ZONE", "subject": "Grand opening!", "contents": "The SAFARI ZONE is open! ..." } } } } }
```

```lua
send_mail("grand_opening")       -- true when it went into the mailbox now ("you've got mail"); false: already there, mailbox full (32) or no such mail
mail_received("grand_opening")   -- true when the player has it
```

- `send_mail(name [, false])` is the game's own "a script sends this mail": the mail goes into the save's mailbox once, and the player sees the game's own "you've got mail" screen (the one XD's story scripts show, menu 0x97: right away from a story function, from a hook such as `on_room_ready` as soon as the map is calm; `false` as the second word = no screen). Call it from any hook
  (`on_flag_changed`, `on_room_ready`...) or story function. A mod sends only its own mails.
- The mails get the numbers 256 and up, in the mods' order. A save keeps the number, so the playthrough keeps the mod's added rows: CONTINUE refuses a
  save without the same mods (as for added flags). Nothing of the game's own mails changes; without a mod that adds mails nothing runs.
- The mail page does not wrap lines: write `{00}` (the game's line code) where a new line starts (about 36 letters a line, 8 lines fit).
- The Safari Zone (grand opening, when Agate Village opens) and the Battle Tower (an invitation after the story) both use it.

## Random numbers for scripts
Luau has no random numbers of its own on purpose (two runs of one game must stay equal). `random_int` gives you some **without touching the game's**:

```lua
random_int(6)         -- 1 to 6
random_int(10, 20)    -- 10 to 20
```

It is worked out from the game's current random state (only READ, never advanced), the name of your mod and a counter of your own calls, with a fixed formula. So the same game moment gives the same
answers on every PC and in every replay (a recording puts the game's state back at each event), different moments give different ones, and everything the game draws is exactly as without your script.
Because it only reads, a player cannot get "another roll" by closing and reopening the game *at the same moment*, but loading the save again changes the game's own state and with it your numbers; if
a choice must survive a reload, make it once and keep it in a flag of your own (`flag @name`). `tools/examples/script_mods/script-random` draws six different numbers out of ten (a shuffle in Luau); the proof is
`tests/checks/mods_later_random.txt` (the game's random numbers equal the run without the mod, twice).

## More script power
Everything in this part is **deterministic** (no random numbers, no clock; a page reads the controller the game gets, so a recording and its replay make the same choices at the same game frames)
and **safe** (a call that cannot be done safely right now is refused with a plain line in the log, and your script goes on with a plain answer). `tools/examples/script_mods/script-power` uses all of it.

### Saved numbers and currencies

A story flag holds a small number. For a streak of 48, a point total or "which rentals are mine", a mod keeps **saved numbers**:

```lua
value_set("streak", 12)        -- true, or false + a log line when the rules below are broken
value_add("streak", 1)         -- the new number (it stops at the ends of its range)
value_get("streak")            -- 0 when nothing was saved under that name
saved_version()                -- the version of your mod that last saved numbers with this save (nil: none yet)
```

- A name is 1 to 40 characters: small letters, digits, `_` and `.`, starting with a letter. A mod keeps at most 256 names. A number is a whole number from -999999999999 to 999999999999.
- Only your mod sees its own numbers. Where they live: in the playthrough's **setup file next to the save** (`"mod_data"`), never inside the GameCube save. The file is written when the game saves, together with the save,
  and read back at CONTINUE; a New Game starts with none. So a number changed after the last save is gone when the player resets: exactly what a flag does.
- A **currency** is a saved number with a name to show and a cap:

```lua
define_currency{ id = "bp", name = "Battle Points", max = 9999 }   -- at the top of your script: declared every time the game starts (only the amount is saved)
currency_add("bp", 7)       -- the new amount, never over the cap
currency_spend("bp", 5)     -- true, or false (and nothing changes) when there is not enough
currency_get("bp")
```

A mod has at most 8 currencies. The currency lives only in the save-side data: nothing of it is in the GameCube save layout.

### Pages, picks and shops

A page is shown in the game's own menu style over the field, and **waits for the player** while the story script waits. A `mod_page` looks like a person talking: its text (the `title` first, as the first line) is in the game's message window at the bottom of the screen with the world behind it as it is, and the `choices` are in the game's choice box above the window (a long text is set out the way the game's own talk is: whole sentences fill windows of up to 3 lines, a window always ends where a sentence ends, and which sentences share a window is chosen for the fewest, fullest windows; A turns them; a word is never cut; a sentence too long for one window may take a 4th line or is cut where a comma, colon or semicolon is; write `\n` for a new line and `\n\n` for a new window; up to 1000 letters; the choices come with the last window). A page does not block your Luau (a script cannot wait); it is *queued*, the story command shows it when your
function returns, and the answer comes to another story function whose name you give in `on_choice`:

```lua
story_function("ask", function()
  mod_page{ title = "Tower", text = "Streak {value:streak}", choices = { "Start", "Rules", "Leave" }, on_choice = "asked" }
end)
story_function("asked", function(index)      -- 1, 2, 3; 0 when the player pressed B
  if index == 1 then start_battle("tower_1") end
end)

mod_pick{ title = "Choose three", choices = { "Eevee", "Pikachu", ... }, pick = 3, on_choice = "picked" }   -- picked({1, 4, 5}); an empty list when cancelled
mod_shop{ currency = "bp", title = "Prize counter", items = { { item = ITEM.LEFTOVERS, price = 48 } }, on_choice = "shopped" }   -- shopped(purchases, last item)
```

- A page answers by a story function of **your** mod (`story_function`). A callback may queue the next page: a chain (a list, then a pick, then a shop) is how a menu is built. At most 32 pages in a row.
- **How many choices (0.9.13):** a page takes up to **256** choices (the list scrolls); 0.9.12 and older take only **64** and switch the mod off with "choices is a list of up to 64 texts" when a list is longer. A mod that must also run on those versions keeps a page to 64 choices and splits a longer list over several pages (a "MORE" choice that opens the next one). `start` goes up to 256 as well.
- `cancel = false` takes the B button away. A list with no `choices` is a text page with "OK". A pick has an extra "Done" row that works when exactly `pick` are ticked (START also confirms).
- **B on a pick page asks first (0.9.13):** if the player has ticked or un-ticked something since the page opened, B no longer throws the ticks away at once. A small game-style question comes up ("Keep your choices?") with two rows: **Keep choosing** (back to the page, every tick still there) and **Cancel** (the page closes as B did before: the callback gets an empty list). B on the question itself means Keep choosing. If nothing was changed, B closes the page at once as before. It is on for every `mod_pick` by default; `confirm_cancel = false` turns it off for a page, and `confirm_text = "Keep these moves?"` changes the question's words (up to 60 letters). 0.9.12 and older ignore both fields and close at once, so a mod can set them safely.
- `real = false` (mod_page): the page keeps the port's own drawn look even where the game's message window could show it (a page with `notes` or `columns` always does). The example mod asks for it on all its pages for now (its checks and the reviews were made with that look).
- `notes = { "...", ... }` (mod_page only): a line per choice. While the choices are up, the message window shows the title and the **chosen row's note**
  instead of `text` (the note alone, on two lines, when it does not fit beside the title). It follows the cursor, so a list can say what each row is
  and what A does with it. `text` still shows first when it is longer than one page. `start = n`: the cursor starts on choice n.
- A choice written `"LABEL\tRIGHT"` (a tab in it) shows RIGHT at the row's right end, in gold: stars, a cost, a price.
- **Stars and hearts in texts.** The game's fonts have no star, heart or filled dot, so the port supplies these four: `★` (U+2605), `☆` (U+2606), `♥` (U+2665), `●` (U+25CF).
  They show **everywhere your script writes text**: the game's own message windows (`say`, `notice`, `mod_page` text, the lines of a person's talk), pick lists and choice rows,
  the port's own pages, notes and the `mod_hud` box, on Windows, Linux and Mac alike. In the game's windows they are small letters the port makes at start-up, as tall as a capital
  and in the window's colour (a font that has no capital H gets none and shows the game's blank box); elsewhere the port draws them as shapes. Only the text your script writes
  is changed: the game's own texts are drawn exactly as before. The font's own `○` (U+25CB), `×`, `é` and arrows are drawn by the game's glyphs. (Before 0.9.13 the game's windows
  showed a white box for these four.)
- The **shop** sells one item at a time for the currency, checks the money and the bag (a full bag sells nothing and takes no money), and logs each sale. It never touches the player's money.
- **`currency = "money"`** (EXPERIMENTAL, branch climb): the shop sells for the player's **own money** instead (the game's P$, taken the way the
  game's own shops take it; the balance line says MONEY). No `define_currency` is needed for it. the example mod's travelling seller uses it (the
  climb's trainers pay their prize money as in the story). A mod that never names `"money"` sells only for its own currencies, as before.
- The **shop** looks like the game's own bag (its pictures, read from the player's disc): your `title` in the bag's name plate (short and in capitals reads best, e.g. `"PRIZE COUNTER"`;
  about 20 letters fit), the items in the bag's list with their price at the right, a window with the currency's name and balance and how many of the item the bag holds, and the bag's
  description box with the item's description: an item's own `desc` (`{ item = ITEM.LEFTOVERS, price = 4, desc = "Restores a little HP every turn." }`, up to 240 letters,
  three lines a page), else the game's own text when the game has it loaded (it keeps the item descriptions with its bag and shop menus, so in the field
  usually not: give `desc`). The last row is "Leave".
  It sells one item at a time for the currency, checks the money and the bag (a full bag sells nothing and takes no money), and logs each sale. It never touches the player's money. Its message line ("Thank you!", "Not enough ...", "The bag is full.") goes as soon as the cursor moves or another button is pressed, as in the game's own shops.
- **The real Mart screen (0.9.0).** Where a story function can wait (a person's talk), `mod_shop` opens **the game's own Poke Mart screen** instead of the drawn look: its clerk and
  greeting, its list with prices, the quantity box, "Is that all right?", the thank-you line, the item descriptions as the game has them; Sell is left out. The prices are the mod's, a
  purchase takes the mod's currency (never the money), and the money window says `<balance> <CURRENCY NAME>`. The `desc` of an item is not used there (the game shows each
  item's own description). The answer to `on_choice` is the same (purchases made, the last item whose number in the bag went up). `real = false` keeps the drawn look; from a MODS menu
  entry (no story thread to wait on) the drawn look is used anyway. For tests: `XD_MODSHOP_REAL=0` = the drawn look, `XD_SHOP_BORROW=<shop number>` = which of the game's shops the
  screen is borrowed from (default 0, a Poke Mart).
- **The PC box screen as a chooser.** `pc_pick{ on_choose = "fn", header = "...", count = 1, of = 3, note = "...", marks = {{box = 1, place = 3, text = "1", mark = "normal"}}, straight = true }`
  makes the game's own PC box screen a chooser: **A on a Pokemon** (party or box) does not open the PC's action menu (nothing can be moved, withdrawn or released) but calls your story
  function `fn(box, place)` (box 0 = the party, places 1-6; boxes 1 and up, places 1-30). Answer 1 for "chosen / taken off" (the game's decide sound) or 0 for "not allowed" (its "can't"
  sound). The function cannot show a page (the PC is running); it can call `pc_pick` again to change the `marks` (a frame and a short text over those icons: draw only) and the `note`
  line. The top of the screen gets a **header plate** in the PC screen's own colours (the dark red-violet rim of its "Party POKeMON" / "Cancel" plates): your `header` as its title ("Choose 3 POKeMON for the Battle Tower"), `count` and `of` as an "n of m chosen" badge (it turns green when `count >= of`; leave both out for no badge) and the real button pictures for A (choose) and B (done) in the player's controller style. The `note` is a thin line under the plate (why something was refused, what happens next). Marked Pokemon get a green frame with a soft fill and a numbered badge (`text`) on the corner (purple for `mark = "shadow"`). `straight = true`: the next PC the player opens (your script pushes the PC's floor 913) starts on the Pokemon screen and closes when it is left. `pc_pick(false)` ends it.
  `pc_pokemon(box, place)` reads that Pokemon like `party()` does (species, level, moves, item, nature, ability, ivs, evs, shadow, egg, ...) or gives `nil`. The Battle Tower uses it for
  "choose your three".
  `details = true` shows the held item and the four moves of the Pokemon under the cursor in the screen's own info box (under its level line; draw only).
- **A box of your own Pokemon in the PC (rentals).** `rental_box(members, "RENTAL")` puts Pokemon made from `members` (the same tables as `lend_team`: species, level, item,
  moves, nature, ability, friendship, ivs, evs) into the PC's boxes for the NEXT visit of the PC box screen, 30 a box, the box named by the text (up to 9 letters). Call it again to add
  more after the ones already in (a table handed to the game holds at most 400 entries: about 20 members a call). A call with another name than the call before starts on a
  box of its own, so groups never share a box; a name with more than one box gets numbers ("RENTAL 1", "RENTAL 2", then "GEN 4"...). At most 8 boxes in all. They are made with the game's own functions (real stats, PP, the
  summary as for any Pokemon) without moving the game's random numbers. While they are there the player's own PC (its 8 boxes, the item storage, the last box viewed; extra boxes are
  hidden) is kept aside; `rental_box(false)`, `pc_pick(false)` or `save_game()` put it back **byte for byte** (a reset or CONTINUE simply forgets them: the save never held them).
  Use it with `pc_pick` (A chooses, nothing can be moved or withdrawn): `fn(box, place)` then tells which one, `(box - 1) * 30 + place` in the order you gave them. The Battle Tower's
  rental challenges do this (tests/checks/battle_tower_rental_doubles.txt proves the card's party and boxes stay the same).
- Where a page can be used: from a **story function** (a story script's `lua "name"` command, a hook is not a place that can wait). The input is the game's own controller stream, so replays repeat the choices.
- **A question from a person (the normal way).** A page looks like a person talking, so the natural place for it is a person's talk. Put `lua "ask_person" 0` in the person's talk script (a person of `objects/<room>.json`
  whose `"talk"` names the script; the story-objects guide shows the whole thing); the Luau function queues the page and its answer comes back to a second story function:

  ```lua
  story_function("ask_person", function()
    mod_page{ title = "Guide", text = "Which snack do you like best?", choices = { "Sweet", "Salty", "Sour" }, on_choice = "ask_answer" }
  end)
  story_function("ask_answer", function(index)        -- 1, 2, 3; 0 when the player pressed B
    mod_page{ title = "Guide", text = "Ha! I will remember that." }   -- a text-only page: the person's answer, then "OK"
  end)
  ```

  The player walks up to the person, presses A, hears the person's line, then sees the question in the person's own message window with the choice box above it, answers, and the person goes on. Nothing forces you to use a person:
  a mod may also show a page from any other story function (a room script, a menu action), and it looks the same.
- **An action on the MODS page:** `add_menu_entry{ id = "tower", label = "BATTLE TOWER", run = "tower_menu" }`. With at least one entry, the field menu's **SETTINGS** page has a **MODS** button (the first row of its MEMO page). It opens a page
  in the same bag style that lists the actions (at most 8 in all: DEX HELPER, QUICK HEAL, BATTLE TOWER...); the button is not there when no mod adds one. Choosing an action runs its story function while the game is frozen (the pages it queues are shown over that page). Not from there: `save_game`, battles (they need a game thread that can wait).
  Like SETTINGS itself this is off in replays and scripted runs, so its effects are not part of a recording: for anything that must replay (a tower run) start it from a story script (a person in a room), not from the menu.
  A PC or PDA screen entry is **not built**: those are the game's own screens with their own layout (a mod can add the field-menu entry only; `where = "field"` is the only value).

### Button names and pictures: `button_label` (needs 0.9.13)

A prompt such as "Press A" should name the button the player really presses. `button_label("A")` tells you, the same way the game's own
menus do (the Button pictures setting, "auto" = the controller or keyboard the player used last, and the player's own controls):

```lua
local b = button_label("A")
-- on an Xbox controller:  { device = "xbox",        label = "A",     icon = "xbox_a",    bound = true }
-- on a PlayStation pad:   { device = "playstation", label = "Cross", icon = "ps_cross",  bound = true }
-- on the keyboard:        { device = "keyboard",    label = "Enter", icon = "key_enter", key = "enter", bound = true }
-- GameCube pictures:      { device = "gamecube",    label = "A",     icon = "gc_a",      bound = true }
notice("Press " .. b.label)
```

- The name you ask with is the GameCube button: `"A" "B" "X" "Y" "Z" "L" "R" "START"`, the D-pad `"UP" "DOWN" "LEFT" "RIGHT"`, the main stick
  `"STICK_UP" "STICK_DOWN" "STICK_LEFT" "STICK_RIGHT"` and the C-stick `"C_UP" "C_DOWN" "C_LEFT" "C_RIGHT"` (capitals or not). An unknown name gives `nil`.
- `device` is `"gamecube"`, `"xbox"`, `"playstation"`, `"switch"`, `"nso_gamecube"`, `"generic"` (any other controller, named like an Xbox one) or `"keyboard"`.
- `label` is the short text on that button for that device. If the player has nothing bound to the button, `label` is `""` and `bound` is `false`.
- `key` is only there for the keyboard: the key's name as the player's `settings.ini` writes it (`"enter"`, `"space"`, `"x"`, `"lshift"`).
- `icon` is the name the port's own button pictures use. In a minigame, `mg_button` draws that picture for you ([minigames.md](minigames.md)).
- `on_input_changed(function(device, previous) ... end)` tells you when the answers changed (a controller was picked up, the setting or the
  controls were changed), so you can redraw your prompts. It never fires in the middle of another script of yours, and does not fire for
  the start-up value: ask once when your room or screen opens as well.

**For showing only.** The answer is not part of the game: what a button is called must never decide what your mod *does* (a prize, a
battle, a flag). Two players on different devices have to get the same game. To make that safe, while a recording is played back, a
battle replay is watched, or an online battle room is set up, `button_label` always answers with the GameCube's own buttons
(`device = "gamecube"`) and `on_input_changed` stays quiet. Nothing happens in the game unless your mod calls it.

### A full screen of your own: minigame

A mod can put up a full 640 x 480 screen of its own (slots, roulette, cards) from a person's talk and come back to the same spot with a
number: see [minigames.md](minigames.md).

### A box in the corner: mod_hud

A few lines of your mod's own in the top right corner of the field while the player walks (a run's progress, a tower's streak). It is **drawn only**:
the game never reads it, nothing of it goes into a save or a recording, and a mod that never calls `mod_hud` has none.

```lua
mod_hud{ title = "AREA 2  WINDY LEDGE", floor = room("climb_valley"),
         lines = { "NEXT: PAD 4  Lv 14", "Prize: after pad 6" },
         track = { count = 10, done = 3, gold = { 3, 6, 9 }, red = { 10 } } }
mod_hud()   -- takes your box away
```

- `title` (gold, up to 40 letters), `lines` (up to 5 texts of up to 48 letters), both optional but not both empty.
- `floor`: only in that room (use `room("name")`); without it the box shows in any room.
- `track`: a row of `count` diamonds (up to 20): the first `done` filled green, the next one blinking white, a gold dot under the ones in `gold`
  (a prize after it), a red rim on the ones in `red` (a boss).
- `layout = "bar"`: one slim line instead of the box (title, `right`, the track, the ball count and the lines side by side on a see-through dark plate);
  `"box"` (the default) is the window above. `corner = "top_left"` puts it in the top left corner (default `"top_right"`).
- `right`: a short text (up to 16 letters) at the right end of the title, in white (`"L4"`, `"3 of 10"`).
- `ball = n`: the game's own Poke Ball picture and `×n` (any count your mod keeps: `item_count(ITEM.POKE_BALL)` for the balls in the bag).
- It stays away by itself while a battle runs, while any page is up (yours, the port's, the SETTINGS / MODS pages) and while one of the game's own
  windows is up (the field menu, a person talking), and while the screen fades or stays faded out (a room change, a battle starting). One box at a time: the last call wins (a call from another mod replaces it; `mod_hud()` only
  takes away your own).
- It keeps what you gave it until you change it: set it again when your numbers change (after a battle, from `on_room_ready` for a CONTINUE).
- Works from a story function and from a hook (it waits for nothing).

### Experience rules: exp_rules

(EXPERIMENTAL, branch climb.) A mode or challenge of your own can change how fast the player's Pokémon grow:

```lua
exp_rules{ percent = 250, level_cap = 42 }   -- every battle's experience x2.5, nobody gains past level 42
exp_rules{ percent = 100, level_cap = 100 }  -- back to the game's own
exp_rules{ team_exp_share = true, friendship_gain = 2 }   -- the whole team shares the experience, friendship grows twice as fast
```

- `percent` (10 to 1000; 100 = the game as it is): every gain from a battle is that percent of what the game works out, and the game's own "gained N EXP. Points!" line
  shows the new number. It acts where the cheat "more experience" acts (`games/xd/src/cheats_hooks.cpp`) and multiplies with it. Below 100 the difference is taken off,
  never below the start of the Pokémon's level (nobody ever loses a level). A purified Shadow's stored experience is scaled the same way.
- `level_cap` (1 to 100): no Pokémon gains experience past that level (and a RARE CANDY "has no effect" there), using the game's own limit, the one the level cap
  challenge uses; with both, the lower one wins. Pokémon already above it keep their levels.
- `team_exp_share` (true / false): true makes the whole team share the experience (the bench gets half what a Pokémon that battled gets) **with every rule set**, whatever the
  player's setting "Exp. Share for the whole team" says, while the mod's rules stand; false gives the player's setting back. The story game never changes.
- `friendship_gain` (1 to 4; 1 = the game's own): every friendship GAIN (a level-up, a vitamin, a walk...) counts that many times, for a Pokémon's own friendship and a Shadow
  Pokémon's pooled friendship. Losses stay as they are. It acts at the game's one friendship change (`pokemonGetFriendFormPokemonFriendFilterId`, renamed in `games/xd/CMakeLists.txt`).
- Either field may be left out. The rules stay until changed, the script is switched off or the game starts again: set them again from `on_room_ready` after a CONTINUE.
- Not in a save, not in a recording; a replay of a run made with them needs the same mod. A mod that never calls `exp_rules` changes nothing.
- Example: the example mod (`tools/story/examples/battle_run/battle_run.lua`, its `EXP` table; `tools/story/examples/battle_run_exp_sim.py` works out the numbers).

### What a Pokémon needs to evolve: `evolution_items`, `evolves_by_friendship`

- `evolution_items(species)` gives the item numbers that make that species evolve **in the run's rules**, read from the game's own evolution record and, with the Gen 4 rules, the
  Gen 4 list (stones, held items such as Metal Coat or King's Rock, the Linking Cord for trade evolutions), plus the species' Mega Stones where the run has Mega Evolution on.
  A level, a sex or friendship is not looked at. Nothing is hard-coded: a mod or a rule set that changes the evolutions changes the list.
- `evolves_by_friendship(species)`: true when one of its evolutions waits for friendship.
- `give_party_pokemon{..., friendship = n}` (0 to 255): the friendship the new Pokémon starts with.
- Example: the example mod's prize list adds the items its party needs (and a Soothe Bell for a friendship evolver) while someone needs them.

### Saving from a script

```lua
local r = save_game()      -- r.status: "saved", "not_here", "in_battle", "other_save", "card_error", "not_allowed"
```

The game's own save job, with the checks a normal save has: not in a battle, only where the game allows saving (its own "may save here" flag), a real memory-card result. One more: a card that holds **another
trainer's save is never written over** (the normal save asks the player; a script cannot ask). Only from a story function (not from a hook, which cannot wait for the card). The numbers your mod keeps are written
with the save, so a "save before every battle" lands both together.
The game's own "Saving..." and "Saved" messages wait for the player's A button, as in the save menu, and `save_game()` returns when the save is done. A test that saves from a script has to press A a few times after the call
(`tests/checks/mods_script_save.txt` does).

### A mod's own storage

Saved numbers hold 256 numbers. For a collection of hundreds of things (every Pokemon line caught in a run, a shop's stock, a list of records) a mod keeps
**records** in collections of its own:

```lua
store_put("box", 263, { species = 263, caught = 1, iv_hp = 14, shiny = 0, nick = "ZIGGY" })   -- true; key = a whole number or a short text
store_get("box", 263)      -- the record (a table), or nil
store_remove("box", 263)   -- true when there was one
store_keys("box")          -- every key of the collection (texts, in sorted order)
store_count("box")         -- how many records
```

- A record is a flat table of fields: whole numbers, `true`/`false` (kept as 1/0) and texts of up to 200 letters; at most 32 fields. Names (collection, key, field)
  are 1 to 48 characters. A mod has at most 32 collections of at most 5000 records. Only your mod sees its own collections.
- Where they live: in the **save extension** next to the save (`docs/modding/save-extension.md`, section `modstore`), written with the game's own save (a
  script's `save_game()` or the player's) and read back at CONTINUE, paired with exactly that save. A record changed after the last save is gone when the
  player resets, as a flag is. The section is **required**: a save whose mod storage is missing or does not belong to it is refused with a message rather
  than played without it. Nothing is written while no mod has stored anything, so the plain game and other mods never get the section.
- `tools/story/examples/battle_run/battle_run.lua` keeps the run's box this way (one record per evolution line, the best IVs of every catch).

### Party and PC box

```lua
party()                         -- each member also has ivs (6 numbers: HP, Atk, Def, SpA, SpD, Spe), shiny (0/1), shadow_row (0 = not a Shadow) and,
                                -- for a Shadow Pokemon's record, heart (its heart gauge) and purified (0/1)
                                -- and pp (the PP of each move in `moves`, same order; 0.9.12)
box_pokemon(box, place)         -- the same for a PC box place (1-based), nil when it is empty
party_box_swap(slot, box, place) -- the party member and that box Pokemon change places: true, or false + a log line
evolutions(species)             -- the species it evolves into (a list)
first_evolution(species)        -- the earliest species of its line (itself when nothing evolves into it)
```

- `party_box_swap` does it the game's way: the party member goes into the box place through the game's own PC call (healed, as a deposit heals; a Shadow
  Pokemon's record now says "in the box"), the box Pokemon takes the party slot (its Shadow record now says "in the party"). Refused in a battle and for an
  empty slot or place.
- **A Pokémon made to measure** (EXPERIMENTAL, branch climb; a run's team, a reward):

  ```lua
  give_party_pokemon{ species = SPECIES.ZIGZAGOON, level = 10, ivs = { 31, 20, 20, 15, 15, 31 } }          -- plain: the game's gift, moves as learned
  give_party_pokemon{ species = SPECIES.EEVEE, level = 10, moves = { MOVE.BITE, MOVE.QUICK_ATTACK }, shiny = true }
  give_party_pokemon{ species = SPECIES.ZIGZAGOON, level = 10, shadow = 84, heart = 2500 }               -- a Shadow Pokémon on Shadow row 84
  release_party_pokemon(slot)     -- the party member leaves for good: true, or false + a log line
  reset_shadow_row(row)           -- a Shadow row's record back to "never met": true, or false + a log line
  give_party_pokemon{ species = SPECIES.EEVEE, level = 10, shiny = true, ability = 1, hidden_ability = true, extra_move = MOVE.WISH }
  heal_party_pokemon(slot, { hp = 50 })              -- also hp = "full", revive = "half" | "full", status = true, all = true
  ```

  `give_party_pokemon` puts the Pokémon into the **party** only (never the PC box) and answers `{status = "party" | "no_room" | "already_have" | "bad" | "refused", slot}`. Plain: the game's own gift (as `give_pokemon`),
  `moves` a list of up to 4 (left out: the moves it would know at that level). `shadow = <row>`: the game's own Shadow gift (as `give_shadow_pokemon`) as **that species** (the row's species is the asked one for
  the gift and put back after it, as `set_trainer_team` does after its battle), with the row's Shadow moves (`moves` on a Shadow Pokémon: its Shadow moves stay where the game put them, and the asked moves, in order, take the other places; a move asked beyond those goes under the Shadow move, where it shows once the Pokémon is purified; left out: the places stay as the game made them). **`shadow_moves = {a, b, c, d}`** (a Shadow only, up to 4; step 17) is the other way, where the Shadow chooses all four places: each number is the move of that place. A number from `356` to `373` (the game's 18 Shadow moves) is written into that place of the row's own list of Shadow moves (`darkWaza`, the four numbers the game shows while the heart is closed); any other number is the Pokémon's own move of that place. The game's own rule then does the rest: a place with a Shadow move shows it, a place with an own move shows `?????` until the heart's level reveals it (the first place after the first, up to three) and shows itself once the Pokémon is purified. All four Shadow, all four own, or a mix are all allowed. **`under = {x, y, ..}`** gives the Pokémon's own moves (in order) for the places that hold a Shadow move: they are the moves it shows after purification, so there is no empty place and no move twice (leave out moves the Pokémon already has among its picks). A Shadow with no Shadow move at all fights with Struggle until its heart opens enough to show its moves, as the game does when nothing can be used. The row's first Shadow-move list is put back whenever the row is made meetable again (`reset_shadow_row`, a release, `box_clear`) or given without `shadow_moves`, so a trainer's Shadow on a reused row has the data file's moves; `heart` = its heart gauge (the game's raw number: the caught event's and `party()`'s `heart`).
  Then `ivs` (one number for all six, or a list of 6: HP, Atk, Def, SpA, SpD, Spe) are written and the stats worked out again by the game's own rule (`pokemonResetBasisStatus`; it stays at full HP), and
  `shiny = true` changes the personality as a team member's `shiny` does (nature and gender kept). Refused in a battle.
  `ability = 0 | 1` picks which of the species' two abilities it has (XD has two slots). `hidden_ability = true` gives the port's hidden-ability mark
  ([GEN57.md](../GEN57.md) "Hidden abilities"; `xd_hidden_ability.h`) only where that rule is in force (Gen 5-7 rules with a table) and the species has one: the
  answer's `hidden` (true / false) says whether it was given, so a script can fall back (the battle run passes `ability = 1` too). `extra_move = <move>` writes one
  more move into the first empty move slot (the 4th when all are taken; nothing when it already knows it), full PP: for a Shadow Pokémon it is one of the moves it
  shows once purified. (EXPERIMENTAL, branch climb, step 6.) `species_info(n).egg_moves` lists the species' egg moves as the game's table holds them
  (`PokemonData.kowaza`, up to 8; usually only a line's first species has any).
  `heal_party_pokemon(slot, {...})` heals a party member the way a healing item does outside battle, for a mod's own "use it now": `hp = n` adds n HP (never past the
  maximum; a number below 0 takes HP away, never below 1, answer `"hurt"`: a trap, or a test that needs a hurt team), `hp = "full"`, `revive = "half" | "full"` brings a fainted one back (a fainted one is otherwise not healed: status `"fainted"`), `status = true` cures
  poison, burn, sleep, freeze, paralysis and confusion (the game's `pokemonInitJoutaiDataId` 3-8), `all = true` is the game's own full heal (`pokemonAllKaihuku`:
  HP, status, PP; revives too). Answers `{status = "healed" | "no_effect" | "fainted" | "no_pokemon" | "refused", hp, max_hp}`; refused in a battle. Nothing runs unless a
  script calls it. The battle run (the example mod) uses it for a healing prize's "use now".
  `release_party_pokemon(slot)` clears the record and moves the members after it up one place (the game's party keeps no gaps); a released Shadow's row goes back to "never met" when no other Pokémon holds it.
  Give the replacement in the same story function when the party would be empty. Use it only for a party that is the mod's own (a mode with its own save): a story save's Pokémon are the player's.
  `reset_shadow_row(row)` makes a Shadow row meetable again: its record is made as a New Game makes it (not snagged, not purified, the row's first heart gauge: deck.cpp `deckInitDarkPokemon`); refused while a party or PC box Pokémon holds that row.
  The battle run uses all three for its **team builder** (below). Proof: `tests/checks/climb_mode.txt` (in the mode: the New Game's Eevee released, a purified shiny Eevee given plain with IVs
  31/30/29/28/27/26, Shadow Zigzagoon and Rattata given on rows 84 and 85, the Shadow rows 84-127 reset).
- **The battle run's team builder** (tools/story/examples/battle_run/battle_run.lua, `HEART` table): at every run's start a page lists the run box's lines with a Heart-point price (by the base stat
  total of the line's LAST evolution, its "strength": under 330 = 1, under 400 = 2, under 460 = 3, under 500 = 4, under 540 = 5, under 600 = 6, else 8 (step 6; the page's
  last row HOW COSTS WORK explains it); taken as a Shadow 1 less, at least 1; a purified one taken as a normal Pokémon pays full price; a shiny costs
  nothing extra). Budget 10, +1 for every new boss beaten, at most 20. The first row (START RUN) takes the suggested team (the last run's team when it still fits, else the cheapest lines); choosing a line
  cycles it: not in the team -> Normal (purified only) -> Shadow -> not in the team; the row before the last switches the moves of normal ones between "as learned" and "strong attacks". In the mode the last run's party leaves
  (release), the Shadow rows no Pokémon holds are reset, and the team is given with `give_party_pokemon` at level 5; each Shadow's heart gauge is written back to its box line at the run's end (purified at 0).
  A shiny line (step 6) is given with its hidden ability (else its second ability) and the egg move drawn when it was caught.
- **the example mod's pads** (step 6): 10 areas of 10 pads in the one room; every pad is a trainer (a double battle) with 0-2 Shadows (a Cipher Peon when it has any; the climb's
  first pad always 2), team size 2 growing by one every 25 pads (a boss one more, the final boss 6), levels from 8 at pad 1 in even steps to 100 at the final boss (a boss
  3 above its area). Prizes after pads 3, 6, 9 (1 of 3) and each boss (1 of 5); a healing prize asks USE NOW (which Pokémon: `heal_party_pokemon`) or KEEP FOR BATTLE (the bag).
  The only free heal: after a boss (and a lost climb) the room's script heals and revives the team (`Hero.recoveryPokemon`). A trainer's Shadow takes the first row of
  its slot's range (slot 1: 84-97) no Pokémon holds, made "never met" again (`reset_shadow_row`), and is shiny at 1 in 128.
- **the example mod step 9**: the player reads LEVELS (L1 .. L10 of an area), never "pads" (the code and its logs keep the old word). Snagging is
  20 % easier in the mode only: the mod's own Shadow rows 84-127 have catch rate 144 (was 120) in its data file, no port change. Every climb starts with at
  least 5 POKé BALLS (`item_count`, topped up). The look's variants wait for the pick as saved numbers (`lua ui_hud 1`, `ui_level`, `ui_stars`, `ui_snag`,
  `ui_runs`, `ui_names`; 0 = the first choice).
- **Putting a party or a bag away** (EXPERIMENTAL, branch climb, step 7: a mode with several runs at once):

  ```lua
  party_stash("slot1")        -- the whole party put away under that name, the party is then empty: the number put away (false + a log line when refused)
  party_restore("slot1")      -- brought back (after any Pokemon already in the party): the number back; the stash is gone after it
  stashed_party("slot1")      -- what is put away: a list of {species, level, shadow_row} (empty when nothing)
  bag_stash("slot1")          -- the bag's balls, items, berries, TMs and colognes put away, those pockets emptied: the number of slots put away
  bag_stash("slot1", { "balls", "items" })   -- only those pockets ("balls", "items", "berries", "tms", "key_items", "colognes")
  bag_restore("slot1")        -- those pockets emptied and filled from the stash again, slot for slot
  bag_clear()                 -- those pockets emptied for good (no copy kept); `bag_clear({ "items", "tms" })` only those: the number of slots emptied (0.9.12)
  set_money(0)                -- the player's money becomes that number, 0 to 9999999 (0.9.12; `on_money_changed` hears it)
  ```

  A stash keeps each party Pokémon's **whole record** and, for a Shadow Pokémon, its **Shadow row's save record** (heart gauge, purified, where it is), so
  nothing about it changes while it is away; the row is not reset when the party is put away, and `party_restore` writes it back (left as it is, with a log
  line, when another Pokémon holds that row by then: give each set of Pokémon rows of its own, as the example mod's slots do). Bag slots keep their places. A
  name is 1 to 24 letters; stashing under a name already in use is refused (nothing is ever overwritten), restoring into a party without room is refused, and
  all of them are refused in a battle. The stashes live in your mod's storage (the collection `"~stash"`, saved with the save: `store_*` may read it but
  should not write it) and hold the PC's in-memory records, so they are read back by the port only. Nothing runs unless a script calls them
  (`games/xd/src/script_store.cpp`, "STASHES").
- **the example mod's run slots** (step 7): up to 3 climbs at once in the mode. The slot page (title `the example mod  RUNS`) comes at the first pad stepped on after
  the mode starts (or CONTINUE), on pad 1 whenever the live run is further up, and from the MODS page's the example mod RUNS: one row per slot,
  `1: A1 P3 ZIGZAGOON +2` (area, the next pad, the team's first Pokémon and how many more: the choice box holds about 22 letters) or `2: NEW RUN`. Choosing another slot puts the live slot's party and bag away
  (`party_stash` / `bag_stash` under `slot<n>`) and brings the chosen one's back. Each slot has its own run values (`s<n>_area`, `s<n>_pad`, ...), team, bag
  (the Luau's `SLOT_BAG = false` shares one bag) and Shadow rows (slot 1 rows 84-97, slot 2 98-111, slot 3 112-125); the box, the bosses beaten (the
  Heart-point budget), the best pad and the run count are shared. Tests: `lua slot_switch <n>` does what the page's choice does (a free slot starts a run with
  the builder's suggestion), `lua slot_report 0` logs every slot's line, `lua test_prize 1` makes every prize pick's first prize the plain 3 POKe BALLS with no "You got" page after it (a check's inputs then do not depend on which prizes come).
- **A catch with a full party.** The game sends the new Pokemon to the PC box. `on_pokemon_caught(function(species, level, slot, shadow, e) ... end)` gets
  slot 0 then, and `e.box` / `e.box_slot` say where it landed (`e` also has ivs, shiny, shadow_row). The handler runs inside the battle, where nothing can
  wait: keep the place, and after the battle (a story function) offer a page "who goes to the box?" that calls `party_box_swap`. The battle run's `pad_swap`
  does exactly that.

### The game's PC box as a chooser, and purifying (step 11, EXPERIMENTAL, branch climb)

```
box_put(slot, box, place)       -- a party Pokemon into an EMPTY PC box place, the game's deposit (healed; its Shadow record's place = that box); the party closes up
box_clear(box, place)           -- a PC box place emptied for good (a Shadow row nobody holds any more back to "never met")
pc_pick{on_choose = "fn", header = "...", note = "...", straight = true, look = "small",
        marks = {{box = 1, place = 1, text = "...", mark = "normal" | "shadow"}, ...}}   -- on / changed (the one pc_pick, see "The PC box screen as a chooser")
pc_pick(false)                  -- off: the PC is the game's again
purify_party_pokemon(slot)      -- {status = "purified" | "not_shadow" | "already" | "refused", level_from, level, exp, learned = {...}, wanted = {...}, moves = {...}}
evolve_party_pokemon(slot)      -- {status = "evolved" | "stopped" | "none" | "refused", species}: the game's own evolution scene, now, when it should evolve by level
name_entry{title = "...", max = 7, text = "..."}   -- the game's own name-entry keyboard; the text typed (or `text` when DONE is chosen on an empty field), nil = refused
mod_shop{currency = "money", ...}                  -- from a story function: the game's REAL Poke Mart screen (real = false: the drawn bag look)
learnset(species)                                  -- {level = {{move, level}, ...}, machines = {move, ...}, egg = {move, ...}}: what the species can know (read only)
mod_pick{look = "bag", title, text, choices, notes, chosen = {1, 3}, pick = 4, prompt = "TICK", on_choice}   -- a pick in the bag's look (see below)
```
- `pc_pick` is the same call the Battle Tower uses (one implementation in `games/xd/src/script_ext.cpp` since the 0.9.0 merge). Two things the example mod
  added: `look = "small"` draws its look instead of the Tower's (a frame round a chosen icon with the `text` in a small dark box at the icon's lower right corner;
  `header` / `note` one small window at the top right, tight round the words, only while the box page shows), and a page the `on_choose` function asks for
  (`mod_pick`, `mod_page`) is shown over the PC screen before the box goes on (the PC's own game thread waits for it as a story function does).
- `purify_party_pokemon` does what the Relic Stone does to one party Shadow without its scene and windows (pokemonRelive.cpp `reliveCeremonyAll` /
  `_expRecover`, steps from the decomp): full heal, the Shadow record purified (its own moves come back), friendship, then the stored EXP + the row's bonus
  with the game's own level steps (stats worked out again, each level's moves learned into a free slot). With four moves known a move is not learned: it is
  in `wanted`. The level cap (`exp_rules`) holds. No evolution, no ribbon, no nickname question.
- `evolve_party_pokemon` (step 12, EXPERIMENTAL, branch climb) runs the decomp's field wrapper `PortXD_FieldEvolve` (menuField.cpp: `pokemonEvolutionCheck`,
  the field's freeze, `pokemonEvolutionAll`): "What? X is evolving!", B stops it as at any level-up, the scene asks "forget a move?" itself. Only from a story
  function (a thread that can wait), never in a battle; `none` = nothing to evolve into at its level now. the example mod calls it after a purification page
  (`tests/checks/climb_purify_evolve.txt`).
- `name_entry` (step 12, EXPERIMENTAL, branch climb): the game's name-entry keyboard (menuNameEntry.cpp mode 6, the one the Colosseum Battle rule name uses:
  a plain text, no model behind it) with the mod's `title` (plain letters, digits and marks; a text of the port's message bank, reserved only when a mod's
  script names `name_entry`) and at most `max` letters (1-10); the game's own "Is X OK?" ends it. The keyboard has no "leave": B takes letters back, DONE
  on an empty field takes `text` (the game asks "Is `text` OK?"). The answer is what the player sees (capitals and small letters as typed). Only from a story
  function. The title and length go through the decomp's PC hooks `menuNameEntryPortTitle` / `menuNameEntryPortMaxLen` (snapshot a093892f, the same the
  online lobby's room code uses) for the one call (the 10 letter boxes stay; the decomp hides the boxes past `max` in a later snapshot). the example mod types its run codes there
  (`tests/checks/climb_run_code.txt`).
- `mod_shop{currency = "money"}` from a story function (step 12, EXPERIMENTAL, branch climb): the same real Poke Mart screen as any `mod_shop` (see "The
  real Mart screen (0.9.0)"), but the money is the game's own: the game's own money window, the game takes the money itself (`tests/checks/climb_seller.txt`).
- `mod_page{..., columns = n}` (2-8): the choices as a word board in a window of its own (the d-pad moves in both directions). (the example mod typed its run
  codes on one in step 11; step 12 uses `name_entry`.)
- the example mod (step 11): in the mode a new climb's page (CHOOSE MY TEAM / RUN CODE / MOVES / HOW HEARTS WORK); CHOOSE MY TEAM fills the PC with every box
  line as a real Pokémon (`give_party_pokemon` + `box_put`, a Shadow line as the Shadow it is while a row is free), the room opens the PC straight on
  its box screen, A takes a Pokémon along within the hearts; when it closes the boxes are emptied (`box_clear`) and the team given. Proof:
  `tests/checks/climb_pc_pick.txt`. A team Shadow whose gauge reaches 0 is purified after the battle (`purify_party_pokemon`) and one page says its new level
  and moves.
- `learnset(species)` (step 13, EXPERIMENTAL, branch climb): the species' level-up list (`level`: move + the level it comes at, in the game's table order),
  the TMs it takes (`machines`: machines 0-49, the HMs left out) and its egg moves (`egg`), from the game's tables. Read only.
- `mod_pick{..., need = {rows}, need_note = "words"}` (step 18): at least one of the `need` rows must be ticked before the page can end. START or Done with none of them ticked is refused: the game's own "no" sound, and `need_note` shows in the description box until the next press. (the example mod: a Shadow Pokémon must keep a Shadow move.)
- `shadow_moves(row)` (step 18): the Shadow moves (numbers) the disc gives the Pokémon of that Shadow row, as the disc had them (a list; empty when the row has none or there is no such row).
- `mod_pick{look = "bag", ...}` (step 13): the pick page in the bag's look (the shop's list: a row per choice with an X on the ticked ones, the window at the
  upper right with `text` in gold and "n / pick", the chosen row's `notes[i]` in the description box, `prompt` beside the A button). `chosen = {rows}` are
  ticked when it opens; 1 to `pick` rows may be ticked; START or the Done row ends it; B answers an empty list (leave things as they were). Step 14:
  `kinds[i]` / `infos[i]` are two small lines in that window for the chosen row (a move: its type beside "n / pick", then POW / ACC / PP).
- A page asked for from `pc_pick`'s `on_choose` is shown over the PC screen before the box goes on (the answer's function runs on the PC's own game thread, which
  waits for the page as a story function does): the example mod opens the moves page there.
- the example mod (2026-12-15): the moves page opens for EVERY picked POKeMON (normal or Shadow) and lists all the moves it can learn: every level-up move at any
  level, its TM and tutor moves (`species_moves`), no egg moves; a SHINY line also gets its egg moves (the unlock). A Shadow has the Shadow moves too, first. A climb starts
  with 0 money (`START_MONEY`) and the 5 balls. (Step 14, before that: only the level-up moves up to its level, no TMs.) The row's note is the move's own description text (`move_info(m).description`, the text the summary shows; long ones turn their pages by
  themselves in the bag's description box). The team plate in the PC has its words centred inside the window's broad sides. When L5's event is the seller, the
  booth's person is opened again with the PokeMart clerk's model (People.close, then People.floorReadCharacter with 0x17220400 = people_archive's shop_m_0000, as
  the game's own M6_out script does); the other three events keep the booth's own person. Typing the word TRYBOX on the RUN CODE keyboard puts four purified
  lines in the box (a try-out aid for testers).
- the example mod (step 13, review of step 12): taking a purified POKeMON along in the PC opens its MOVES page (the bag look: the level-up moves up to the
  team's level, its egg moves and the TMs it takes that a foe of that level may have too; four may be ticked; the ticked ones are the moves it had when last chosen,
  kept in the box line as move1..move4, else the last four it learned). A Shadow chooses too (step 17): its SHADOW MOVES page lists all of the game's Shadow moves first and its own moves after them, and any four may be ticked: all Shadow, all normal or a mix (kept apart as smove1..smove4 in the box line; step 16's three picks beside Shadow Rush are read as Shadow Rush plus those). A normal pick shows `?????` until the heart opens as the game does; when it is purified the picks that are its own moves stay, and the places that held a Shadow move show its own moves not picked (`shadow_moves` / `under` of `give_party_pokemon`, with the shown and kept moves written in the log: `Shadow places ... record (raw) ... shown now ...`). The team's header in the PC is one small plate.
  L5's event person: stepping up does nothing, the person standing at the booth starts the event when talked to (`talk_battle_trainer5`; tests that cannot face him
  say `lua test_step_events 1`).
- the example mod (step 12): the box lines are in NATIONAL POKeDEX ORDER in the PC (`species_info(n).dex`), so a new catch takes its place
  among them; the hearts are cheaper and the budget bigger (15, +1 a new boss, up to 25; prices 1/2/3/4/5/7/9 by the final form's base stat total at
  400/460/500/540/600/640; a Shadow 1 less): a normal early team of 4-5 fits, three lines that grow to 600 never do at the start. Run codes are seven
  letters without vowels (20^7 = 1,280,000,000), typed on the game's keyboard (`name_entry`). The seller is the game's real Mart. A purified Pokémon past
  its evolution level evolves at once (`evolve_party_pokemon`). BATTLUS is a story-deck trainer row with his look (battle_run_data.py), so he fights with
  the climb's team. `SNAG_PARTS_ON = false` in battle_run.lua switches the Snag Machine parts off.

### A mode of your own (VS MODE row, its own save)

```lua
add_menu_entry{ where = "vs_mode", id = "run", label = "BATTLE RUN", info = "One line under the menu.",
                room = "my_room", entrance = 0, story = 25 }
mode()            -- "<mod>/<id>" while the game runs in your mode, nil in the player's own game
leave_mode()      -- (a story function) start the game again on the player's own save, at the title menu
```

- **The row.** `where = "vs_mode"` puts a row in the title menu's VS MODE submenu, after ONLINE BATTLE (when that is offered); Back moves down.
  At most 2 such rows in all (the window has room for no more); the label at most 20 letters. Call it at the top of your script (when the
  script loads), so the row is there when the title menu opens.
- **Its own save.** Choosing the row starts the game again (as a soft reset does) on a memory card of the mode's own:
  `<data folder>\mod_modes\<mod id>\` (with `XD_CARD_DIR` set, as in tests: `<XD_CARD_DIR>\mod_modes\<mod id>\`). The first time it holds no save,
  so the game goes straight to NEW GAME (the game's own "start a new story?" and name entry stay); later it goes straight to CONTINUE. While the
  mode runs, the player's story save, its PC boxes and its playthrough files are not opened at all, and settings.ini / mods.ini are read but never
  written (changes made on the SETTINGS page last only for that run). Your mod's own storage (`store_*`, saved numbers) lives with the mode's save.
  **Starting over (0.9.13):** the launcher's Save page has a card "Saves of mods' own modes" with **Start a new save...** for each such mod that has a save. After a
  question it moves the mode's folder aside into `<data folder>\save_backups\mode_saves\` (never deletes it), so the next start of the mode goes to NEW GAME again.
- **No story opening.** A New Game in the mode does not go to the story's first floor: the hero arrives in `room` (one of your mod's own rooms, by
  its name) at `entrance`; a second later the dev menu's story point `story` is set (0 = none; 25 = after the Snag Machine, as the battle run
  needs) and the hero is brought back into the room. Whenever the hero is on any other floor while the mode runs (a room exit, a story point's own
  floor), he is brought back to the room's entrance.
- **Leaving.** `leave_mode()` from a story function (for example an `add_menu_entry{ id = "leave", label = "LEAVE ...", run = "leave_run" }` that
  you add only `if mode() ~= nil`): the game starts again at the title menu on the player's own save. False when the game is not in a mode or in a
  battle.
- **Without loading the mod: `modes` in mod.json (0.9.10).** A mode's mod is a `new_playthrough` mod, so it is not loaded into a story save that was
  started without it. To show its VS MODE row on any save anyway, write the row in `mod.json` as well:
  `"modes": [{"id": "run", "label": "MY MODE", "info": "One line.", "room": "my_room", "entrance": 0, "story": 25}]`
  (the same fields as `add_menu_entry{ where = "vs_mode" }`; `entrance` and `story` may be left out). The game shows the row whenever the mod is
  switched on, and loads the mod only when the mode starts. Keep the row in the script as well: the script's row is the one used while the mod is loaded.
- **A mode's mod stays out of the story (0.9.12).** A mod that has `modes` in mod.json is for its mode only: NEW GAME on the title, and CONTINUE of a
  story save, do not load it at all. None of its rooms, replaced files, data, scripts or story points are in that game, the New Game screen does not
  offer it, and it is not written into the story's playthrough. A story save that listed such a mod before simply does not load it any more; the
  save is not changed or broken. The game writes one plain line to its log (`[mods] <id> is a mode-only mod ... not loaded into the story`).
  Only the mode's own start (VS MODE, then the row) loads the mod, as before. If your mod has `modes` and also adds things the story should
  have (a new place on the map, story rows), write `"also_in_story": true` in mod.json: then the mod is loaded into the story as any other, and
  into its mode too. A mod with no `modes` in mod.json (a mode made only by the script's `add_menu_entry`) is not affected.
- How it is done (src/mod_mode.cpp): the mode is `XD_MOD_MODE=<mod>/<id>` in the environment of the restarted game (the restart intent of
  save_picker.cpp chooses NEW GAME or CONTINUE); `xd::CardRoot()` answers the mode's folder while it is set. The game hands only the VS MODE
  row 2 to the port (menuTop.cpp's PC hook), so an A on a later row is answered as row 2 by the controller filter, which remembers the real row.
  The New Game's first floor is menuTop.cpp's `floorLink` (renamed for that file only); outside a mode it calls the game's own with the same
  numbers. Nothing here acts while no mod adds a vs_mode row.

### Numbers and names inside messages

The game's messages already have slots for numbers and names; a script fills them, and the codes in any `text @name` line show them:

| Luau | Message code | Shows |
|---|---|---|
| `message_number(1, n)` / `message_number(2, n)` | `{2F}` / `{30}` | a number 0 to 999999999 |
| `message_text(1, "Ash")` / `message_text(2, ...)` | `{4D}` / `{57}` | a text of up to 46 characters |
| `message_species(species)` | `{4E}` | a species' name |
| `message_item(1, item)` / `message_item(2, item)` | `{2D}` / `{2E}` | an item's name |
| `message_move(move)` | `{39}` | a move's name |

```
text @streak "{07 00}Your streak: {2F}{00}Best partner: {4E}{02}"
```

Call the `message_...` functions in the story function that runs just before the message. In **your own pages** and in `notice()` the words are filled by `fill("text")`: `{value:streak}`, `{currency:bp}`,
`{currency_name:bp}`, `{number1}`, `{number2}`, `{text1}`, `{text2}` (mod_page text and choices are filled for you). Anything else in braces stays as written.

### Writing the game's tables: for ONE battle, with rules

A table change at run time would change what a save and a replay depend on, so it is allowed only where nothing is kept:

```lua
battle_tables{ moves = { { move = MOVE.TACKLE, power = 90, accuracy = 100, priority = 1, type = TYPE.FIRE } },
               species = { { species = SPECIES.EEVEE, types = { TYPE.NORMAL, TYPE.WATER }, abilities = { ABILITY.X, ABILITY.Y } } } }
```

- **When:** call it *before* the battle (a story function, or in `on_battle_start`, which runs before the battle's teams are built). A battle that already runs refuses it. It is armed for the next battle only.
- **What:** a move's `power`, `accuracy`, `priority`, `type`; a species' `types` and `abilities` (two numbers each). Nothing else: base stats and PP are **refused** with a message (a Pokémon's maximum HP, its stats and its PP
  are written into the save from them; use a data file, see [change-data.md](change-data.md), for those). At most 40 rows.
- **Rollback:** the game's own numbers are put back when the battle ends, when the scripts are reloaded and when another battle starts without an end being reported. A mod that is off never writes anything.
- XD only (the table layout is XD's; `xd_mod_check` lists `battle_tables` as XD only).

`battle_rules{ bag = false, gen4 = true }` is the same idea for the rules: no items for the player in the next battle (the "no battle items" rule), the Gen 4 mechanics on or off (needs the Gen 4 pack). They go
into force when the battle starts and the player's own rules come back when it ends. In the table form `level = 50` is refused (use a rule set with `level_all` for that); the members of `lend_team` and `set_trainer_team` have
their level in their table. The same name takes a **word** too: `battle_rules("name")` starts a rule set from the mod's `battle/*.json` (level cap, all at one level, banned items, inverse types, weather): see [battle-effects.md](battle-effects.md).

### Which function for which job

| Job | What to use |
|---|---|
| Set a foe's team | `set_trainer_team` |
| Lend the player a team | `lend_team` |
| Rules for one battle | `battle_rules`, `battle_tables` (above); a level rule is a rule set of [battle-effects.md](battle-effects.md), started with `battle_rules("name")` |
| Random choices | `random_int` |
| Numbers bigger than a flag | `value_get` / `value_set` / `value_add` |
| A pick screen | `mod_page`, `mod_pick` |
| A few lines in a corner while walking | `mod_hud` (`layout = "bar"` for one slim line) |
| Save from a script | `save_game()` |
| Faster or slower growth, a level cap | `exp_rules{percent = .., level_cap = ..}` |
| Numbers in messages | `message_number` and the codes above, `fill` |
| A shop with a currency | `define_currency`, `mod_shop` |
| Know which replay was kept | `on_replay_kept(function(label, battle, won) ... end)`: called when a battle's replay is kept (an automatic one, F7, or an online one). `label` is the replay file's name, `battle` the encounter number (0 online), `won` 1 or 0 |

## Story flags of your own

A story flag is a switch (or a small number) the game keeps in the save: "this door is open", "the quest has started". The
game's own flags are only numbers. Your mod can make **flags of its own**, with names, that are saved in the normal save.

In your `.xds` file write `flag @name` where a flag number goes (it is a `push.int` of the flag's number), and use the game's
flag commands on it:

```
func memory_line
    reserve 0
    flag @machine_seen              ; the flag's number
    method G.flagTest               ; is it on? (the answer is in reg[0])
    pop 1
    load reg[0]
    push.int 0
    expr eq                         ; 1 = still off: the first visit
    jz seen_before
    ...                             ; first visit: say something
    flag @machine_seen
    method G.flagOn                 ; switch it on: this goes into the save
    pop 1
    jmp done
  seen_before:
    ...                             ; every visit after that
  done:
    cleartop 0
    return
```

(`tools/story/examples/machine_memory.py` makes exactly this on the lab's healing machine: the first talk says one line, every
later talk, also after saving and continuing, another.)

- A flag is one bit by default. For a small number write `flagbits @counter 4` anywhere in the file (1 to 16 bits), then use
  `G.flagSet` and `G.flagGet`.
- `xdscript.py mod` finds every `flag @name` in all your scripts and writes the list for you as `data/story_flags.json`
  (`{"add": {"flags": {"machine_seen": {}, "counter": {"bits": 4}}}}`). You can write that file by hand too.
- **The number is not fixed.** The game gives each flag its number when the mods load, after the game's own flags (and after
  the Gen 4 pack's, when "Gen 4 Pokemon" is on), in the order of the mods and then the order in the file. It puts the numbers into
  your scripts at that moment, so a flag works whichever mods are on with yours. The names belong to your mod: two mods can
  both have a flag `quest`.
- **Saves.** The flags are saved in the normal save; nothing extra is stored. The save remembers which mods gave which numbers
  and **CONTINUE refuses to load it** if the same mods do not give the same numbers (another mod before yours, another order).
  The message names the mod and the flag. Same rule as for added Pokémon, moves and items
  ([add-pokemon-moves-items.md](add-pokemon-moves-items.md)).
- **The map name to number** is written to `added_ids.json` in the settings folder (and `xd_data_mods <disc> --ids` prints
  it): rows with the table `flag_data`.
- Room for 256 flags per mod set, 1 to 16 bits each. The game has about 9000 free bits for them.
- `xdscript.py check` tells you when a script uses a flag your mod does not declare.

## New rooms
A story mod can add a **new room**. It is a copy of a room the game already has: same walls, floor, camera, entrances and
people, but with its own floor number and **its own script**. You link to it from a room that already exists (a warp in
that room's script) and the new room's script decides what happens inside. Nothing is added to the game's files: the game
makes the new room's archive in memory when it starts, from your disc.

**1. Declare the room.** In the `.xds` of the room's script, next to the `script` line, write `newroom <name>`:

```
script D1_garage_B1            ; the room it copies (a plain room: the garage's basement)
newroom side_room              ; this script is for a NEW room of the mod, called side_room
```

`xdscript.py mod` then writes the script into `rooms/side_room/` (not into `fsys/`) and a data file
`data/story_rooms.json` that adds the room:

```json
{ "add": { "floors": { "side_room": { "copy": "D1_garage_B1" } } } }
```

`"copy"` is the name of a room on your disc (see them with `xd_data_mods <disc> --names floor`). You can write the file by
hand too. The new room's script is yours to change like any other (new text, flags, Lua calls).

**2. Link to it** from a script of an existing room (or from another new room) with the game's own warp command and the
room's name, written `floor @name`:

```
    push.int 1                  ; the entrance of the new room to arrive at (see below)
    floor @side_room            ; the new room's floor number; the game fills it in when mods load
    loadref preset[38]
    method Floor.link_16        ; the warp
    pop 3
```

The floor number is not fixed: the game gives each new room the next free number when the mods load (the first one gets a
number above all the game's own), and puts it into your scripts. Names belong to your mod.

**3. What the new room has, and has not.**

- It has the map, the collision, the camera, the entrances (numbered like the copied room's), the doors of the model (the
  game's door rows are copied for the new number) and the characters the copied room has.
- It has **no treasure chests** (the copied room's chests would hand out their items a second time) and no background-music row
  of its own unless the mod adds them in `objects/<room>.json` ([story-objects.md](story-objects.md)), and no places in the game's menus (about 36 places in the game compare against particular room numbers; a new number matches
  none of them, which is harmless).
- Leaving the room: the exits of the copied room work as they did, so they take the player to the neighbours of the copied room.
  To bring the player back where they came from, use a warp (`Floor.link_16`) with the real room's number as the example does.
- **Saving:** the game saves the room number in the normal save. Like added Pokémon and flags, a save from a playthrough with
  new rooms is only loaded with the same mods in the same order. The new-playthrough rule applies (the mod is chosen at New Game).
- Off on XG (new rows are not available there), like the other added rows.

`xdscript.py check` tells you when a `floor @name` has no room declared, and `rooms/<name>` that no data file adds.
`xd_data_mods <disc> --ids` prints the room's floor number; the game's log has a line `New room "side_room" (mod ...): floor N, archive ...`.

## Lua from scripts
A story script can ask a Lua function of the same mod a question and use the answer. That lets you write the logic in Luau
(count the party's types, compare numbers) and keep the script for what the game shows.

**In the script**, one line:

```
    lua "quest_check" 0           ; call the Lua function quest_check(0); the answer is in reg[0]
    load reg[0]
    push.int 0
    expr gt
    jz none_found
```

`lua "name" a b c` gives the function up to three whole numbers (the rest are 0). The tool turns that line into the game's
global command 0x100 (`G.luaCall`), which always takes the name and three numbers.

**In `scripts/*.luau`** (the mod needs `"scripts": true` in mod.json; `xdscript.py mod --lua <folder>` does it):

```lua
story_function("quest_check", function(wanted)
  local n = 0
  for _, p in ipairs(party()) do
    if p.types[1] == wanted or p.types[2] == wanted then n = n + 1 end
  end
  set_flag("quest_result", n)
  return n            -- a whole number (or true / false / nothing = 0) is the script's answer
end)
```

A story function can **read**: `flag(number)` (a game flag's value), `flag("name")` (one of the mod's flags, or a game flag
by its name: `flag("STORY_PROGRESS")` or `flag(FLAG.STORY_PROGRESS)`), `party()` (and `pc_pokemon(box, place)` for one place of the PC; see "The PC box screen as a chooser") (a list
of `{slot, species, level, hp, max_hp, types = {a, b}, item, moves = {...}, nature, ability, friendship, ivs = {6}, evs = {6}, shadow, egg}`:
`ability` is 0 or 1, which of the species' two; `shadow` and `egg` are 1 or 0. These are the fields of a `lend_team` member, so a script can
lend a copy of the player's own Pokémon at another level and never touch the real one), `position()` (`{floor, x, y, z}`; x, y, z are 0 for now) and `room("name")` (the
floor number of a room of the mod). It can **change** only the mod's own flags: `set_flag("name", value)`. It cannot change the
game's flags, give items, start battles or move anyone: the story script does that. Scripts can also write `TYPE.GRASS`, `SPECIES.EEVEE`, `MOVE.TACKLE` and so on ([lua-names.md](lua-names.md)). The rules of the Lua sandbox are the same as
for battle scripts (see [battle-scripts.md](battle-scripts.md)): no files, no clock, no random numbers, an instruction limit
for each call. An error in a story function switches that mod's scripts off with a message and the script gets 0.
Two mods may use the same function name: write `lua "other-mod:name"` to pick one (the mod's id before the colon).
`xdscript.py check` warns when a script calls a Lua function that no `scripts/*.luau` of the mod registers.

**The example** `tools/story/examples/side_quest.py` (with `side_quest/side_quest.lua`) does all of this: the healing machine in the lab
sends you through a warp into a new room (a copy of the garage basement), the new room's script asks Lua how many Normal-type
Pokémon you have, shows one line or another, and sends you back. Lua writes the result into two flags of the mod; the machine
remembers it after saving and CONTINUE.

## How a story mod is packaged

A story mod is a normal mod:

```
story-healing-machine/
  mod.json                          "applies": "new_playthrough"
  fsys/D1_labo_1F.fsys/#N.bin       the compiled script (N is the script's entry number)
  fsys/D1_labo_1F.fsys/#M.bin       the room's text bank, when the mod has new texts
  rooms/<name>/#N.bin               the script (and #M.bin the text bank) of a NEW room of the mod
  data/story_flags.json, data/story_rooms.json   the mod's flags and new rooms
  scripts/*.luau                     the mod's Lua functions (mod.json "scripts": true)
  texts/<room>.json                 the mod's own text for a room that has no text bank
  data/battles.json (any name)      new battles, trainers and their Pokémon ("add" blocks)
```

It replaces the room script's entry inside the room's archive (the loader's "layer 1"). A script of another length
works: the game reads the sizes from the script's own header. The log says `bigger than the original`: that is
information, nothing is wrong.

**This kind of mod contains compiled game scripts and edited game text banks.** They are derived from the disc.
Sharing them needs care: see [sharing.md](sharing.md).

## Limits

- Every room can get new `text @name` lines. A room with a bank of its own gets them in a changed copy of that bank (game data: do not
  share it, see [sharing.md](sharing.md)); a room without one gets `texts/<room>.json` (only your words).
- The **common script** is one script for the whole game: a mod that changes it changes it for every room, and only one mod can (the lower one in the list wins). A change to a function that rooms of other mods call can break them; change as little as you can.
- A new room is a copy of an existing room: you cannot give it a new map yet (people, chests, zones, music and doors: [story-objects.md](story-objects.md)). No more than 32 new rooms in all. Lua called from scripts needs the port's build with the script hook (every release of this
  version); an older game skips the call and the script gets 0.
- Two story mods that change the same room replace the same files: the lower one in the list wins.
- A script's own **global variables** (`gvar 3`) have guessed names only (`--gvar-names`, each with a "check" meaning); the game's flags have names (about 1000 sure, about 610 auto-made guesses: [lua-names.md](lua-names.md)).
- Method names are hints from the decompilation, not official.
- A command the game does not know is skipped silently. Run `check`.
- Pages (`mod_page`, `mod_pick`, `mod_shop`) and `save_game` work from a story function only. A mod's menu entry is not part of a recording (like SETTINGS), so anything that must replay starts from a room script.
- Saved numbers are written with the game's own save; a number changed after the last save is gone at the next reset.

## Common mistakes

- Leaving extracted scripts inside the repository. They are game data.
- Changing the `ftbl_id` line.
- Two `.xds` files for the same room in one mod. One mod changes a room once.
- A message number that does not exist in that room's text bank. Use new `text @name` lines or existing numbers.
- Trusting a made-up name. Flag and variable names the tool makes are guesses: read the "check" meaning.
- If it fails, the game's own debug switch `XD_TIGA_TRACE=1` prints every script function and method call.

For what is coming (a higher-level language, new maps, new songs), see [roadmap.md](roadmap.md).

## See also

- [story-objects.md](story-objects.md): people, zones, chests, music and doors
- [lua-names.md](lua-names.md): names for flags and numbers
- [battle-scripts.md](battle-scripts.md): Luau hooks for battles
- [roadmap.md](roadmap.md): what is planned
