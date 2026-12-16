# Modding Pokémon XD (Pokemon XD PC)

> For Pokemon XD PC 0.9.0. The mod format is still young: parts marked "Experimental" can change.
>
> Some pages name helper scripts in `tools/story/` and `tools/examples/` (story scripts, rooms, worked examples). Those folders are not
> in the public repository yet; they come in a later update. Everything else here works with the game and the launcher as released.

A **mod** is a folder that changes Pokémon XD: Gale of Darkness on PC. A mod can change numbers (stats, moves, trainers, shops), text,
pictures, sound and models, add new Pokémon, moves and items, add new effects and abilities to battles, and change the story with
scripts, up to new places. The game reads your own disc as always and applies the mod on top. Nothing on the disc is changed, and with
every mod off the game is the plain original.

**The one rule:** a mod never contains anything copied from the game (no pictures, sounds, models or text from the disc) and never
contains programs. Every player brings their own disc; a mod holds only your own work and small instructions ("make this number 90").
When a mod needs pieces of the game, it builds them on the player's PC from their own disc. See [sharing.md](sharing.md).

## Start here

**Just want to play with mods?** Read [using-mods.md](using-mods.md): where mods go, how to add one ("Add a mod (.zip)..." on the
launcher's Mods page, or the Browse tab), switching it on, and what mods do to saves.

**Want to make one?** Follow this path:

1. [getting-started.md](getting-started.md): a first mod in ten minutes (two numbers, no programming).
2. [change-data.md](change-data.md): change stats, moves, trainers, shops and text. Most mods are only this.
3. [sharing.md](sharing.md): check your mod and pack it. Then publish it on Thunderstore, so players find it on the launcher's Browse
   tab: [Publishing on Thunderstore](sharing.md#publishing-on-thunderstore-the-launchers-browse-tab), with a step-by-step
   [first upload](sharing.md#your-first-upload).
4. When you need more, pick a topic below. [status.md](status.md) says what works today and how settled each part is;
   [troubleshooting.md](troubleshooting.md) says what the messages mean.

Using an AI helper? It has its own guide: [../modding-ai/README.md](../modding-ai/README.md).

## All pages

**Basics**

| Page | What it covers |
|---|---|
| [getting-started.md](getting-started.md) | A first mod in ten minutes |
| [using-mods.md](using-mods.md) | Where mods live, adding and switching them, when a mod may be switched, saves |
| [status.md](status.md) | What a mod can do in this version, and how settled it is |
| [sharing.md](sharing.md) | Check, pack, sign, update and publish a mod (Thunderstore) |
| [troubleshooting.md](troubleshooting.md) | What the messages mean |
| [roadmap.md](roadmap.md) | What is planned |

**Data: Pokémon, moves, items**

| Page | What it covers |
|---|---|
| [change-data.md](change-data.md) | Change stats, moves, trainers, shops and text |
| [add-pokemon-moves-items.md](add-pokemon-moves-items.md) | Add new Pokémon, moves and items |
| [labels.md](labels.md) | Stable labels so saves find a mod's rows |
| [save-extension.md](save-extension.md) | The extra save file and the limits of each list |

**Battle scripts (Luau)**

| Page | What it covers |
|---|---|
| [battle-scripts.md](battle-scripts.md) | Luau scripts for battles |
| [battle-effects.md](battle-effects.md) | New move effects, abilities and battle rules |
| [luau.md](luau.md) | The script language and its limits |
| [lua-names.md](lua-names.md) | Names instead of numbers in scripts |

**Story, places and people** (experimental)

| Page | What it covers |
|---|---|
| [story-scripts.md](story-scripts.md) | Story and event scripts, new rooms, followers, a second player |
| [story-objects.md](story-objects.md) | People, zones, chests, music and doors |
| [rooms.md](rooms.md) | Your own rooms: walls, furniture, pieces of other rooms, entrances, camera |
| [model-looks.md](model-looks.md) | Hair and other optional model pieces that come and go with the story, changed trainer teams |
| [room-format.md](room-format.md) | The room recipe format (for a program that makes rooms) |
| [building-from-the-disc.md](building-from-the-disc.md) | Make scripts: how a mod builds pieces from the player's own disc |
| [minigames.md](minigames.md) | A full-screen minigame of your own (slots, roulette, cards): pictures, buttons, sounds, a result |
| [safari-zone.md](safari-zone.md) | The Safari Zone optional mod: a whole new place, as an example |
| [hero-looks.md](hero-looks.md) | The More Player Models optional mod: New Game choices and a make step, as an example |

**Looks, sound and languages**

| Page | What it covers |
|---|---|
| [characters-and-models.md](characters-and-models.md) | Your own 3D models |
| [music-and-sound.md](music-and-sound.md) | Your own songs, cries and sounds |
| [textures.md](textures.md) | HD texture packs |
| [translations.md](translations.md) | Languages and message text |

**More**

| Page | What it covers |
|---|---|
| [two-games.md](two-games.md) | One mod for several games (XD and Pokémon XG) |
| [reload.md](reload.md) | Reload while the game runs |

## Where to ask

The project's [Discord](https://discord.gg/XVbDVXH4Pn), or an issue on the
[GitHub repository](https://github.com/imyourhuckleberryponcho/Pokemon-XD-PC-Port/issues). Say what you want to make: that decides what
gets built next.

### Asking for a new hook

Sometimes a mod needs something the script calls can't do yet: a new battle hook, a moment in the game a script can't see, or a value
it can't read or change. Then ask for it, on the [Discord](https://discord.gg/XVbDVXH4Pn) or as a
[GitHub issue](https://github.com/imyourhuckleberryponcho/Pokemon-XD-PC-Port/issues). Say:

- what you want to make (the mod, in a sentence or two);
- which moment in the game (for example "when a Pokémon is sent out", "when the hero enters a room", "when the PC closes");
- what your script would read there, and what it would change;
- a small example: the few lines of Luau you would like to write.

New hooks come with the port's updates. A mod that uses one names the oldest port version it works with in `mod.json`
(`"needs_port": "0.9.1"`, see [sharing.md](sharing.md)): an older port then says so in plain words and leaves the mod off. More in
[roadmap.md](roadmap.md#how-to-ask).
