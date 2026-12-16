# Optional model pieces (hair that comes and goes) and changed trainer teams

Two small tools for mods that change how people and trainers look and fight as the story goes on. Both leave the plain game alone when the mod is off.
Made for a mod where hairstyles spread through Orre and a Ludicolo joins trainers' teams; any mod can use them.

## 1. Model pieces: `model.graft_hair` (make step) and `model_looks` (script)

**Make step (make interface 4).** `model.graft_hair{model = bytes, donor = bytes, pkx = false, donor_mesh = 2, head = 21, height = "0.49", depth = "0.06", size = "1.04", hat = 0, replace = nil, vertices = {...}}`
returns the person's model (`pkx = true`: a trainer's or Pokemon's battle model) with the hair mesh of the donor model fitted to the head joint `head` (for a battle model leave `head` out: its own head joint is used)
and added as one more draw object that is **hidden by default**. Numbers with a point are written as text. `hat = N`: the model's body mesh holds a hat of N vertices (41 on a person, 62 in battle): it is cut out
into a piece of its own, and the hair then takes its place when it is on. `replace = k`: when the hair is on, the k-th draw object of the head's joint (counting the model's own, 0 first) is hidden instead. `replace_vertices = n`: the same, naming the draw object by its vertex count (the number of a draw object is its place in the written file, which the maker finds itself). `vertices`
(optional) = the vertex count each mesh of the model must have (the make stops with "unrecognized geometry" for another model: a changed disc). `optional = true`: a model the reader can not take apart (one stock trainer model has a mesh with indices past its data) is left as it is: the call gives `nil` and the script goes on without that model's hair. Everything else in the model (joints, animations, textures) stays.
Write the result into the mod's own folder: `out.write("fsys/<archive>/#<entry>.bin", bytes)` replaces that entry of the room's or trainer's archive for this mod only.

The mark: the added draw object is the last of its joint, and its material has the specular colour (13, 17, 29) with the alpha byte 41 (extra piece), 42 (replaces the draw object before it: a hat) or 64 + k (replaces the k-th).
A game model never has that.

**Script.** `model_looks{level = "story function", people = {{group, person, need}, ...}, trainers = {{trainer or "row name", need, first battle, last battle}, ...}}`
- `level` names a story function of the mod that answers a whole number (for example from `flag(FLAG.STORY_PROGRESS)` and the mod's own values). It is asked at most once a frame.
- `people`: the game's room group and person number of a person in a room. `trainers`: a trainer's number (or the name of a trainer row the mod adds) while he fights a battle numbered between the first and last battle.
- A script table holds at most 400 entries: call `model_looks` again for a long list (the lists add up; `level` is the last one given).
- A piece is on while the answer is at least `need`; it is off for a model that is listed nowhere, and while the mod is off.

It only decides which drawn pieces show. It uses the game's own hide bit of the draw object, set every frame before drawing, so a room that reloads never shows a wrong frame.

## 2. Changing a member of a foe's team: `on_foe_team` and `edit_foe_member`

The game builds every foe team in one place (story and field battles, the Colosseums' rounds, Battle CDs). `on_foe_team(function(battle, trainer, members, e) ... end)` is called just before each build
with the trainer's slots (`members[i] = {slot, row, species, level, shadow}`) and `e.kind` (the battle's kind), `e.fixed_action`. Inside it, `edit_foe_member{member = 2, species = SPECIES.LUDICOLO, moves = {MOVE.WATER_GUN, ...}, was = <row>}`
changes the species and moves of that slot's deck row for this one build. Level, item, nature and the rest stay, so the game's own level scaling still applies; the row is put back right after. `was` (optional) = the deck row the slot must still hold
(otherwise the edit is skipped and logged). Never applied to a Shadow slot, to the player's own side, or to a foe whose team `set_trainer_team` set.

