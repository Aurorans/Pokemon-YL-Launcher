# The Safari Zone (an optional mod, and an example)

> Experimental. Nothing of the game is in the mod: its rooms are made from your own disc when you add it.

The Safari Zone is a place of its own on the world map: an outdoor plaza, a lobby building with a desk, and a big Safari area (a
meadow, a forest, a lake, rocks with a dark grotto, a desert, and beyond an east gate ruins, an ice hollow and a frosty cave), each with
its own ground, scenery, tall grass and Pokémon. A battle there is played by the classic Safari rules. With the mod off the game is the
plain original.

It is also an example of what any mod can use: [`safari_battle`](story-scripts.md) (the battle), `money()` / `pay()` (the fee),
room [patches](room-format.md) (the grass and the trees), a world map place that appears with a flag of the mod (`"flag": "@name"`,
[room-format.md](room-format.md)), a [P*DA mail](story-scripts.md) (the invitation), Pokémon walking about in the field
(`field_pokemon`), the mod's own saved numbers, and a [make script](building-from-the-disc.md) that builds the rooms from the player's disc.

## For players

1. The mod is a separate download (not inside the game package or its updates). Launcher, **Mods** page, **Add a mod (.zip)...**:
   choose its zip (or drop the zip on the launcher window). Adding it makes its rooms from your XD disc (the Disc page's, the plain
   USA game) in a few seconds.
2. Tick the mod in the list. It is a "place" mod: it can be added to a playthrough that is already going, or chosen at New Game.
   (The Extra assets page, tab Other, **Make the Safari Zone**, makes the rooms again.)
3. In the game it opens when you reach **Agate Village**: the SAFARI ZONE appears next to it on the world map and a P*DA mail
   ("Grand opening!") invites you. A save already past that point gets it the next time it arrives in Agate Village.
4. **The lobby:** the desk clerk takes P500 and gives you **30 SAFARI BALLS** and **600 steps**; you walk through the back gate into the
   area. The guide (left) explains the rules and where which Pokémon live, and asks how Pokémon should appear (tall grass, walking
   about, or both). The records keeper (right) shows your visits and catches.
5. **The area:** every step counts. In tall grass a step can start a battle; Pokémon walking about start one when you walk into them.
   Water Pokémon swim in the garden's pond: stand at the water's edge and one comes over and waits beside you; walk up to it to meet it.
   In the far side and the ice cave the C stick turns the camera round the hero.
6. **The battle:** BALL / ROCK / BAIT / RUN. A caught Pokémon goes to your party, or to the PC when the party is full, and keeps the
   SAFARI BALL.
7. **The end:** when the steps or the balls run out, a page says so and you are back in the lobby. Saving inside works; CONTINUE puts
   you back with the same balls and steps.

**Which Pokémon:** each part has the Pokémon that live in such a place in the main series (Gen 1-7; the Gen 4 and Gen 5-7 species join
when your playthrough has those packs). Never legendary or mythical Pokémon, Ultra Beasts, Mega or other extra forms (Alolan forms
are met), and never the game's own Shadow Pokémon. First stages are common, fully evolved Pokémon rare. Levels are mostly 10 to 25.
A Pokémon can be shiny, at your playthrough's odds; a shiny one walking about is shiny in its battle too. Pokémon walking about call out
with their own cry now and then.

## For mod makers: changing it

The mod's own script, `scripts/safari_zone.luau`, holds the numbers at its top (the `TUNING` block): the fee, the balls and steps, how
often a step in grass starts a battle (`RATE`, `GROTTO_RATE`, `GRACE_STEPS`), the levels, which types live where, when it opens
(`OPENS_WITH`), and `CRIES` (false keeps the roaming Pokémon quiet). The rooms come from the mod's make script (`make/make.luau` and the
plans it reads): it reads a house of Agate from the player's disc and builds the Safari's rooms from the game's own pieces (grass,
ferns, palms, rocks, trees, the desert's boulders); the snow, ice and snowy pines are the mod's own models.

Roaming Pokémon use the mod's own random numbers, never the game's, so they never change the game's random numbers.

**The pond (1.1.0, 1.2.0).** The garden's pond is the Pre Gym basement's own water; `make_recipes.py` keeps the lawn under the garden
off it (`POND_WATER`, `lawn_round_pond`) and adds a bank on its east side (`POND_BANK_E`, `pond_walls`). Pokémon that cannot walk on
land (`NO_LAND_NAMES`: fish, jellyfish, whales...) swim in it (`SWIM_WANT` at once while the hero is within `SWIM_FROM` of the
water); while the hero stands within `SHORE_NEAR` of the edge, `SHORE_CALL` in 100 of their next spots are the shore beside him
(`SHORE_IN` into the water, `SHORE_SIDE` along the bank to his side, never straight onto him); the nearest one is always called over at
once (`swim_call`) and waits there while his spot on the bank stays within `SHORE_STAY`, else it follows him along the shore. A swimmer
starts its battle only when the hero **walks** to within `SWIM_TOUCH` of it (one swimming past a hero who stands still starts nothing),
on the Oasis beach as every pond battle (`safari_wild_lake`, battle floor 58).

**How many walk about (1.1.0).** `ROAM_WANT` keeps 4 to 7 in the garden and the far side, 2 to 4 in the frosty cave; a missing one
comes within 1 to 3 s (`SPAWN_EVERY`, `SPAWN_EVERY_SHORT` when two are missing), always out of the picture (with widescreen the
wide picture counts), never within `APART` of another; with none within `LONELY_R` of the hero for `LONELY` frames one comes at once.
`lua safari_dev_stats 1` also logs "roam view": roamers in view per second, seconds with none in view, pop-ins; `lua safari_dev_notouch 1`
lets the hero walk through them (walks for measurements).

Limits worth knowing when you build big rooms:

- keep the patch copies of an area to a few hundred ([room-format.md](room-format.md), "Patches");
- keep a room's own shapes (`solids`) to about 6000 corners: they are one model, drawn whole whenever any of it is in view, and too many
  overflow a graphics buffer;
- at most 8 Pokémon can walk about at once (the port's `field_pokemon` slots).

Test helpers for the developer menu (`XD_DEV_MENU=1`): `lua safari_dev_start 0` (a visit without the fee), `lua safari_dev_encounter
<species> <level>`, `lua safari_dev_rate 0` (no battles: a walk for pictures), `lua safari_dev_lists` (every part's list in the log),
`lua safari_dev_roam <species> <x> <z> [shiny 1] [still 1]`, `lua safari_dev_clear`.

## What is not there yet

- A check that the party or the PC has room before the fee is taken.
- On some battle floors the wild Pokémon stands partly behind the menu (each part borrows one of the game's own battle floors).
