# Room recipe format (version 1)
> Early version: the format can still change. For people who write a program that makes rooms (an editor); modders: see [rooms.md](rooms.md).

A **room recipe** is one JSON file, `rooms/<name>/room.json` in a mod. It says how a new room is made from rooms the player's own disc
already has. A recipe holds **no game data**: only names of rooms of the disc, joint numbers and the author's own numbers. The game builds
the room in memory when it starts, from the player's disc. A program can write and read this file; nothing else is needed to make a room.

Rooms belong to Pokémon XD. Not available on Pokémon XG.

## Coordinates, units, directions (for a program that draws or writes rooms)

- Right-handed x, y, z. **x** east (right on the top view), **y** up, **z** south (towards the player's camera in the usual room view).
- Distances are the game's own units. A small house is about 80 wide; the hero is a ball of radius **3.5** (he stops 3.5 from a wall).
- Angles in the recipe are **degrees**. The game stores an entrance's angle in whole degrees (`0.0174533 * angle` radians).
- **Triangles: front faces are clockwise** (looking at the face, the vertices go clockwise) in these right-handed coordinates. Counter-clockwise
  faces are invisible.
- **A wall blocks from one side only.** A wall line from (x0, z0) to (x1, z1) has the normal (dz, 0, -dx); it stops a hero who stands on the side the
  normal points to (walking from the first point to the second in the top view, x to the right and z down, that is the LEFT side). A hero on the other
  side walks through it. `"flip": true` swaps the side. (Proven in the game: a wall at z = 20 stops a hero coming from the south only with `"flip": true`.)
  The walls of a `boxes` entry face outward: the outside is blocked, the hero stops 3.5 from the box.
- Joint numbers: every model of a room's map is a tree of joints; the number of a joint is its place in a walk that visits a joint, then
  everything below it, then its next sibling (depth first, children before the next sibling). The numbers are the same on every run for the
  same disc. `xd_room_parts <disc> parts <room> --json f.json` lists them with their places and sizes.

## The file

```json
{
  "format": "xd-room", "version": 1,
  "name": "reading_room",
  "base": "M3_houseA_1F",
  "base_hash": "bd26d5010d8a8532d9c8874a849d82b6f5bfe06c",
  "hide":   [ { "model": 0, "joint": 28, "children": true } ],
  "move":   [ { "model": 0, "joint": 4, "by": [10, 0, -5], "turn": 90, "collision": { "record": 2 } } ],
  "pieces": [ { "from": "M1_pc_1F", "model": 0, "joint": 12, "at": [-20, 0, 5], "turn": 180, "collide": "box", "hash": "..." } ],
  "walls":  { "add": [ { "line": [0, 20, 30, 20], "y": -2, "height": 22, "flip": false } ],
              "boxes": [ { "cx": 0, "cz": 8, "sx": 8, "sz": 8, "y": -2, "height": 20 } ],
              "remove": [ { "area": [2, -9, 39, -9] } ] },
  "entrances": [ { "x": 0, "y": 0, "z": 29, "angle": 0 } ],
  "camera":    [ { "kind": 0, "x": 0, "y": 0, "z": 0, "distance": 60, "height": 40, "rotY": 0, "radius": 80, "ratio": 1, "angle": 0, "pow": 1, "blend": 30, "fov": 30 } ],
  "effects":   [ { "bank": "M2_out", "id": 0, "at": [40, 0, -12] } ]
}
```

Unknown fields are reported, never silently ignored. Every list is optional.

| Field | Meaning |
|---|---|
| `format`, `version` | `"xd-room"` and `1`. Another version is refused. |
| `name` | the room's name (letters, digits, `_`, `-`; the folder `rooms/<name>/` and the mod's `data/story_rooms.json` use it) |
| `base` | the archive name of the room of the disc that is the **shell**: its model, lights, camera, text and script. Must be the room the mod's `story_rooms.json` says to copy. |
| `base_hash` | optional: SHA-1 of the base room's map as the author saw it. A different disc version is refused with a message. |
| `hide` | stops a joint (and with `children`, true by default, everything below) from drawing. Its collision stays (see `walls.remove`). |
| `move` | moves a joint by `by` (x, y, z) and turns it about y by `turn` degrees (exact only for a joint that has no x / z turn). `collision` moves collision with it: `{"record": n}` moves the whole collision record n (turning about its middle), `{"area": [x0, z0, x1, z1]}` moves the wall and ground triangles that lie wholly inside the rectangle. Door planes and event triangles never move. |
| `pieces` | copies a joint tree of **another room** of the disc (with its meshes and textures) into the room as a new model. `at` is where the piece's **bottom centre** stands (the middle of its meshes' box, its lowest point at height `at[1]`); `turn` turns it about y first. The first piece from a room brings that room's big shared blobs (vertex arrays and pictures: about 0.5 MB from the Pokémon Center hall); more pieces from the same room share them. `hash`: that room's map SHA-1 (optional). `collide`: `"none"`, `"box"` (a box round the piece's meshes, standing at `at`; height from the mesh or `height`) or `"mesh"` (only for your own models, below). Lights stay the room's, so the piece takes the room's light. |
| `pieces` with `gltf` | your **own model**: `{ "gltf": "parts/ramp.glb", "at": [x, y, z], "turn": 90, "scale": 1, "collide": "mesh" }`. The file is in the room's folder in the mod (`rooms/<name>/parts/ramp.glb`) and is part of the recipe (a changed model file counts as a changed recipe for the save question). Not together with `from`, `model`, `joint`. See "Your own models" below. |
| `scroll` (own models) | `{ "material name": [u, v] }`: that material's picture slides for ever, picture widths a second. See "Moving water" below (needs 0.9.13). |
| `"mirror": true` (pieces of the game, patches) | the piece drawn mirrored: east and west swapped in its own frame, before its `turn` (its meshes' hidden sides are swapped with it, so it is not drawn inside out). A mirrored and turned piece of a room no longer looks like the place it came from. |
| `base_transform` | `{ "mirror": true, "scale": 2.5, "turn": 90, "at": [x, y, z] }`: the **base room itself** (its models and its collision together) mirrored east-west, made `scale` times bigger, turned about y and moved, in that order, before anything else of the recipe. The room keeps the base's light, camera and script, and walks like it: its ground heights, banks and walls are transformed with it. Not together with `shape`. `hide` names the base's joints as before; `move` should not be used with it. Only for a base whose top joints turn about y alone (the report says so otherwise). The Safari Zone's garden is the Pre Gym basement this way. |
| `solids` | **your own shapes drawn with the look of the game's meshes**: `{ "surfaces": { name: surface, ... }, "faces": [ { "surface": "thatch", "points": [[x, y, z], ...], "u": [x, y, z], "shade": 0.8 }, ... ] }`. Each face is flat (3 to 64 corners in order round it, counter-clockwise seen from the side that shows) and tiled by its surface as a shape's walls are (`surfaces` as in a shape; `size` = the units one picture rectangle covers on the face). `u` = the direction the picture's u runs along the face (default: the first edge); `shade` = the colour times this (the light painted in: darker for a roof's side away from the sun). All faces become one new model. No collision: add `walls` or `boxes`. Example: the Safari Zone's huts (thatch roof, plank walls) in `tools/story/examples/safari_zone/make_recipes.py`. |
| `exits` | (a room **without** a shape) where the base room's exit planes lead instead: `[ { "exit": 0, "to": "safari_gate", "entrance": 0 }, { "exit": 1, "to": "world_map" } ]`. `exit` = the n-th collision record with exit planes (counted from 0, as a shape door's `exit`), `to` / `entrance` as a shape door's. The planes stay where they are. |
| `walls.add` | a vertical wall (2 triangles) from `line` = [x0, z0, x1, z1], from `y` up by `height` |
| `walls.boxes` | a free-standing box with its outside walkable: centre `cx`, `cz`, size `sx` by `sz`, from `y` up by `height` |
| `walls.remove` | takes out the wall triangles that lie wholly inside `area` |
| `entrances` | replaces the room's entrance list. Entrance 0 is where the hero arrives by default. `angle` in degrees. In a recipe for a room of the game they are added after the room's own, from number 32 up; `"exit_of": "<new room>"` makes that new room's exit come out there (docs/modding/rooms.md). |
| `effects` | particle effects of the game (steam, smoke, sparks, spray...) placed in the room the way the game's own maps place theirs. `bank`: the room of the disc whose particle file holds the effect, `id`: the effect's number in it, `at`: where it starts. Optional: `file` (the particle file's name, when that room has more than one), `turn` (degrees about y), `loop` (true by default). See "Effects" below. |
| `camera` | replaces the room's camera zones. The first is the default. Fields as the game's camera zone: `kind` 0 = circle, `distance` and `height` from the hero, `rotY`, `radius` (the zone's reach), `ratio` (ellipse), `fov` (degrees). |
| `shape` | a room of its **own shape**: a floor outline, walls, door openings, drawn with the look of meshes of the game's rooms; the base's models are hidden and its ground and walls replaced. See "A room of its own shape" below. |
| `world_map` | (a room the mod adds) a **place of its own on the world map** that takes the hero to this room's entrance 0. See "A place on the world map" below. |

People, chests, area zones, music and doors are **not** in the recipe: they are in `objects/<name>.json` of the same mod (see
[story-objects.md](story-objects.md)), which already does them. A program that writes rooms writes both files.

## A room of its own shape (`"shape"`)

With `"shape"` the room no longer looks like its base at all: the base's models are hidden, and a new floor, new walls and door openings
are built on an outline of your own. They are **drawn with the look of meshes of the game's rooms** (their materials, their texture pictures,
their painted-in light), read from the player's disc when the game starts. The base room still gives the light, the camera, the text, the
script and the exit; its ground, walls and event triangles are taken out of the collision, and new ground and walls are made from the outline.
`pieces` (furniture), `walls`, `entrances` and `camera` work as usual on top.

```json
"shape": {
  "surfaces": {
    "parquet": { "from": "M3_houseA_1F", "model": 1, "joint": 3 },
    "plaster": { "from": "M3_houseD_1F", "model": 0, "joint": 8, "uv": [0.0, 0.25, 0.125, 0.375], "size": [12, 20] },
    "trim":    { "from": "M3_houseA_1F", "model": 0, "joint": 1, "uv": [0.5, 0.25, 0.562, 0.48], "size": [10, 2], "turn": true, "color": [153, 165, 153] }
  },
  "outline": [[-40, 33], [40, 33], [40, -6], [20, -6], [20, -34], [-20, -34], [-20, -6], [-40, -6]],
  "floor": { "surface": "parquet", "y": 0, "edge_shade": 0.75, "edge_shade_width": 8 },
  "walls": { "height": 20, "front_height": 20, "thickness": 2, "bands": [ { "surface": "plaster", "to": 20 } ], "top": "trim", "outside": "plaster" },
  "doors": [ { "at": [0, 33], "width": 14, "exit": 0, "step": 10, "step_surface": "parquet" } ],
  "ground": [ { "area": [-5, 40, 5, 50], "surface": "parquet" } ],
  "inlays": [ { "circle": [0, 10, 8], "surface": "plaster" } ]
}
```

| Field | Meaning |
|---|---|
| `surfaces` | named looks. Each is **one mesh of a room of the disc** (`from`, `model`, `joint`, `mesh`: the joint's n-th mesh, 0 by default) whose material is copied. The game's rooms draw many things from one big picture (an atlas); `uv` = [u0, v0, u1, v1] is the rectangle of that picture to use (default: the rectangle the mesh itself uses), `size` = [along, across] the game units one rectangle covers (default: measured from the mesh: the same detail as in its room). The rectangle is repeated by cutting the new geometry into tiles (the picture can not repeat by itself). `color` = [r, g, b] or [r, g, b, a] 0..255: the vertex colour, which in these rooms holds the painted-in light (default: the middle colour of the mesh's corners inside `uv`). `turn: true`: the rectangle lies the other way round (its u runs across instead of along). `hash`: the source room's map SHA-1 (optional, as for pieces). A mesh that is lit by the room's lights (it has normals) stays lit; one with painted light keeps its look. Skinned or animated meshes can not be surfaces. |
| `outline` | the floor's corners [x, z] in order round the room (either way round), at least 3, at most 256; edges may not cross. Any shape: L, T, angled corners. |
| `floor` | `surface` for the floor (tiled on the world's grid: rectangles line up across the room), its height `y` (default 0), and a darkening towards the walls (`edge_shade` = the colour at the wall, 1 = none, default 0.75, over `edge_shade_width` units, default 8), as the game's rooms have it painted in. `grid` (default 4): the floor's and the inlays' corners are about this far apart; a big outdoor room needs a bigger one (the Safari area: 40, with `edge_shade` 1), or a surface needs more than 65535 corners. |
| `walls` | walls along every edge of the outline, outside it. `height` (default 20; the game's small houses: 20), `front_height` for walls on the camera's side (their inside faces north; default = `height`), `thickness` (default 2). The inside face is made of `bands` from the floor up (`to` = where each band ends; texture v runs down the picture, so a band's picture stands upright), `top` covers the top of the wall and the sides of door openings, `outside` the outer face. Corners are mitred. `ends`: what the faces across a wall's thickness show (the sides of a door opening, where a tall wall meets a lower one): not given = the `top` surface laid along the height (as before), `"bands"` = the inner face's bands at their own heights (the opening looks cut through the wall), or a surface's name. |
| `doors` | an opening in a wall: `at` = a point on an edge of the outline (within 1.5), `width`. `exit: n` moves the base room's n-th exit plane (the n-th collision record that has door planes, counted from 0) into the opening, facing into the room: walking through it leaves the room the way the base room's door does. `step`: a strip of ground that deep outside the opening (the hero must be able to step past the plane), drawn with `step_surface` when given. Without an `exit` the base room's exit planes stay where they were. With an `exit`, `"to"` says where walking out leads instead of the base room's neighbour: a room's name (a room the same mod adds, or a room of the disc by its archive name) at entrance `"entrance"` (default 0), or `"world_map"` (the map of Orre, as the edge of a town). Only this room's copies of the exit rows change; the log says which rows (`the door 0 leads to ...`). |
| `ground` | extra walkable areas [x0, z0, x1, z1] without walls round them, drawn with `surface` when given. `"circle": [x, z, radius]` instead of `area` makes a round one. `"y"`: the area's own height (a lower level, such as a stairwell's bottom; default the floor's); inlays take it too. |
| `keep_models` | base models that stay drawn, by number: `[2]`. An animated model of the base room (a lift, a door that the room's door rows name) then keeps working with the game's own door and lift commands (`Floor.eventCtrlDoor`, `Floor.eventCtrlElevator`, `Hero.scriptHeroCtrlElevator`, with the new room's copies of the base room's door rows); place it with `move` on its joint 0. For example `D4_tower_1F_1` model 2 is Realgam Tower's glass lift. Its collision is not kept (the base room's ground and walls are taken out as always). |
| `extra_walls` | free-standing walls drawn like the outline's walls (a stairwell, a partition, a wall that goes below the floor): `{ "line": [x0, z0, x1, z1], "height": 50, "y": -20, "thickness": 3, "bands": [...], "top": ..., "outside": ..., "ends": ..., "flip": false, "collide": true }`. The inner face looks to the side `walls.add`'s normal (dz, -dx) points to (walking from the first point to the second, the left side in the top view; `flip` swaps it); the thickness lies behind it. `y` = the wall's bottom (default the floor's height), `height` from there; `bands` (their `to` measured from the wall's own bottom), `thickness`, `top`, `outside` and `ends` default to the `walls` block's. With `collide` (default) it stops the hero on the inner face's side. |
| `inlays` | patches of another surface laid on the floor: a rug, the markings of a court, a stone floor set into a wooden one. `{ "area": [x0, z0, x1, z1], "surface": ... }` or `{ "circle": [x, z, radius], "surface": ... }`. Drawn just above the floor (a later inlay a little above an earlier one, so a border can lie under a smaller inlay); no collision of their own (the floor holds the hero). |

What the collision gets: the floor outline, door steps and `ground` areas as ground triangles; every wall piece as a wall that stops the hero on
the room's side (the inside), plus the sides of the door openings; all of it in one new collision record (so 64 records still hold). The base
room's ground, walls, event ("check") and sun triangles are taken out; its exit planes stay (or move to a door). Furniture `pieces` with
`"collide": "box"` add their boxes to the same record.

Sizes: copying a surface's material brings its picture (an atlas of the Agate houses is 0.5 MB); more surfaces and pieces from the same room
share it. The Reading Room example is 1.96 MB in all (the limit is the largest room of the game, 5 MB).

**Battle stages.** The backdrop a battle shows is itself a floor: a battle row (`fight_encount_data`, `battles`) names a
`fight_floor_data` row, whose `floorDataId` is the floor drawn behind the Pokémon (the disc's `..._bf` archives, such as
`D4_tower_1F_1_bf` for Realgam Tower's lobby). A recipe can be made for a new floor that copies such a stage: these archives have a map but
no collision, so the recipe makes the map only (walls, boxes, doors and exits are left out, and the log says so). See the Battle Tower
example (`tools/story/examples/battle_tower`).

To find surfaces: `xd_room_parts <disc> surfaces <room> --json f.json` lists every mesh of a room with the rectangle of the picture it uses,
the units it covers, its colour, and whether it is lit or has painted light. The pictures themselves are the game's: look at them in the game
(a room made with the surface) or with your own tools on your own disc; they are never put in a mod.

## Patches: many copies of one piece (`"patches"`)

A field of tall grass, a wood, a bed of rocks: `"patches"` puts many copies of ONE piece of a room of the disc over an area. All the copies of a patch are one new model of the room (a room holds at most 64 models), and they share the piece's meshes and pictures, so a copy costs only one joint (64 bytes): 60 ferns cost about 4 KB after the first.

```json
"patches": [
  { "from": "esaba_B", "model": 2, "joint": 2, "area": [-70, 45, 70, 105], "spacing": 11, "jitter": 0.4, "scale": 1.2, "seed": 1 }
]
```

| Field | Meaning |
|---|---|
| `from`, `model`, `joint`, `hash` | the piece, as for `pieces` |
| `area` `[x0, z0, x1, z1]`, `circle` `[x, z, r]`, `outline` `[[x, z], ...]`, `at` `[[x, z], ...]` or `[x, z, turn]` | where the copies stand: exactly one of these. A grid `spacing` apart inside the area, circle or outline (even-odd rule), or exactly the places in `at` |
| `spacing` | distance between grid places (default 8) |
| `jitter` | how far each copy is moved off its grid place, as a fraction of `spacing` (default 0.35) |
| `y` | height of the copies' bottoms (default 0) |
| `scale`, `scale_jitter` | size (1 = the piece's own) and a random size change up to this fraction (default 0). Keep the copies of ALL patches of a room to a few hundred: with about 1300 (the first Safari area) the game drew none of the fern patches at all; about 650 work |
| `turn` | degrees, or `"random"` (the default: each copy turned its own way) |
| `seed`, `max` | the same seed gives the same copies on every PC; at most `max` copies (default 600) |

Patches have no collision (the hero walks through them): a field of grass, not a wall. A piece of the game can also be made bigger or smaller with `"scale"` in `pieces`.

## Your own models (`"gltf"` pieces)

A piece can be a model you made yourself, in any program that writes glTF 2.0 (Blender, ...). **Nothing of the game is in it**, and nothing
of it is kept after the room is built: the game makes the room's map from the player's disc and your file when it starts.

What is read: one **.glb** (or a .gltf with its data inside as `data:` addresses), meshes of **triangle lists** (not strips or fans), the node
transforms, `POSITION`, `TEXCOORD_0`, `COLOR_0` (optional), indices of any size, and per material the **base colour factor** and **base colour
texture**. The pictures must be **PNG** (8 bits per colour: grey, RGB, palette, with or without alpha; not interlaced), inside the .glb. What is **not**
read yet (said in words when a file needs it): other picture types, a second set of texture coordinates, normals (the model is lit by its vertex
colours only: its colour is the base colour times `COLOR_0`; the room's lights do not shade it), animations (but see "Moving water" below: a picture can slide), skins, morph targets, transparency
(the alpha of the colour is ignored; a picture's alpha is kept in the picture but the model is drawn opaque), extensions (a file that *requires*
one, such as compressed meshes, is refused).

How it is written into the room: one joint at `at`, one mesh per material, vertex colours, the picture as a texture (RGB565, or RGB5A3 when
it has see-through pixels; sizes are made a multiple of 4, at most 1024 x 1024; `repeat` wrapping only when the size is a power of 2).
The model has the room's own render settings: **no lighting from the room's lights**. About 2 MB of room size are used by a 512 x 512 picture.
Limits: 65,535 vertices per material.

**Units and directions** are the room's (see above): your numbers times `scale` are the game's units; x east, y up, z south. `at` is where
the model's **own origin** stands (not its bottom centre as with a piece of the game: your model decides where its origin is). `turn` turns the model about y
(degrees, as everywhere in the recipe).

**Which faces are drawn.** glTF's front faces are counter-clockwise seen from outside; the game's are clockwise. The importer turns every triangle
round, so you write the model the way every glTF tool does and the outside is what you see. With `"doubleSided": true` on the material both sides
are drawn.

### Moving water (`"scroll"`, needs 0.9.13)

A picture of your own model can **slide for ever**: a creek that flows, a conveyor, a waterfall, while everything else in the room stands still.
Say it in the recipe, on the piece, by the **name of the material** in your .glb (in Blender: the material's name):

```json
{ "gltf": "parts/creek.glb", "at": [0, 0.3, -14], "scroll": { "water": [0, 0.5] } }
```

- `[u, v]` = how many **picture widths a second** the picture slides: `u` along the picture's u (left to right in the picture), `v` along its v (top to
  bottom). `[0, 0.5]` = half a picture every second along v. The picture moves the way the numbers say: a positive `v` moves it towards bigger v on the
  model. Use a minus sign for the other way. Up to 8 a second; `[0, 0]` is refused (leave the material out).
- Only the materials named in `scroll` move. The other materials of the piece, the other pieces and the room stand still.
- The material must have a **picture** (base colour texture). The picture must be **a power of two wide and high** (16, 32, 64, 128, 256, 512): the game
  can only repeat such pictures, and a sliding picture is set to repeat by the builder, whatever the model file says. For another size the builder writes a
  plain warning ("... can not repeat ...") and the picture smears at its edge instead of flowing. Draw the picture so that its left and right edges, and its
  top and bottom edges, fit together, or the loop shows a seam.
- The slide loops for ever, so the builder picks a loop length (1 to 120 seconds) in which the picture moves a **whole number of picture widths**: no jump
  where the loop starts again. A speed such as 0.5 or 0.25 or 0.3 is exact; a speed like 0.37 is moved to the nearest speed that loops cleanly and the report
  says which (`warning: "scroll" u of "water" is 0.37 a second; ... it flows at 0.375 a second`).
- The speed is the same at 30 and 60 pictures a second (the in-between pictures only draw the slide in smaller steps), on any PC.
- Without `scroll` nothing changes: a room is built byte for byte as before. Only your own models can slide: a piece of the game moves as the game made it
  (animated pieces of the game are still not copied animated).
- The build report says it: `the material "water" flows: 0 across, 0.5 along, a second (the loop lasts 2 seconds)`.
- For a program: the model set gets a material animation (HSD: matanim joint, texture animation of texture 0, tracks "translate u" and "translate v", one loop
  of `30 x seconds` frames); the game starts it by itself when it opens the room's model (rate 0.5, looping). The example is
  `tools/examples/room_scroll` (`make_example.py --out <folder>` draws its own pictures).

### Collision of your own model (`"collide": "mesh"`)

- `"none"`: no collision (the hero walks through it). `"box"`: a box round the model's bounds (like a piece of the game). `"mesh"`: the model's
  own triangles:
  - **walls**: every triangle whose normal does not point up by more than `0.5` (its y part): vertical faces, steep slopes, overhangs and undersides. They
    are put into the room's wall list ("hit") with the triangle's **outward normal** (from its counter-clockwise order). A wall **blocks from one side only,
    the side its normal points to** (the outside of a closed model). Edges are tested for the hero's ball when they stand free or meet a neighbour at
    a convex angle (a table's corners stop the hero round, a flat wall's inner seam is not tested twice).
  - **ground**: every triangle whose normal points up by more than 0.5 (slopes up to 60 degrees): put into the ground list ("walk"). The hero's feet
    follow the height of the ground triangle under them, so a **ramp or a stair of ground triangles can be walked up** and a platform stood on. A place
    can have several ground heights (up to 8): the hero follows the one nearest his feet.
  - Triangles with no area are left out (the report says how many).
- Make closed models whose side walls reach the floor: the ground list is not a wall, so the hero walks off a ramp's side edge unless the model has a wall there.
- The collision comes with the room's own collision record (the walls record that has most triangles), so it counts in the 64 records / size limits as before.

## Effects (`"effects"`)

The game's maps start their steam, smoke, sparks and water spray from **particle joints**: joints of the map that hold, instead of a mesh, a list of
effect numbers. When the game first draws such a joint it starts that effect of the room's **particle file** (a file inside the room's archive)
and the effect stays at the joint. `"effects"` does the same for a room of a mod:

```json
"effects": [
  { "bank": "M2_out", "id": 0, "at": [-42, 0.5, -30] },
  { "bank": "M2_out", "id": 0, "at": [-35, 0.5, -27] }
]
```

- `bank` names a room of the disc (its archive) and `id` an effect of its particle file. `xd_room_parts <disc> effects [room]` lists every room's
  particle files, their effects (number, and whether it **runs for ever** or stops by itself) and where the room's own map starts them:

  ```
  xd_room_parts <disc> effects D2_magma_1
  D2_magma_1
    file "battle_yama_ptl" (13600 bytes): 8 effect(s)
      id 0: runs for ever (each particle lives 500 frames)
      ...
    the map starts id 2, 3 at model 1 joint 3, about (-166.4, -26.9, -121.5) (turns of the joints above not counted)
  ```

- What some of them look like (seen in the port on the USA disc): `M2_out` id 0: a white steam puff rising from the ground (good steam over
  hot ground or lava); `D2_magma_1` ids 0-7 (Mt. Battle's lava): thick dark smoke with orange embers, blown sideways; `D2_crater_colo` 0-3: a big
  dark smoke column with embers; `S2_hallway_1` (`file` `roomsmoke_03`) 0: a dark smoke puff; `M1_out` (Phenac's fountains) 0-7: white water spray;
  `D1_labo_B2` (the Cipher Lab) 0, 1, 4, 8: faint glitter. A room's map shows where the game itself uses each (the `effects` listing).
- `at` is where the effect starts, in the room's coordinates; `turn` turns it about y (some effects blow one way). Several entries at nearly the
  same place make a thicker plume.
- `loop`: every effect the game's maps place runs for ever, and so must the recipe's (`true`, the default): an effect that stops by itself
  (an explosion) is refused unless `"loop": false`, and then it plays **once**, when the room is entered (it is not started again).
- **One particle file per room.** The game links one particle file to a room's models, so all effects of a recipe name the same `bank` (and
  `file`). The room's archive gets that file as a new entry. When the **base room has a particle file of its own** (the Pre Gym's basement
  garden, Phenac, Mt. Battle...): effects of that same file just use it; effects of another file **replace** it, and the base map's own effect
  joints are emptied (they would start the wrong effects), so the base room's own effects are gone in that room. (The few rooms that start
  effects from an animation instead, explosions in event rooms, are not good bases for effects of another file: their animation would start
  effects of the new file.)
- The joints are added at the end of the joint list of a model of the map that the game draws (the widest one whose root is not turned,
  scaled or animated: the report names it), so the numbers of the existing joints do not change. An effect starts when that model is first
  drawn, as the game's own effects do.
- **Draw-only.** Effects have no collision and change nothing the game decides. Particles draw random numbers; in a mod room with effects
  (no battle running) the game's particles, idle animations and camera wobble take theirs from a stream of their own, so how many particles
  a room makes never moves the random numbers of the game's logic. In every room of the disc, and in rooms without effects, nothing changes.
- Size: the particle file counts in the room's size (most are 5 to 30 KB).

## Piece previews (for an editor)

`tools/rooms/piece_previews.py` makes one PNG per piece of the player's disc, so an editor can show what a piece looks like before it is placed:

```
python -I tools/rooms/piece_previews.py --disc <iso> --exe <xd.exe> --room-build <xd_room_build.exe> --out <folder> M1_pc_1F:0:66 M1_pc_1F:0:19 ...
```

For each `ROOM:MODEL:JOINT` it builds a tiny mod whose one new room (a copy of a small house with its own furniture hidden) holds only that piece, starts the game
off screen and muted (own card, settings and cache folders), and takes a picture with the photo mode (free camera, no menus), pulled back by the
piece's size; the hero stands in front of the piece (a size to compare with), and the small house's own people may show at the edges. The result is `<folder>/<ROOM>_m<MODEL>_j<JOINT>.png` and `previews.json` (`{ "format": "xd-room-previews", "version": 1, "pieces": [ { "from", "model", "joint", "png", "size": [x, y, z] } ] }`,
sizes in game units; a piece that could not be placed has a `problem` instead of a `png`). One run of the game per piece (a few minutes each). The pictures
are the game's art made from the player's own disc: they stay on the player's PC (never commit or publish them).

## Limits and what is checked (the same checks run in the game and in the tools)

- The room's map is checked as the game loads one (container sizes, every pointer inside the data, joint trees without loops, display lists
  and pictures inside the data, a camera and a light present). The collision is checked as the game reads one (at most **64 records**, every pointer,
  grid and triangle number inside the file, no NaN). A recipe that fails is refused **whole**: the room stays a plain copy of its base and the log says why.
- The same checks refuse a broken `#N.bin` map or collision entry of any mod.
- A room may not be bigger than the **largest floor archive of the USA disc** (5,059,483 bytes unpacked, S1_shop_1F): the game's memory. (A
  placeholder rule, not final.) The base room counts as the USA disc has it, also with a language pack (whose European rooms carry the texts of
  five languages: the German D7_out is 58,165 bytes bigger): a room that fits in English fits in every language (0.9.1). `xd_room_build` prints the
  room's size by the rule and its margin ("size rule: ... margin ...").
- A mod with a room is a new-playthrough mod (it adds table rows the save has to agree with).

## The tools (the same code the game uses)

```
xd_room_parts <disc> check [room]          every map and collision of the disc checked (every original passes)
xd_room_parts <disc> list [--json f]       the catalogue: every floor, sizes, models, joints, textures, lights, collision records, map SHA-1
xd_room_parts <disc> parts <room> [--json f]   one room's models and joints (number, parent, place, meshes, size)
xd_room_parts <disc> effects [room]        every room's particle files, their effects, and where the room's own map starts them
xd_room_build <disc> room.json [--base <room>] [--out <folder>] [--json f]
                                           the recipe checked and built; --out writes topview.png (the collision from above) and, because
                                           they hold the game's data, map.bin / collision.bin (keep under build\)
```

The library behind them is `engine/rooms` (C++: `room_recipe.h`, `room_hsd.h`, `room_ccd.h`, `room_preview.h`) and, for the game's side,
`games/xd/src/data/xd_room_lib.h`. A program that is not C++ calls `xd_room_build --json`.

## A C interface for editors

`engine/rooms/include/room_c_api.h` (`xdr_*` functions, version `XDR_API_VERSION`) is the same library as plain C, for a program in any language. It
works on byte buffers **you** give it (the player's own disc data, read by your program) and holds no game data itself:

- `xdr_recipe_check(json)`: reads a recipe, answers `{"ok", "problems"}`.
- `xdr_map_parts(map, size, &error)`: a room's models and joints as JSON (number, parent, place, meshes, size): the **piece catalogue**.
- `xdr_build(recipe, base_map, base_collision, source_map_callback, ...)`: the recipe applied; gives the new map, the new collision and a JSON report. `source_map_callback` hands over another room's map by archive name (for `pieces`).
- `xdr_collision_png(collision, size, pixels, &png_size)`: the top view of a collision file.
- `xdr_free`, `xdr_result_free`: free what the library returned.

`xdr_build` does not take particle files yet: a recipe with `effects` is built with `xd_room_build` (or by the game).

An editor shows the catalogue (`xd_room_parts <disc> parts <room> --json`, or `xdr_map_parts`), lets the author place pieces, writes `room.json`
(and the mod's `objects/<name>.json`), and may call `xdr_build` for a check and a top view before the game ever runs it.

## A place on the world map

`"world_map"` (in the recipe of a room the mod adds) puts a new place on the world map, the map of Orre the player opens by walking out of a
town. Choosing it takes the hero to the room's **entrance 0**; walking out of the room through a door with `"to": "world_map"` opens the map
with the cursor on the new place. Without the mod the map is the game's own (18 places).

```json
"world_map": { "like": "D2_out", "name": "BATTLE TOWER", "text": "A tower where Trainers test their
skill, battle after battle.", "offset": [-18, -7, 2],
  "marker": { "model": "marker/tower.glb" } }
```

| Field | What it does |
|---|---|
| `like` | the room (archive name) of a place the map already has; the new place copies its marker, camera, picture and travel scene. `D2_out` = Mt. Battle, `D4_out_2` = Realgam Tower, `M2_out` = Phenac City... |
| `name` | the place's name (kept with the place; the dev menu's Places tab shows it next to the room). |
| `text` | the line in the map's info box when the cursor is on the place. `\n` starts a new line (the box holds about 30 letters a line, 3 lines). |
| `offset` | where the marker sits, in the map's units from the `like` place's marker (x = east, z = south; y = height). The game's log lists every place's marker position (`[world map] place N: floor F, marker at (x y z)`) the first time the map opens with a mod place. |
| `picture` | `"like"` (default: the `like` place's picture), `"none"` (the map's picture for a place not visited yet), or a picture of **this room** drawn on the player's PC: `{ "camera": { "eye": [x, y, z], "at": [x, y, z], "fov": 50 } }` (room coordinates: where the camera stands, the point it looks at, its field of view in degrees). See below. |
| `marker` | the place's own marker: `{ "model": "marker/tower.glb" }` (your own model, below) or `{ "like": "D4_out_2", "scale": 1.2, "color": [120, 190, 255] }`. `like` = the place whose marker is used (default: the `like` place's), `scale` = its size (0.1 to 5), `color` = a tint in red, green, blue (255, 255, 255 = its own colours). `model` = a glTF file (`.glb`, or `.gltf` with its data inside) in the room's folder (a path below it, as `parts/`): it replaces the building of the `like` marker. |
| `flag` | a game flag that must be set for the place to show (default 0 = always there), or `"@name"`: a story flag your mod adds (`data/*.json` `"add": { "flags": { "name": {} } }`), with `"bits": 2` (the map writes 2 = "visited" into a place's flag when it is chosen), which your script sets with `set_flag("name", 1)` when the place should appear (the Safari Zone opens with Agate Village, the Battle Tower after the story). |

**The marker.** Give a new place a marker of its own so it does not look like a second copy of its neighbour. Best: **your own model**
(`"model"`). Every marker of the game is a round base with a building on it and a small pin, and the map moves them itself (they rise
when the map opens, bob, grow while the cursor is on them). With `"model"` the game keeps the `like` marker's base, pin and all those
motions and puts your model where its building was, so it moves exactly like the game's own. Make the model about 10 units wide and 10 to
25 high, standing on y = 4.2 (the top of the base; y = 0 is the ground), its front facing south (+z: the map's camera looks from the south,
from above). Its colours are drawn as they are (vertex colours and the material's colour, or a PNG picture inside the file; no lights), so
paint the shading in: the example (`tools/story/examples/battle_tower/make_marker.py`) shades each face by a fixed light. Without a model:
another place's marker, scaled and tinted (e.g. Realgam Tower's tower, `D4_out_2`, tinted blue). The map's view stays still while the cursor moves (it only flies to a place when it is
picked), so put the marker where both of the game's views see it: early in the game the map looks at the west of Orre (the Pokemon HQ
Lab is at x -54, z -90 and sits left of the middle; Mt. Battle, x 18 z -72, is at the right edge), later at the whole region. The cursor
moves between places by where they are on the screen (8 directions, places less than 700 screen units apart), so a place near others
is reached from them with the stick. With `XD_WORLDMAP_LOG=1` the log lists, each time the cursor moves, where every place lands on the
screen (640 x 480) under the map's camera.

**The picture.** With `"picture": { "camera": ... }` the info box shows a picture of the room itself. Nothing is shipped with the mod: the
first time the hero is in the room (any visit, e.g. by choosing the place on the map), the game draws the room's map (floor, walls,
furniture; not the people) once more from that camera into a picture, keeps it in the player's data folder
(`mod_pictures/<mod>_<floor>_<checksum>.png`) and shows it on the map from then on. Until then the map shows its picture for a place not
visited yet, as it does for the game's own places. A changed room (a new version of the mod) gets a new checksum, so its picture is drawn
again on the next visit. The picture needs the graphics card's read-back: with anti-aliasing (MSAA) on there is none, and the map keeps the
empty picture (the log says so). Test switch: `XD_WORLDMAP_PICTURE=0` never draws one.

The cursor moves to the new place with the stick like to any other (the nearest place in that direction). At most 12 places from mods.
How it works (for the curious): the map's place table is copied with the mods' places after the game's 18 (whose numbers stay), each new
marker is a second copy of a place's marker model (the game's own scale and colour calls; with `"model"`: the model is made into a small
archive of its own when the mods load, and each time the map opens the `like` marker's joint description is copied with your meshes on
its building joint, so its animations still fit), the info line comes from the mod (the game's info
table has slots for 18 places only), and the room's picture becomes a texture put into the `like` place's picture sprite for that one draw.
games/xd/src/worldmap_places.cpp.
