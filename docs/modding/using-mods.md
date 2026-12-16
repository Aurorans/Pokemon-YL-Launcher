# Using mods

> Early version: the mod format can still change.

**What this page covers:** where the mods folder is, how to switch a mod on, when a mod takes effect and what it does to saves, and the rules every
mod follows.

## Where mods live

Each mod is one folder inside the **mods folder**:

- Windows: `%APPDATA%\Pokemon XD\mods`
- macOS: `~/Library/Application Support/Pokemon XD/mods`
- Linux: `~/.local/share/Pokemon XD/mods`
- With the "portable" setup: the `portable\mods` folder next to the program.

To find it, open the launcher, go to the **Mods** page and press **Open the mods folder**.

You do not have to copy a mod there yourself: on the **Mods** page press **Add a mod (.zip)...** and choose the mod's zip file, or drop the zip on the launcher
window. The launcher checks it, adds it **switched off** and, if the mod has a make step (a part made from your own disc), makes it right away
("Installing ...", then "Installed ... Tick it in the list to use it"). The **Browse** tab (Windows, Linux, Mac) lists the mods of the port's
community on Thunderstore and installs them the same way; it asks before it goes online. See [sharing.md](sharing.md#publishing-on-thunderstore-the-launchers-browse-tab).

Texture packs live in a separate folder, `textures\GXXE01\<pack name>`, in the same data folder (see [textures.md](textures.md)).

## Switch a mod on

A mod in the folder is found the next time the launcher or the game starts. It is added to the list **switched off**, and a mod is never used until it
is turned on. (Texture packs are the one exception: they come in switched on, because they only change pictures.)

To turn a mod on, use one of three ways:

1. **The launcher's Mods page.** Switch the mod on. When two mods change the same thing, the one lower in the list wins; the page has buttons to
   move a mod up or down.
2. **The game's own MODS page** on the title screen (left of SETTINGS). Change the list, then choose Apply and restart.
3. **By hand.** Open `mods.ini` in the data folder (next to the mods folder) and write `your-mod-id = on` under the profile in use.

## When a mod takes effect

Every mod says how it works with saves in the `applies` field of `mod.json`:

| Value | Meaning |
|---|---|
| `any_time` | Looks and sound only (textures, fonts). Can be switched at any time |
| `restart` | Read when the game starts and not kept in the save (for example text). Switch it on the title menu; the game restarts. Saves are not touched |
| `place` | A mod that only adds a place (Safari Zone, Battle Tower), or only adds things to a room of the game (a door, a person, a spot that starts something: [rooms.md](rooms.md) "Adding to a room of the game"). Can be added to a game that is already going. Taking it out again asks first (it can break that save) and makes a copy of the save. The Save page's "Places" line and the Continue question say when a place a save uses is missing |
| `new_playthrough` | Anything that changes the world, the rules or what is stored in a save (stats, trainers, new Pokémon, scripts). Chosen on the New Game setup screen; the save then remembers which mods it was made with. This is the default and the safe choice |

The port does not just believe the claim: it looks at what the mod really changes, and a mod that claims less than it does is treated
by what it does (the mod's row says why).

## Choices at New Game

A mod can offer its own rows on the New Game setup screen (for example More Player Models' **Hero**, or Co-op: Player 2's **Player 2** look).
They show under the mod's row while the mod is on there, and the choice is kept with the playthrough. Some can be changed later on the
game's MODS page or the launcher's Save page.

## Mods that need something of yours

- **Extra assets:** a mod can need (or only like to have) something you make on the launcher's Extra assets page from your own discs:
  the Battle Revolution or Ultra Sun / Ultra Moon models, the Gen 4 or the Gen 5-7 pack. Until it is made, the mod is not used, and the
  Mods page says what to make.
- **A newer port:** a mod can name the oldest version of the port it works with; an older port says so and leaves the mod off.
- **A make step:** some mods build their pieces from your own disc when you add them (Battle Tower, Safari Zone, More Player Models). A mod
  never contains programs; the port's own `mod_make_script` runs the mod's make script in a sandbox.

## Saves

A save made with new Pokémon, moves or items belongs to the mods that added them. If it is loaded without those mods, the game refuses to read the
memory card instead of damaging it. See [change-data.md](change-data.md#saves-and-mods) and [troubleshooting.md](troubleshooting.md).

## Rules for every mod

- Never put game files in a mod: no pictures, sounds, models or text copied from the disc. Every player supplies their own disc. A mod holds only
  the author's own work and small instructions ("make this number 90"). See [sharing.md](sharing.md).
- A mod must never break saves.
- Mods are read when the game starts. After a change, restart the game. The exception is the developer setting in [reload.md](reload.md).

## See also

- [getting-started.md](getting-started.md): make a first mod
- [sharing.md](sharing.md): check, pack and share a mod
- [troubleshooting.md](troubleshooting.md): what the messages mean
