# Making your own rooms
> Early version: the format can still change.

**What this page covers:** how a mod makes a **new room** that looks and plays differently from the game's rooms: walls you add or take
out, furniture you hide or move, pieces borrowed from other rooms of the game, new entrances and your own camera. The room is described in one
small text file (a **recipe**). The mod holds no part of the game: the game builds the room from the player's own disc when it starts.

Rooms belong to PokÃ©mon XD, not XG. A mod with rooms is chosen when a New Game starts (it adds rows the save has to agree with).

## The idea

A new room starts as a **copy of a room of the game** (its "base": the walls, floor, light, camera, text and script). You then change the copy.
The recipe lists the changes:

- **hide** a piece of the room's model (a bed, a shelf) and **move** one (with its collision, if you say so);
- **add a piece** from another room of the game (a counter from a PokÃ©mon Center), with a box round it so the hero can not walk through it;
- **add walls** and boxes (invisible: collision only) or **remove** a wall;
- give the room its own **entrances** (where the hero arrives) and **camera**;
- or give it **a shape of its own** (below): your own floor plan, with walls and floors that look like the game's.

People, chests, music, zones and doors are added as for any room, in `objects/<room>.json` ([story-objects.md](story-objects.md)).
The room's script is written as for any new room ([story-scripts.md](story-scripts.md) "New rooms").

## A room of its own shape

A room does not have to keep the shape of its base. With a `shape` block in the recipe you draw the room's **floor plan** yourself: a list of
corners, in order round the room (an L, a T, a room with a bay, an angled corner). The game then builds:

- a **floor** inside the outline, a little darker along the walls as in the game's own rooms;
- **walls** along every side, with a top edge and an outer face, and **openings** where you put doors;
- the **collision** to match: the hero walks on the floor and stops at the walls, and walks out through the door.

What it looks like comes from the game itself. You name a few **surfaces**: each one is "look like this mesh of that room" (the floor of an
Agate house, the plaster wall of another, the wooden edge on top of the walls). The game copies that mesh's material and picture from the
player's disc and lays it on your floor and walls, repeated at the same size as in its own room, with the same painted-in light. So the
new room looks like it was always in that town. Then you furnish it as before: bookcases, tables and plants are `pieces` of other rooms.

The base room still matters: it gives the light, the camera, the room's text and script, and its **exit**. A door with `"exit": 0` takes the
base room's exit and puts it in your door opening, so walking out of your door leaves the room the way the base room's door does.

To find surfaces, list a room's meshes: `xd_room_parts <your disc> surfaces M3_houseD_1F`. Each line tells which part of the room's picture a
mesh uses, how many units it covers, its colour, and whether it is lit by the room's lights. The full list of fields is in
[room-format.md](room-format.md) "A room of its own shape".

**The worked example** is the Reading Room of Agate Village (`tools/story/examples/reading_room.py`): a hall with a reading alcove behind it
(a T-shaped plan no Agate house has), with the floor of one Agate house, the walls of another, their bookcases, sofa, reading table, a
plant, windows with light falling in, and a librarian at her desk. You walk in through a door on a house in Agate Village.

**A second example** is the Battle Tower (`tools/story/examples/battle_tower.py`): a lobby, a waiting room, a battle hall and a battle stage,
each with a plan of its own, built from Mt. Battle's and Realgam Tower's pieces mixed together. Its battle hall shows **inlays**: a court
of Mt. Battle's sandstone with a gold edge laid into Realgam's marble floor. Its place on the world map appears after the story is beaten
(a flag of the mod, `"flag": "@tower_open"`), and a P*DA mail invites the player (story-scripts.md "P*DA mail").

**A third example** is the Safari Zone (`tools/story/examples/safari_zone.py`, [safari-zone.md](safari-zone.md)): an outdoor plaza, a lobby, and a
big outdoor area with six parts made of pieces from nine rooms of the disc, patches of grass and trees, and its own world map marker.

## Steps

1. Pick the base room: `xd_room_parts <your disc> list` shows every room with its size, models and joints. `xd_room_parts <disc> parts M3_houseA_1F --json parts.json`
   lists the pieces of one room: each **joint** has a number, a place and a size. (The numbers are only a name for a piece; the same disc always gives the same numbers.)
2. Make the mod folder with `data/story_rooms.json` (`{ "add": { "floors": { "reading_room": { "copy": "M3_houseA_1F" } } } }`) and
   `rooms/reading_room/room.json`, the recipe. The spec of every field is in [room-format.md](room-format.md).
3. Check it: `xd_room_build <your disc> rooms/reading_room/room.json --out <a folder under build>` tells you every problem found, or what it made, and
   writes `topview.png`: the room's collision from above (red = walls, green = ground, blue = door planes, yellow = event triangles).
4. Test it in the game: the dev menu (F9) warps to any room, new rooms come after the game's own.

If the recipe is wrong, the game says why in its log and the room stays a plain copy of its base. A map or collision file that is broken in
any other way is refused the same way: it never reaches the game's loading code.

## Example recipe

```json
{
  "format": "xd-room", "version": 1,
  "name": "reading_room",
  "base": "M3_houseA_1F",
  "hide": [ { "model": 0, "joint": 28 } ],
  "pieces": [ { "from": "M1_pc_1F", "model": 0, "joint": 12, "at": [-20, 0, 5], "collide": "box" } ],
  "walls": { "boxes": [ { "cx": 0, "cz": 8, "sx": 8, "sz": 8, "height": 20 } ] },
  "entrances": [ { "x": 0, "y": 0, "z": 29, "angle": 0 } ]
}
```

## Things to know

- **The hero is a ball of radius 3.5.** He stops that far from a wall. Walls you add are tall (`height` 22 by default): rooms are seen from the south,
  so a tall wall on the south side hides the hero (the game's own walls there are low).
- **Collision and picture are separate.** Hiding a piece does not remove its collision, and moving one moves it only if you say `collision`.
- **A piece takes the room's light.** Its colours come from the room it comes from, lit by the new room's lights.
- **Size.** A room may not be bigger than the largest room of the game; a piece brings its pictures with it (a PokÃ©mon Center's hall is nearly 1 MB).
- **At most 64 collision records.** The game keeps its state for 64 per room.
- The room's exits are the base room's exits (they take the hero to the neighbours of the base room). With a `shape`, a door with `"exit"` moves the base's exit into your opening, and `"to"` sends it where you like: another room of your mod, a room of the game, or the world map (room-format.md). Without a shape, use a zone whose script moves the hero.
- A room can be a **new place on the world map** (`"world_map"` in its recipe, room-format.md "A place on the world map"): the player travels there like to any town.
- A recipe's hashes (`base_hash`, a piece's `hash`) make a different disc version refuse the room instead of building something odd.

## Limits (so far)

- Your own models (`"gltf"` pieces, a `.glb` from Blender) are drawn with vertex colours and one picture per material, **not lit** by the room's lights, **opaque** (no see-through),
  PNG pictures only (docs/modding/room-format.md "Your own models"). Collision from the model's mesh (`"collide": "mesh"`) works for your own models only, not for a piece of the game.
- Animated pieces (doors, flickering lights) of the game are not copied as animated. Your own models can have **flowing water**: `"scroll"` on the piece
  slides one material's picture for ever (room-format.md "Moving water", needs 0.9.13; example `tools/examples/room_scroll`).
- A `shape` builds flat floors with straight walls of one height (lower on the camera's side if you like); no stairs or second floors yet (a ramp of your own glTF model can be walked up). All walls of a room share one set of bands.

## Changing a room of the game
A folder `rooms/<archive name>/room.json` named like a room of the disc (for example `rooms/M3_out/room.json` for Agate Village) is a recipe for THAT room:
`pieces`, `hide`, `move` and `walls` work as for a new room; the game builds the room from the player's disc at start-up and uses it in place of
the disc's file. `camera` is not used (the room keeps its own). `entrances` are ADDED after the room's own ones (the room's doors keep working); they
are numbered from 32 up (the room's own list is padded to 32 first, so the numbers are known when the mod is built). An entrance with
`"exit_of": "<a room the mod adds>"` is where that room's exit comes out: the exit rows that lead to this room are changed to it. Example: the Reading
Room's door is a door piece borrowed from another house (`M3_houseD_1F`, model 2, joint 1) placed on the front wall of an Agate Village house at
`[-217.5, 40, 17.8]` (the hero's ground level there is 40), with a zone of `objects/M3_out.json` in front of it that sends the hero into the new room,
and the entrance `{ "x": -217.5, "y": 40, "z": 30, "angle": 0, "exit_of": "reading_room" }` where the room's exit brings the hero back out, in front of
that door (without it the exit is that of the room it copies: the house door next to it). Two mods may not change the same room; the second is refused (the exception, mods that only add, is below).

## Adding to a room of the game, without changing it (a place that can join a game that is going)

A mod that only **adds** to a town (a door, a person, a spot that starts something) is still a **place** mod. It can be switched on in a playthrough
that is going, and switched off again, and the town is exactly the game's own whenever it is off. The test is simple: the mod may put things into the
town, and may not change, move, hide or replace anything the town already has. Set `"applies": "place"` in `mod.json`.

What counts as an addition, and what does not:

| You may | You may not (the mod then counts as `new_playthrough`) |
|---|---|
| `rooms/<town>/room.json` with only `pieces` (a door or a marker borrowed from another room of the game, or a model of your own) and `entrances` | `hide`, `move`, `walls`, `shape`, `camera`, `effects`, `world_map`, `base_transform`, `exits` in that recipe; any other file in `rooms/<town>/` (your models go in `rooms/<town>/parts/`) |
| `objects/<town>.json` with `people`, area `zones` and `chests` | `replace_people`, `doors`, `music`; a person's `talk` / `move` or a zone's `run` that name a function of the town's own script; a zone that uses one of the town's own map events |
| a data file that adds rows (your own room, your own flags, your own person rows: [change-data.md](change-data.md) "Adding a person row") | a data file that changes a row the game already has |
| scripts (Luau) that give, take and start your own things | `fsys/` or `files/` that replace a file of the game, `texts/<town>.json`, `common_script/` |

`xd_mod_check` says which of your files made the mod a `new_playthrough` one, and why.

### The pieces of it

1. **A door you can see**: a piece in the town's recipe, `rooms/<town>/room.json`:

   ```json
   { "format": "xd-room", "version": 1, "name": "agate_door", "base": "M3_out",
     "pieces": [ { "from": "M3_houseD_1F", "model": 2, "joint": 1, "at": [-217.5, 40, 17.8], "collide": "none" } ],
     "entrances": [ { "x": -217.5, "y": 40, "z": 44, "angle": 0, "exit_of": "my_room" } ] }
   ```

   The piece is drawn in the town, nothing of the town moves. The entrance is added after the town's own (number 32 up); `"exit_of": "my_room"`
   makes the exit of **your** room (the room your mod adds in `data/`) come out there, so the hero walks out of your room and stands at that spot of the street.
   Put the entrance in front of the door, **outside** the zone that starts the way in (see below): a hero who arrives inside the zone starts nothing
   until he has stepped out and in again.
2. **A person who talks**, and **a spot that starts something**: `objects/<town>.json` ([story-objects.md](story-objects.md)). They run **your own Luau story
   function** (`talk_lua`, `run_lua`), not a function of the town's script. The town's script stays as the game has it; the port puts two small generated
   functions beside it that call yours.
3. **The way in**: your story function calls `enter_room("my_room", 0)`. The hero goes to the entrance of your room when the function ends, with the game's
   own fade. **The way back** is your room's exit and the entrance with `exit_of`: the hero stands at the street spot again.

A first example you can run, `tools/examples/additive_room`: a door and a person with a look of their own in Agate Village, leading into a small room of the
mod and back.

### Saves

- A save made while the mod was on stays valid with the mod off, and the other way round: the town's script, people, doors and chests were never touched.
  The mod's door and person are simply not there when it is off.
- An additive recipe is **not** pinned in the playthrough's setup file, so CONTINUE never asks "this room changed" because of it. (A recipe that
  hides, moves or replaces something is pinned and asked about, as below.)
- **A person who is added while the hero stands in that room** (switching the mod on, then CONTINUE with the hero in the town): since 0.9.13 the person is
  there at once, set up as on a fresh entry (the game used to bring back only the people the save knew; before 0.9.13 the person showed only after the room
  was entered again, and a mod needed its own workaround). The same holds for a chest the mod added. A person the save DID list is brought back by the
  game as always, never twice. One thing to know: a person of the mod that is taken out of the room for good (not just hidden) by a script comes back
  after a CONTINUE; to make a person go away, hide it instead. The door piece, the zone and everything else are there at once.
- A save whose hero stands inside your door piece (or where your person stands) when the mod is on has the hero there with the mod off too: the town
  has no door there, so he is simply standing in the street. Put pieces against a wall, not on the middle of a path.
- If the save stands **inside your own room** and the mod is off, that is the same question as for any place: the launcher asks before taking a place out.

### Two mods in one town

Several mods may add **people, zones and chests** to the same room, if every one of them only adds: each one's people are numbered after the ones
before it, so they cannot clash (at most 48 people from all mods together). Only **one** mod can give a room of the game pieces or entrances (their
numbers and their collision would have to be built on each other's); the second is left out with a message. A mod that changes more than it adds
keeps the old rule: it can not share a room with anybody.

## Saves and changed rooms
The playthrough's setup file (next to the save) keeps a number for each room a mod gave a recipe or files (`room_recipes`). When you
CONTINUE and a room's files are not the ones the save was made with, the game says so in plain words and asks: keep playing (the setup
file then holds today's recipes) or quit. Your hero may stand inside what is now a wall, so make a copy of the save before you change a
room that a save is inside of.
