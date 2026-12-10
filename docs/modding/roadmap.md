# What is planned

> Plans can change.

**What this page covers:** what modders cannot do yet and what may come. There are no dates. For what already works, see [status.md](status.md).

## Story and places

- Outdoor maps and world models of your own. A new room can have its own floor plan and walls (drawn with the look of the game's rooms), but it is still built on a room of the game (its light, camera, script and exit), and event zones need triggers the map already has.
- Adding, moving and removing people with a tool that places them; building a new place in a 3D program and bringing it in.
- A higher-level language for story scripts, instead of raw instructions.
- Better names for the script's commands. A script's own variables and about 610 story flags have guessed names only.
- Menu entries other than the field menu (the shop, the PC, the PDA).

## Pokémon, moves and items

- A tool that makes a Pokémon model in the game's format. Today a model comes from the game's own files or from a converter.
- Changing the inside of a move animation (particles, camera path, sounds). Mixing the three pieces of existing animations works today.
- The Pokémon's big body picture in menus for a new species. It uses the copy's picture today.
- More than 4096 new Pokémon, moves or items (raised from 1024 in 0.7.1). The limit comes from the spare rows in the game's tables, and the port follows when that number is raised.
- More TMs than the pocket holds, more tutors, more bag slots, and abilities past 255. (Shadow Pokémon past row 127 are built for More Shadow Pokémon "All" since 0.7.6 and the save editor's Shadow Pokémon since 0.8.0; data mods cannot set them yet.) Each needs small changes in
  the game's own code. See "Bigger lists" in [add-pokemon-moves-items.md](add-pokemon-moves-items.md).
- Choosing a stand-in species in the launcher when taking a Pokémon out of a mod. The command line has `--species-map`.

## Scripts and battles

- Hooks that let a script make the trainer AI choose something, and hooks for the effects of other abilities.
- A Luau route that returns battle effect blocks, `force_double`, bag items banned by a rule set, and field states that change damage by themselves.
- Writing the game's tables from a script at run time. A save and a replay depend on those tables, so only the named, checked writes exist.
- PC and PDA menu entries, and a different mod version per save.
- Starting a song from Luau (a story script can start one).
- Reloading data values while the game runs. The game reads its tables once at start-up.

## Sound and looks

- Songs the game plays from music instructions instead of a recording, and a check that listens (the checker looks at the files, not at the sound).
- Models and animations of your own for new trainers and for world objects. Replacing an existing model works today. Also a model that the port builds
  from the player's disc when the game starts, so that it can be shared.

## Mod management

- Story-object checks in the mod checker.
- More permissions in the launcher, as more kinds of mods can do more.
- The same tools for Colosseum, and one mod for XD and Colosseum. The format is ready, and Colosseum itself comes after XD 1.0. Colosseum's table and field
  names, its hooks, and a check of whether people, chests, doors and memo formats match XD's are still to do.

## How to ask

If something you need is missing from this list, or your mod needs something the script calls can't do yet, ask: on the project's
[Discord](https://discord.gg/XVbDVXH4Pn) or as an issue on [GitHub](https://github.com/imyourhuckleberryponcho/Pokemon-XD-PC-Port/issues).
What you want to make decides what gets built first.

A good request for a new hook (a battle hook, a game event, a value to read or change) says:

1. **What you want to make.** "A mod where each trainer's lead Pokémon holds a random berry", not only "I need a hook".
2. **Which moment in the game.** When should your script run: a battle's start, a move being chosen, a room loading, the party menu
   opening, a Pokémon levelling up...
3. **What you'd read and what you'd change.** For example: read the foe's team; change the held item of its first Pokémon.
4. **An example.** The few lines of Luau you would like to write, even if the call doesn't exist yet:

   ```lua
   -- a wish: this hook and these fields don't exist (yet)
   on("battle.foe_team", function(e)
     e.foe[1].item = ITEM.ORAN_BERRY
   end)
   ```

Hooks and calls are added in the port's updates, and the changelog names them. When your mod uses one, put the first port version that
has it in `mod.json` as `"needs_port"` (for example `"needs_port": "0.9.1"`; see [sharing.md](sharing.md)). Players on an older port are
told in plain words that the mod needs a newer one, and the mod stays off instead of failing.

## See also

- [status.md](status.md): what works today
- [two-games.md](two-games.md): the shared mod format
