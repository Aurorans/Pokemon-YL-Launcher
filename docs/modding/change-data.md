# Change the game's data

**What this page covers:** changing the numbers in the game's tables (stats, moves, trainers, Shadow Pokémon, shops, TM moves, item prices)
and the game's message text, and adding new trainers and battles.

A **table** is a list of rows (the game calls them entries). Each entry has **fields**, the numbers that describe it.
A data mod is a `.json` file that says "in this table, in this entry, set this field to this value".

## The shape of a data file

Put one or more `.json` files in your mod's `data` folder. Every file in `data` is read, in name order.

```json
{
  "_note": "Keys that start with an underscore are comments.",
  "moves": {
    "Tackle": { "iryoku": 90, "pp": 25 }
  },
  "pokemon": {
    "Eevee": { "basisStatus[0].maxHp": 80, "basisStatus[0].phyAtk": 70 }
  },
  "shadow_pokemon": {
    "#3": { "snatchRatio": 90 }
  }
}
```

- **Table** (`moves`, `pokemon`, ...): the first level.
- **Entry** (`Tackle`, `Eevee`, `#3`): the second level. Use a name where the table has names, or a number written as
  `"#12"`.
- **Field** (`iryoku`, `pp`, ...): the third level. The field names are the ones the decompilation of the game uses, so
  they mean exactly what the game reads.

Names ignore capital letters, spaces and signs: `"Mr. Mime"` and `"MR MIME"` are the same. If a name is shared by
several entries, the game tells you their numbers and you must use a number instead.

### Values

- A number: `"level": 30`.
- `true` or `false`.
- A hex number or an entry number as text: `"0x1F"`, `"#12"`.
- A **name**, where the field is a list of names (types, species, moves, items, natures): `"kowaza[0]": "Tackle"`.
- A field with several values is a list. Use `null` for the places you do not want to change:
  `"wazaID": [33, null, null, null]`. Or set one place: `"wazaID[2]": 33`.
- Some fields share one byte with others (a trainer's Pokémon: `seikakuID`, `sex`, `tokuseiFlag`). You can set them
  alone; the bits beside them are kept.
- Addresses and values the game program fills in by itself cannot be changed. The game says so.

If you set a field to the number the disc already has, nothing changes. Numbers that cannot exist (a species number
past the end of the table, a value too big for its field) are refused with a message. The rest of your mod still works.

## Finding table, entry and field names

Do not guess and do not trust a copy of a list on a web page. Ask the game's own tables, from your own disc. See
[Tools you can run](#tools-you-can-run) below. The most useful commands:

```
xd_data_mods <disc> --tables                  every table, its entry count and short name
xd_data_mods <disc> --fields <table>          the fields of one table
xd_data_mods <disc> --show <table> <entry>    what one entry holds now
xd_data_mods <disc> --names <list>            names: species, move, item, type, nature, story_trainer, ...
```

Common short table names: `pokemon`, `moves`, `items`, `types`, `natures`, `trainers`, `trainer_pokemon`,
`shadow_pokemon`. The long names (`pokemon_data`, `waza_data`, `story_pokemon`, ...) work too.

Some useful fields: for `pokemon`, the base stats are `basisStatus[0].maxHp`, `.phyAtk`, `.phyDef`, `.speAtk`,
`.speDef`, `.nimbleness` (speed). For `moves`: `iryoku` (power), `pp`. Run `--fields` for the rest.

## Trainers and Shadow Pokémon

The trainer data is kept in "deck" files. Their names start with `story_` (the story), `colosseum_`, `hundred_` (Mt.
Battle), `virtual_` (Battle CDs), `imasugu_`, `bingo_` and `sample_`. Each has `_trainers`, `_pokemon` (the
trainers' Pokémon) and `_ai`.

- A trainer's team is `pokemonDataID`: six entry numbers in the same deck's `_pokemon` table.
- Bit *i* of the trainer's `darkPokemonFlags` (values 1, 2, 4, 8, 16, 32 for slots 0 to 5) makes that slot a Shadow
  Pokémon. The number in that slot is then an entry of `shadow_pokemon`.
- A `shadow_pokemon` entry has `deckPokemonID` (which `_pokemon` entry gives species, level and moves), `snatchRatio`
  (the catch rate), `darkWaza` (Shadow moves), `initDarkPoint` (the heart gauge), and more.

**Changing which species a Shadow Pokémon is.** The game keeps a second list of that, in its program file:
`darkPokemonList` (short name `shadow_species`; the entry is the `shadow_pokemon` number, the field is `pokemonID`).
If you give a Shadow's `_pokemon` entry another species, set the same species in `shadow_species`. If you do not, the
P★DA still shows the disc's species. It only counts for a New Game.

**Shadow rows of your own** (EXPERIMENTAL, branch climb). The disc's Shadow rows 84-127 are empty and no story Shadow uses them. A data file can fill one: `"shadow_pokemon": {"#84": {"snatchRatio": 120, "playerLevel": 10, "deckPokemonID": "my_zigzagoon", "initDarkPoint": 2500, "darkWaza": ["Shadow Rush", 0, 0, 0]}}` and `"shadow_species": {"#84": {"pokemonID": "Zigzagoon"}}`. `deckPokemonID` (the row's Pokémon, a row of the story deck) may name a `trainer_pokemon` row the mod adds in its "add" block, as a trainer's `pokemonDataID` can; a number works as before. `give_shadow_pokemon(84)` then gives that Pokémon with its Shadow record, and `set_trainer_team`'s `shadow = 84` fights with it ([story-scripts.md](story-scripts.md) "Teams for one battle"). Example: `tools/story/examples/battle_run/data/battle_run.json`.

### New trainers and battles
A mod can **add** a trainer, the Pokémon it brings and a battle that uses them. Three "add" blocks in one data file (the same `add` form as
new Pokémon, moves and items: [add-pokemon-moves-items.md](add-pokemon-moves-items.md)). A story script then starts the battle with
`trainer_battle @name` (see [story-scripts.md](story-scripts.md)).

```json
{
  "add": {
    "trainer_pokemon": {
      "rival_eevee": { "copy": 25, "pokemonID": "Eevee", "level": 8, "wazaID": ["Tackle", "Tail Whip", 0, 0] }
    },
    "trainers": {
      "rival": { "copy": 15, "pokemonDataID": ["rival_eevee"] }
    },
    "battles": {
      "rival": { "copy": 222, "zenmetuFlag": 0, "trainerId": [null, "rival"] }
    }
  }
}
```

- `trainer_pokemon` (= `story_pokemon`): a new team member, a copy of a row of the story deck. A new row has a number after the deck's last
  one, so it can be named in the team of a new trainer: `"pokemonDataID": ["rival_eevee"]`. The decks of Colosseum, Mt. Battle and so on have
  their own tables (`colosseum_pokemon`...). At most 256 new Pokémon rows and 256 new trainers per deck (all mods together).
- `trainers` (= `story_trainers`): copy a story trainer to keep its look, kind, AI and name. **Pick a copy with `darkPokemonFlags` 0**
  (a trainer whose slot is a Shadow Pokémon would make your new Pokémon a Shadow). The trainer's name shown in the fight is the copy's (the
  name is a message number of 16 bits: a new text would not fit).
  A copy may name another trainer's name instead: set `"trainerName"` to the message number of an existing trainer's name (`xd_data_mods <disc> --show trainers <n>`
  shows it as `trainerName`). The class in front of the name ("FUN OLD MAN", "CIPHER PEON"...) comes from `trainerKind` and the model from `trainerPKX`, so
  copies of one trainer with the names of the same class's other trainers give "FUN OLD MAN <name>" with the name you chose (the Battle Tower mod does this).
- `battles` (= `fight_encount_data`, the table a story script's battle number is a row of): copy a story battle that looks like what you want
  (a single trainer against you: `#222`; `xd_data_mods <disc> --show battles <n>` shows a row). `trainerId[1]` is the trainer on the other
  side, `deckGroup[1]` which deck it is in (1 = the story deck: leave it when you copy a story battle). `zenmetuFlag` 1 = "lose and the game
  sends you back to the last Pokémon Center"; 0 = losing is allowed. The battle floor (`fightFloorDataId`), the music (`bgmSndId`) and
  the screen wipe (`wipeId`) stay the copy's. At most 256 new battles.
- All three go into the game's data files for you; the mod holds only these few lines. The game's own rows are unchanged.

### Make a single battle a double battle

A battle row of the battle table (`battles`, see above) says how many Pokémon each side sends out at once. That is one field:

- `pokemon`: **1** = a single battle, **2** = a double battle.

That is all the row needs. The game looks up the kind of fight from three fields of the row (`trainer`, `pokemon`, `entry`), and the
list of kinds has every combination, so `"pokemon": 2` is always a real double battle. Leave `trainer` (1 = a trainer
fights you) and `entry` (6 = up to six Pokémon on a side) as the copied battle has them.

But a double battle also needs **two Pokémon on each side**. The row only says "up to two out". If a side has only one Pokémon that
can fight, that side sends out one and the battle looks like a single battle:

- **The foe** needs two Pokémon in its team. A trainer's team is `pokemonDataID` (see "Trainers and their Pokémon" above).
  If your battle uses a trainer who has one Pokémon, give your battle a **new** trainer with two (the "add" blocks below).
  Do not change the game's own trainer: every other battle of that trainer changes too.
- **You** need two Pokémon that can fight. In the story the party is yours, so this is true after the first Pokémon you get. The
  battle simulation at the start of New Game is different: it has its own team for you. See "Your team in the New Game Battle Sim"
  below. A battle your own story script starts after `set_trainer_team` ([story-scripts.md](story-scripts.md) "Teams for one battle")
  has the team you set.
- Do not use a copy of a battle that has `entry` of 2 or 4 (the Colosseum-style battles with a fixed small team); those say how many
  Pokémon may be used, so keep `entry` 6.

The game's own double battles are the ones with `pokemon` 2 (most story battles are, 220 of the 442 rows). Single battles
are a few rows, for example `#222` (a trainer against you, Eevee against one Sunkern in the example's copy).
`xd_data_mods <disc> --show battles <n>` shows a row.

Example: a copy of battle `#222` that is a double battle against two Pokémon:

```json
{
  "add": {
    "trainer_pokemon": {
      "dbl_sunkern": { "copy": 25 },
      "dbl_hoppip":  { "copy": 25, "pokemonID": "Hoppip", "wazaID": ["Tackle", "Splash", 0, 0] }
    },
    "trainers": {
      "dbl_trainer": { "copy": 15, "pokemonDataID": ["dbl_sunkern", "dbl_hoppip"] }
    },
    "battles": {
      "dbl_battle": { "copy": 222, "pokemon": 2, "trainerId": [null, "dbl_trainer"] }
    }
  }
}
```

A story script starts it with `trainer_battle @dbl_battle`. A mod that changes one of the **game's** battles instead can set the
row directly: `"battles": { "#222": { "pokemon": 2 } }` (and the foe trainer's `pokemonDataID` in `trainers`), the same way every other
table is changed above. That changes the battle for everyone who plays with the mod.

The example mod is `tools/examples/data_mods/test-double-battle`.

### Your team in the New Game Battle Sim
*(Needs game version 0.9.12.)* The opening battle of New Game (the Battle Sim in Krane's lab, Salamence against Metagross) does not use
your party. It is **Battle CD 0**, one row of the table `deckdata_virtual`, and its two teams are two trainers of the table `virtual_trainers`:

- `virtual_trainers` `#1` ("Opening01_p") is **your** team. `#2` ("Opening01_e") is the foe's team.
- A trainer's team is `pokemonDataID`: up to six entries of `virtual_pokemon` (species, level, moves, held item, ability...). The game's own
  team is entry 1 (Salamence, level 50) for you and entry 2 (Metagross) for the foe.
- `deckdata_virtual` `#0` has `"unk0..unk3": [0, 0, N, 0]`. The third number **N** is how many Pokémon each side sends out: 1 = single battle,
  2 = double battle. (The battle row's own `pokemon` is not used for this battle: this number is.)

Add the Pokémon you want as new `virtual_pokemon` rows (copies of entry 1 or 2) and put them in the teams. With **two** Pokémon on each
side and N = 2 the Sim is a real double battle. Give both sides two: a side with one Pokémon sends out one.

```json
{
  "deckdata_virtual": { "#0": { "unk0..unk3": [0, 0, 2, 0] } },
  "add": {
    "virtual_pokemon": {
      "sim_swampert": { "copy": 1, "pokemonID": "Swampert", "level": 50, "wazaID": ["Surf", "Ice Beam", "Earthquake", "Protect"] },
      "sim_aggron":   { "copy": 2, "pokemonID": "Aggron", "level": 50, "wazaID": ["Iron Tail", "Earthquake", "Rock Slide", "Protect"] }
    }
  },
  "virtual_trainers": {
    "#1": { "pokemonDataID": [1, "sim_swampert", 0, 0, 0, 0] },
    "#2": { "pokemonDataID": [2, "sim_aggron", 0, 0, 0, 0] }
  }
}
```

- To change the first Pokémon itself, change entry 1 (yours) or 2 (the foe's) in `virtual_pokemon` instead of adding a copy.
- With no mod that touches these rows the Sim is unchanged (Salamence against Metagross, single).
- The Battle CDs' own Sim Battles use the same kind of rows (`deckdata_virtual` `#1` and up, each with its own `allyDeck` and
  `enemyDeck` trainers of `virtual_trainers`), so the same change works there; the training programs' tutorials (`#56` and up) have
  their own message texts that talk about the Pokémon, so change those with care.

Example mod: `tools/examples/data_mods/test-sim-team`.

### Battle floors: a battle on a stage of your own
What a battle shows behind the Pokémon is a **room** too: the battle row's `fightFloorDataId` names a row of the battle floor table
(`fight_floor_data`), and that row's `floorDataId` names the room (the game's own stages are rooms like `D4_tower_1F_1_bf`). A mod can
add a battle floor and point its new battles at it, so they are fought on a room the mod adds ([rooms.md](rooms.md)) without touching
any of the game's battles:

```json
{
  "add": {
    "fight_floor_data": { "my_stage_floor": { "copy": 25, "floorDataId": "my_stage" } },
    "battles": { "my_battle": { "copy": 222, "zenmetuFlag": 0, "trainerId": [null, "rival"], "fightFloorDataId": "my_stage_floor" } }
  }
}
```

- `fight_floor_data`: copy a row of a stage that looks like yours (`#25` is Realgam Tower's lobby stage; `xd_data_mods <disc> --show
  fight_floor_data <n>` shows a row). `floorDataId` takes a room's **name**: a room of the disc (`"D4_tower_1F_1_bf"`) or one your mod adds
  (`"my_stage"`, a room of your `data` folder's `add` block or a room recipe); the game puts in its floor number. At most 32 new battle floors.
- `fightFloorDataId` of a battle takes the name of a battle floor your mod adds (or the number of one of the game's).
- A room shown behind a battle only needs a map (the battle has no walking): copy one of the game's stages (`*_bf` rooms) and give it the
  look you want. The battle's cameras look up: give its walls some height.
- The tools: `tools/story/examples/battle_tower.py` (its `battle_tower/data/tower_battles.json`) puts eight battles on the tower's own stage.
- The new rows are part of the playthrough's number record like new Pokémon: CONTINUE with other mods is refused.
- On Pokémon XG, **new battles, story flags and rooms are not available** (see [two-games.md](two-games.md)); new Pokémon, moves and items are. The battles, trainers and Shadow slots of the game are changed with the ordinary data files as before.

## Adding a person row (a person with a look of their own)

A person in a room uses a row of the `peopleInfoData` table (their model, how far they walk and talk, their mouth and eyes). Changing that row dresses **everyone** who
uses it, so a mod that wants **one** person to look different adds a **new row** instead, like new Pokémon, moves and items are added ([add-pokemon-moves-items.md](add-pokemon-moves-items.md)):

```json
{
  "add": {
    "peopleInfoData": {
      "host": { "copy": 205, "model": "models/host.pkx" }
    }
  }
}
```

- `copy`: the row it starts from (a number, `#205`), as for any added row. Every other field of the row can be written too, like an edit (`"talkDistance"`...).
- `model`: a model file **of your mod** (the path starts inside the mod, uses `/`, up to 614,400 bytes). It is made with
  [characters-and-models.md](characters-and-models.md) from the model of the person you copied. The port adds the file to the game's shared people archive when the game
  starts, under a number nothing uses, and points the new row at it. No row and no file of the game is changed, so everyone else looks as before; with
  the mod off the row and the model simply are not there. Without `model` the new row keeps the model of the row it copies.
- In `objects/<room>.json` a person says `"model": "host"` (the row's name). A number still means a row of the game.
- A mod can add up to 32 person rows. They count as adding, so a mod with them can still be a `place` mod ([rooms.md](rooms.md)).
- **Saves and labels:** a save never holds a person row's number (people are part of the room, not of the save), so there is nothing to remap and **CONTINUE never
  asks about them**; the setup file lists the row by mod and name like every added row. Row numbers are handed out after the game's own in the order the
  mods load; use the **name**, never the number. A stable label (`person:<namespace>/<name>`, [labels.md](labels.md)) names it the same way as for species, moves and items;
  the namespace is the mod's `label_namespace`.
- Switching the mod off in a game that is going leaves nothing behind: the saved game has no person rows in it.

## Adding a person row (a person with a look of their own)

A person in a room uses a row of the `peopleInfoData` table (their model, how far they walk and talk, their mouth and eyes). Changing that row dresses **everyone** who
uses it, so a mod that wants **one** person to look different adds a **new row** instead, like new Pokémon, moves and items are added ([add-pokemon-moves-items.md](add-pokemon-moves-items.md)):

```json
{
  "add": {
    "peopleInfoData": {
      "host": { "copy": 205, "model": "models/host.pkx" }
    }
  }
}
```

- `copy`: the row it starts from (a number, `#205`), as for any added row. Every other field of the row can be written too, like an edit (`"talkDistance"`...).
- `model`: a model file **of your mod** (the path starts inside the mod, uses `/`, 64 bytes to 614,400 bytes). It is made with
  [characters-and-models.md](characters-and-models.md) from the model of the person you copied. The port adds the file to the game's shared people archive when the game
  starts, under a number nothing uses, and points the new row at it. No row and no file of the game is changed, so everyone else looks as before; with
  the mod off the row and the model simply are not there. Without `model` the new row keeps the model of the row it copies.
- In `objects/<room>.json` a person says `"model": "host"` (the row's name). A number still means a row of the game.
- A mod can add up to 32 person rows. They count as adding, so a mod with them can still be a `place` mod ([rooms.md](rooms.md)).
- **Saves and CONTINUE:** a save never holds a person row's number (people belong to the room, not to the save), so there is nothing to remap and **CONTINUE never
  asks about person rows**. The setup file lists the row by mod and name like every other added row (no stable label is needed: [labels.md](labels.md) is for the numbers a
  save stores: Pokémon, moves, items). Row numbers are handed out after the game's own in the order the mods load, so always write the **name**, never the number.
- Switching the mod off in a game that is going leaves nothing behind: the saved game has no person rows in it.

## Tables in the game's program file

Two tables live in the game program instead of a disc archive. You change them in the same way:

| Table (short name) | Entry | Field |
|---|---|---|
| `darkPokemonList` (`shadow_species`) | Shadow Pokémon number | `pokemonID` |
| `item_waza_machine_no` (`tm_moves`) | TM number minus 1 (`#0` is TM01) | `wazaID` |

The shop tables (`shopData`, `shopGoods`, `shopSalesman`, `shopExchanger`) are available too. Other menu tables, map
files and other tables of the game program are not offered yet.

## Message text

A data file may have a `text` block that rewrites messages by number:

```json
{ "text": { "#10200": "Sharply raises{00}the ATTACK stat." } }
```

(The number is only an example. Find the real one with `xd_data_mods <disc> --text <from> [to]`, which lists messages
by number, written the way a `text` block writes them. It looks in the game's common tables, the menus' own tables and every
room's own table; a message that lives in a room is followed by `// room <name>`, for example
`"#57002": "..."    // room M5_labo_2F (#3)`. A number that several rooms use is listed once for each room.)

- `{00}` is a line break. Other control codes are `{XX}` or `{XX aa bb}` (hex bytes, as `--text` shows them). `{{` is a
  plain `{`.
- You can change the texts in the game's common message tables, in the menus' own tables (item descriptions, menu
  words) and in the rooms' own message tables, for example the Battle Sim's training programs (the list "Take which training
  program?", each program's name and its description). Find the number with `--text` as above. A number that two rooms both use
  changes in both. Map and story dialogue that a script builds on its own is changed with
  [story-scripts.md](story-scripts.md).
- **A text may be as long as you like.** A text that fits where the old one was is stored there, exactly as before. A text
  that is longer is kept by the game itself and shown wherever the game asks for that number. The only limit is the screen:
  the game does not shrink or wrap text, so a line that is too wide runs out of its box. Break long texts with `{00}` and
  check them in the game (the Battle Sim description box shows three lines of about 40 letters).
- A mod with a `text` block should say `"applies": "restart"` or `"new_playthrough"`. The port decides if your
  `any_time` claim is wrong and treats the mod as `new_playthrough`.

## When two mods change the same thing

The mod lower in the list wins, and the player gets a message: "Conflict: the mods A and B both change X of Y." This is
normal, not an error. Order the list to choose.

The port's own options (the Gen 4 and Gen 5-7 packs, the rule set's numbers, Modern types, the level-up moves, the randomizer) are
built to stack and never report conflicts with each other. Their order is fixed, and **your mod comes after all of them, the randomizer too**:
base disc, then the packs and options (Gen 4 pack, Poké Spot sets, Gen 5-7 pack, Modern types, the rule set's numbers, the randomizer),
and last your data mods. Later wins. The reason: your mod is a deliberate change by you, and no option the player turned on may quietly undo it.

So when a player plays with Gen 4 to 7 rules and the "numbers" of that rule set, a number your mod sets (a species' abilities,
stats or types, a move's power ...) is the number the game uses. The rule set never changes it back. The log (F10 report, `[mods]`
lines) says it once per mod, for example:
`The mod "dracoceros" changes 4 number(s) that the built-in layer "Generation numbers" also sets (for example tokuseiDataId of Milotic): the mod's values are used.`
Numbers your mod does not set stay as the rule set made them. In a randomized playthrough your mod wins over the randomizer too, on the
numbers it sets. The game then notes it in the log and the spoiler log ("Mods change N thing(s) the randomizer set"), and players should share your
mod together with the randomizer code: the same code with the same mods is the same game.

Two things to know:

- A mod's **ability slots** of a species (`"tokuseiDataId": [240, 63]`, the two normal abilities) are the way to give a Pokémon an ability. The
  `"hidden_abilities"` part of a battle file is something else: the species' *third* ability, which only a few Pokémon have (a wild Poké Spot
  Pokémon 1 time in 20, the Ability Patch, or a trainer's Pokémon marked `hiddenAbility`) and only in the Gen 5 to 7 rule sets. It never
  replaces the normal slots.
- Items, Pokémon and moves your mod **adds** keep their numbers; they are counted in the order the files are read, as before.

## Saves and mods

A save belongs to the mods it was made with. Changed numbers in existing rows do not break a save. They only change
how the game plays. New rows (new Pokémon, moves, items) are tied to the save. See
[add-pokemon-moves-items.md](add-pokemon-moves-items.md#saves-and-added-rows).

## Tools you can run

These are small command-line programs built together with the game (in the build's `bin` folder). The download for
players contains the game and the launcher only. You do not need these tools to make a mod, but they find names and
check your work without starting the game.

| Program | What it does |
|---|---|
| `xd_data_mods <disc> --tables` | List the tables |
| `xd_data_mods <disc> --fields <table>` | List a table's fields |
| `xd_data_mods <disc> --show <table> <entry>` | Show one entry |
| `xd_data_mods <disc> --names <list>` | List names (species, move, item, type, nature, story_trainer, ...) |
| `xd_data_mods <disc> --text <from> [to]` | List messages by number |
| `xd_data_mods <disc> --mods [mods folder] [mods.ini]` | Load the mods that are on and print every number they change, and every problem |
| `xd_data_mods <disc> --ids [mods folder] [mods.ini]` | Print the numbers given to rows your mods added (JSON) |
| `xd_data_mods <disc> --check-saves <save.gci>...` | Check whether the game, as the disc has it, accepts a save (no mods) |
| `xd_mods_check <disc> [mods folder] [mods.ini]` | Load mods exactly as the game does, then read every replaced file back and compare. Prints `ok` or `FAIL` for each check. Exit code 0 means all passed. |
| `xd_audio_tool list, info, decode, preview, encode ...` | Your own songs and cries in the game's sound format, and the game's own back to WAV for listening: [music-and-sound.md](music-and-sound.md) |

`<disc>` is the path to your disc image. Without folder arguments the tools use the player's mods folder and
`mods.ini`. They only read. They never change a list or a save.

## Test it

1. `xd_data_mods <disc> --mods` and read the output: every problem is listed, then "Data mods: N number(s) set in M
   table(s)".
2. Start a New Game with the mod on. At start-up the game shows a message window if anything was wrong.
3. Look at the thing you changed in game: the move list, the stats screen, the shop.

## Common mistakes

- Using a name from a different game or from memory. Ask `--names`.
- Making a text longer than the one it replaces. Shorten it.
- Changing a trainer's Pokémon in the wrong deck. Each deck has its own `_pokemon` table.
- Changing a Shadow Pokémon's species but not `shadow_species`.
- Forgetting commas, or leaving one after the last item.
- Expecting a change in an old save. Use a New Game.

## Mods on XG

If the disc you play is Pokémon XG (the fan game made from XD), a mod only loads when its `mod.json` `"game"` list names `"xg"`
(for example `["xd", "xg"]`); a mod made only for XD is shown as *Made for XD, not XG* and is not used. Put XG's own files in `games/xg/`
(see [two-games.md](two-games.md)). For a mod that names XG, the game reads its tables
from your disc. What works: texture packs, data mods that **change** rows (stats, moves, trainers, shops, text),
Luau battle scripts, story-script mods that only use the game's own flags (not yet tested on XG), the Battle Revolution models and the
randomizer, and **new Pokémon, moves and items** (the `add` block: see [two-games.md](two-games.md)). What is **off** on XG: adding
story flags, rooms, battles and trainer decks, a new Pokémon's own model, cry and face, the Gen 4 rules, the Fairy type (the Gen 4 Pokémon have XG's own Fairy type), and language packs.
The Gen 4 Pokémon themselves can be switched on for XG on the New Game screen. A data mod that tries to add those still loads on XG; those added rows are skipped and the log says so.
XD's numbers may not mean the same thing on XG, so test a mod on the disc it is for.

## See also

- [add-pokemon-moves-items.md](add-pokemon-moves-items.md): add rows instead of changing them
- [translations.md](translations.md): message text and languages
- [troubleshooting.md](troubleshooting.md): what the start-up messages mean
