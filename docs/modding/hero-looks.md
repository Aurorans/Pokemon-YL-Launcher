# More Player Models (an optional mod, and an example)

Play as **Wes, Brendan, Rui or May** instead of Michael. Only the look changes: the story, the save, the hero's data and the game's rules
stay the game's own, and the hero walks and runs at Michael's speed. The random numbers can come out differently than with Michael
(another hero's files have other sizes, so the game loads them in another number of steps).

It is a **mod**, a separate download (not inside the game package or its updates). It holds only its `mod.json`, a make script and a
read me: the heroes are made on your PC from your own discs. Without it, or with it switched off, the launcher and the New Game screen
are exactly as without it. It is made for the plain USA disc (GXXE01), not for Pokémon XG.

## For players

1. Launcher, **Mods** page, **Add a mod (.zip)...**: choose the mod's zip (or drop the zip on the launcher window). The launcher adds the
   mod and makes the heroes while it does: it asks for your **Pokémon Colosseum** disc (USA or Europe) with **Choose disc**, unless one is
   already set up on the Extra assets page. Your XD disc (Disc page) is needed too. It takes about a minute and a half. When it says
   "Installed", tick the mod in the list.
2. **New Game**, setup screen: under the row **More Player Models** (On) is the row **Hero**: Michael (the default), Wes, Brendan, Rui or May.
3. The choice is kept with the playthrough. It can be changed later on the game's MODS page or with "Change Hero..." in the launcher (it
   shows after a restart). If the heroes are not made on that PC, the game says so and shows Michael; nothing else changes.
4. The Extra assets row **More Player Models** stays there while the mod is on, to make the heroes again (for example after a new version of the
   mod: the launcher says "out of date").

In battle Wes, May and Brendan use XD's own battle models of them; Rui is her field body with Michael's battle motions. Pictures that
show Michael's face (the close-ups, the P*DA portrait) show the chosen hero.

## For mod makers: how it is built

More Player Models is the example of two things a mod can do:

- **A choice on the New Game screen.** `mod.json` declares `"choices"`: here one choice, `hero`, with the options Michael, Wes, Brendan,
  Rui and May. What a value does is a folder of the mod, `choices/<choice id>/<value>/`, laid out like the mod's top (`fsys/`, `data/`,
  `textures/` ...) and read on top of the mod while that value is chosen. The default (Michael) needs no folder, so with Michael the mod
  changes nothing. An option is offered when it is the default or its folder exists (also in the made folder, `made/choices/...`). A
  script reads the value with `mod_choice("hero")` ([story-scripts.md](story-scripts.md)).
- **A make step** with a make script ([building-from-the-disc.md](building-from-the-disc.md)). The script reads the player's XD disc
  and Colosseum disc (a `"disc"` block in `"make"`, arguments `--disc2 colosseum={disc}`) and writes each hero's folder,
  `made/choices/hero/<hero>/`: the archive entries that hold the hero's models (`fsys/<archive>/#<entry>`), the hero's people-info rows
  (`data/people.json`) and the face pictures (`textures/`, Dolphin-named). `made/mod.json` holds the mod's version, so the launcher can
  say "out of date, make again" after an update.

Two generic helpers of the port that any mod's people-info data file may use:

- `_rows` names the model each row is for; the game finds the rows in its own table by the model's id, so the row numbers are not the
  fixed numbers of one disc.
- `_parts` maps, per Michael model, his joint numbers to the new body's joints of the same body part, so things a field script hangs
  on the hero sit in the right place.

The make script is deterministic: the same discs and the same script give the same bytes on Windows, Linux and Mac.
