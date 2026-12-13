# Mods on XG

What a mod can do on Pokémon XG, the romhack of XD that the same program plays. Back to the [front page](README.md).

## Mods on XG
XG is its own mod target (0.7.0 DRAFT): `"game"` must name `"xg"` for a mod to load there; a mod naming only `"xd"` (or a bare ID, or a flat layout) is refused on XG
with "Made for XD, not XG" (never loaded silently). Folders: `games/xg/` on XG; `["xd","xg"]` without `games/xg/` reads `games/xd/` on XG too (the author says it is safe);
both folders: each edition reads its own. Tags everywhere mods are listed: `XD`, `XG`, `XD + XG`. Checker: notes `xd-only`, `xg-folder`, warning `xg-xd-data` (names xg, data is XD's).
The same program plays Pokemon XG (a romhack of XD, same game id). `xd_xg.h` decides what is on. ON in XG: texture packs, data
mods that CHANGE existing rows, Luau battle scripts, story scripts using existing flags (untested on XG), Battle Revolution models, randomizer.
The Gen 4 POKEMON (not the Gen 4 rules) also work on XG since 0.6.1: the pack is translated by name to XG's moves and abilities (docs/GEN4.md 0c).
Mods can add rows on XG too (0.7.0, DRAFT, tried on the real XG disc: add, save, CONTINUE, a battle with the new species and move, refused without the mod):
`add` blocks for `pokemon`, `moves` and `items`, and since 0.9.3 for every other table too: story flags (`flags`), mails, rooms, battle floors,
battles, trainers (xd_xg.h `DataAddRows`; tried with the Battle Tower and the Safari Zone on the XG disc). XG's room, door, flag, battle floor,
world map and people tables are the plain disc's row for row (XG appends people rows 279-353); XG's trainers have XG's AI rows and names.
OFF in XG: the species asset keys `cry`, `dex` and a move's `animation` (a species' `model`, `face` and `icon` work on XG),
the Gen 4 rules, Fairy / modern types, language packs. A data mod with those keys still loads; they are dropped and the log line is
`[mods] data mods: in this edition a new row's own cry and Pokedex marks ... are left out`. Never assume XD's species/move/item numbers are XG's: copy and
name rows by NAME. XG uses all 128 Shadow rows (the plain disc's empty 84-127 are XG's own Shadows): never write Shadow rows by number on XG.
A make step with `needs_plain_game_disc` reads the plain XD disc on XG too (launcher: remembered plain disc; game: plain_game_disc.txt / XD_PLAIN_DISC).
The port's own mods on XG: docs/modding/two-games.md "The port's own mods on XG".
