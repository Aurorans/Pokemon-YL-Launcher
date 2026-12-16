# Building from the disc: make scripts (DRAFT, 0.9.0)

A mod may not ship game data (it can't contain the disc's files) and **may not contain programs** (the port's rule: no programs
in mods, ever; the launcher and the game refuse a zip or a mod folder with one). A mod that needs pieces built from the player's own disc
(rooms made from a house's script, heroes made from another game's models...) brings a **make script** instead: a small Luau file that
runs in the same sandbox as the battle scripts (engine/script, [luau.md](luau.md)), plus building powers that only exist while a make step
runs. The port's own program `mod_make_script` (shipped with the port, next to `xd`) runs it.

The sandbox is the battle scripts' one: no `io`, `os`, `require`, `load`, `pcall`, clock or random numbers; a work budget (steps, not
seconds: the same on every PC), a memory cap, and any error stops the step with a message. A make script can also only touch what the
tools below allow.

## In mod.json

```json
"make": {
  "label": "Make the Battle Tower",
  "provides": "Battle Tower: its rooms",
  "how": "...", "done": "...",
  "script": "make/make.luau",
  "make_api": 1,
  "needs_game_disc": true, "needs_plain_game_disc": true, "required": true
}
```

- `script`: the path of the `.luau` file inside the mod (at most 256 KB). The port's program is implied (`mod_make_script`); naming a `program`
  next to a `script` is an error, and so is `"from": "mod"` (a program inside the mod).
- `make_api`: the make interface the script is written for (this port: 5; a script that uses only interface 1 or 2 says 1 or 2). A script that needs a newer one stops with "update the port".
  A script can also say `need_make_api(n)` itself.
- The other fields are the usual make step's (mods.h): the labels, `disc` for a step that reads another disc, `needs_game_disc`,
  `needs_plain_game_disc`, `required` (the game runs the step itself at start-up when the mod is on and its `made/` folder is missing).
- Arguments default to `--disc {game_disc} --out {out}`. A step with a `disc` block (another disc the player sets up) names it:
  `["--disc", "{game_disc}", "--disc2", "colosseum={disc}", "--out", "{out}"]` (`--disc2 <name>=<image>`, more than one allowed; the name is the mod's own).
  The mod's folder is the folder that holds `made/`. `--xd-exe <file>` names the game program for `render.pictures` (default: next to `mod_make_script`).

## Where it runs

At the same moments as every make step: the launcher after a mod is added, updated or switched on (the Mods page shows "Installing ..." with
the step's progress row), and the game at start-up for a `required` step. Result: the mod's `made/` folder, read on top of the mod's own
files. It is built as `made.tmp` and put in place when the script ends well; on any failure the old `made/` stays and nothing half-made is left.
`made/mod.json` is written by the port (id, name, the **mod's** version, `count`/`unit` from `result_info`): a mod is "out of date" when it was
made by an older version of the mod, so a changed script means a new mod version.

## Determinism

The same disc + the same script = the same bytes. There is no clock, no random, no file date, and list results (`disc.list`, `mod.list`) come
sorted. Do not depend on the order of `pairs()` over a table with text keys: use arrays.

## The API (make interface 1; the second part is make interface 2)

Whole numbers are Luau numbers; "bytes" are Luau strings (they may hold any byte, `\0` too). Entry and archive numbers start at 0 as in
the game's archives. An error in any call stops the step.

| call | what |
|---|---|
| `disc.id()` | the disc's game ID ("GXXE01") |
| `disc.dol_sha1()` | main.dol's SHA-1 (lower case hex): tells the plain game from a changed copy |
| `disc.list(prefix?)` | the disc's file names (case-insensitive prefix), sorted, at most 20000 |
| `disc.read(name)` | the file's bytes or `nil`. Only the disc's own files; at most 128 MB |
| `mod.read(path)` / `mod.list(folder)` | the mod's own files (relative paths, inside the mod's folder only); `nil` when absent |
| `out.write(path, bytes)` | writes `made/<path>`. **The only way to write.** Relative path, `/` separators, no `..`, no drive letters or `\ : * ? " < > \|`, no device names (`nul`, `con`...), no trailing dot or space. At most 64 MB a file, 256 MB and 5000 files in all |
| `fsys.open(bytes)` -> `archive` | opens an FSYS archive (at most 16 open) |
| `fsys.count(archive)`, `fsys.entry(archive, k)` -> `{id, type, size, name}` or `nil`, `fsys.find(archive, name)` -> number or -1, `fsys.extract(archive, k)` -> unpacked bytes | |
| `tiga.edit(script, plan, textBase?)` -> bytes | the generic room-script editor (below) |
| `tiga.plan_texts(plan)` -> list | the words of a plan's `text` lines |
| `msgbank.add(bank, firstKey, texts)` -> bytes | a message bank with `texts` added, numbered `firstKey`... (above the bank's own keys) |
| `be32(bytes, offset)`, `put_be32(n)` | big-endian 32-bit helpers |
| `progress(done, total, label)` | the progress row of the launcher ("progress d t label" on the program's output) |
| `result_info{count=, unit=, units=, description=}` | what `made/mod.json` says |
| `fail(message)` / `fail_disc(message)` | stop with a message; `fail_disc` = "this is the wrong disc" (exit code 2) |
| `log(...)` | a log line (at most 2000) |
| `MAKE_API` | the interface number |

### Make interface 2: more discs, disc entries, model and picture tools, a work budget

A script that uses these says `need_make_api(2)` (and the mod.json `"make_api": 2`). Old scripts run as before.

| call | what |
|---|---|
| `disc.extra(name)` -> `{id, dol_sha1, list, read, entries, extract}` | another disc by the name the program was given (`--disc2 name=image`), read only. Without it the run stops with "wrong disc: this mod needs a disc image called ..." (exit 2). `disc.has_extra(name)` asks first |
| `disc.entries(file)` -> list of `{index, id, type, size, name, full}` | the entries of an archive (FSYS) file of the disc, without its bytes (`nil`: no such file or not an archive); also on `disc.extra(..)` |
| `disc.extract(file, index)` -> bytes | one entry, unpacked: reading a whole archive into the script is not needed |
| `model.retarget{body, body_name, donor, donor_key, attach, attach_from?, rest_from?, rest_key?, scale, jobs?}` -> `{model, jobs}` | a body model (HSD archive bytes) wearing the motions of the donor model; `attach` = `"none"`, `"full"` or `"arm"` (the donor's attachment pieces refitted, from `attach_from` or the donor); `scale` as text (`"1.0"`); `jobs` = battle models (`{pkx, key, attach, hold_arms}`) made from the same body. `body_name` / `donor_key` pick the rig tables the port knows (the games' joint numbers). `rest_from` + `rest_key`: for a donor that is not bound in a T pose (its own rest pose is already standing, so its motions would turn nothing and the body would stay in a T pose), another model of the same family that is bound in a T pose and its rig key: the donor's motions are then measured from that T pose |
| `model.battle_from_own(own, donor, extra, places)` / `model.battle_aura(own, donor)` / `model.part_map(body, body_name, donor, donor_key)` | the battle-model and joint-map pieces of the same builder (`places` = a flat list: donor joint, own joint, ...) |
| `picture.fit(head, width, height, cut_thousandths?)`, `picture.frames(original, {a, b, c})`, `picture.png(pic)`, `picture.size(pic)` -> `{width, height}` | a "picture" is bytes (`FAC1`, width, height, RGBA: what `render.pictures` and `texture.find` give). `fit` cuts a head render like the game's 2D character pictures; `frames` fills the three frames of a framed texture; `png` gives PNG bytes (`nil` for an empty picture) |
| `texture.find(archive_name, archive_bytes, stem, width, height)` -> picture or `nil` | a texture of an archive, decoded (named as the HD texture packs name them) |
| `render.pictures{choices = {id = value}, items = {{spec, name}...}, size}` -> `{ok = true, pictures = {name = picture}}` or `{ok = false, why}` | the game draws pictures of its own models with the mod's pieces made so far and the given choices switched on (`spec` is a picture item as the game's hidden picture mode knows it, e.g. a trainer's head from an angle). **Not a program started by the script:** `mod_make_script` runs the port's own game program once, in a scratch folder of its own (own settings, card, caches; muted; off screen), and hands the pictures back. A failed run is a result (`ok = false`), so the script can go on without the pictures. Where the port has no game program to run (Android) it says so the same way. The game's drawing is the graphics card's work: two runs can differ by single pixels on edges |

The model, picture and disc tools are **deterministic** (the same bytes give the same bytes on every system: the maths is the port's own, correctly
rounded). `render.pictures` is the one tool that depends on the graphics card.

**Native work budget.** The tools above do their work in the port's own code, which the step counter does not see. Every call is charged to a
budget of native work (about one unit per byte the call handles; a model call charges eight): 3 GB in all, counted the same on every PC, so a
script that asks for endless work is stopped with "used more native work than a make script may". A time limit of 25 minutes for the whole run is
a backstop (nothing the script makes depends on it). A normal run (More Player Models: four heroes, about 90 seconds) uses a small part of both.

### Make interface 4: `model.graft_hair`

`need_make_api(4)`, mod.json `"make_api": 4`. `model.graft_hair{...}` adds a donor model's hair as an optional piece to a person's or trainer's model: see [model-looks.md](model-looks.md).

### The plan language of `tiga.edit`

A plan holds no game data: the instructions to put into a room's script and the new words. First line `plan 1`; then `text <name> <words>`,
`person <name>` (a person the room gets), and sections `reach` (right after the script's `preprocess` start), `funcs` (new functions,
appended), `hero_loop` (before the closing `pop 1`, `jmp` of `hero_main`), `hero_head` (after `hero_main`'s `reserve 1`), ended by `end`.
Instruction lines: `func <name>`, `<label>:`, `push.int <n|@text name>`, `push.float <bits>`, `push.str <text>`, `load|loadref <scope> <n|P+k>`,
`method <class> <method>`, `pop n`, `reserve n`, `cleartop n`, `return`, `expr <op>`, `jz|jmp <label>`, `call <function>`, `floor <room name>`.
The Battle Tower's plans (`tools/story/examples/battle_tower.py write_plan`, `plan_ops`) are the worked example. A script that is not
what the plan expects (another game's disc, a changed one) answers "wrong disc".

### Make interface 5: listing the textures of an archive

`need_make_api(5)`, mod.json `"make_api": 5`. `texture.list(archive_name, archive_bytes)` -> a list of `{stem, member, width, height}`, one per texture of
that archive in its order (at most 4000): the names `texture.find` wants, for a script that does not know the hash in a stem. It is the same on every
system (Android too: it needs no game program, unlike `render.pictures`).

**Pictures for a minigame.** A script can write pictures into `made/minigame/`, where the minigame screen finds them ([minigames.md](minigames.md)).
XD's Pokemon faces (the small pictures of the party, PC and summary screens) live in `poke_face.fsys`, one entry per face (`face001` ...;
which face a Pokemon uses comes from the game's own table, `poke_face`; a face is one stacked texture, the normal colours on top and the
shiny ones below):

```lua
need_make_api(5)
local bytes = disc.read("poke_face.fsys")
local first = texture.list("poke_face.fsys", bytes)[150]   -- face149: most are 42 x 84 (face001 and face002 are bigger)
local pic = texture.find("poke_face.fsys", bytes, first.stem, first.width, first.height)
local size = picture.size(pic)
-- the top half only (a picture is "FAC1", width, height as 32-bit little endian numbers, then RGBA rows)
local half = size.height // 2
local le = function(n) return string.char(n % 256, n // 256 % 256, 0, 0) end
out.write("minigame/face.png", picture.png("FAC1" .. le(size.width) .. le(half) .. string.sub(pic, 13, 12 + size.width * half * 4)))
```

### Make interface 3: replacing whole functions

A plan may hold a `replace` section (`need_make_api(3)`, mod.json `"make_api": 3`): whole functions, each starting with `func NAME`, put in
the place of the script's own function of that name (callers of the old one go to the new one; a function the script lacks is added at its
end). Calls by name inside the plan reach the new function of that name first, else the script's own. Two more instruction lines: `store SCOPE INDEX`
and `jnz LABEL` (`plan_ops` in `tools/story/examples/plan_common.py` writes both). A plan with a `replace` needs no `preprocess` start (unless it
also has a `reach`, which is not allowed together with `replace`). A jump into a function the plan replaces, from outside it, stops the make with "wrong disc".
Interface 1 and 2 plans work as before. A battle-run example mod's rooms use it (its make script, plans written by `tools/story/examples/battle_run.py --static`): the same bytes as the story tool's whole rooms, 11 of 11.

## Example: the Battle Tower (`tools/mods/battle-tower/make/make.luau`)

Reads the disc's script and message bank of one house, then for each of three rooms: `tiga.edit` with the mod's plan, `msgbank.add` with the plan's
words, `out.write`. About 40 lines. It makes the same bytes the old maker program made (proof: `battle_tower/compare_make.py`, 20 of 20 files).

## Limits and what a check does

`modcheck` compiles every `make/*.luau`, refuses one over 256 KB, reports the permission "Builds pieces ... from your own game disc with a safe
script", and refuses a mod whose `make.script` is not in the mod. A zip containing a program (by name or by content) is refused with
"mods can't contain programs; mods build their pieces with safe scripts".

Tests: `make_script_test` (writes outside `made/`, reads outside the mod or the disc, huge outputs, endless loops, memory, wrong disc, versions),
`mod_layout_test` (the manifest), `modcheck_test`. `make_script_test` also covers the second disc, the work budget and time limit, the picture and render tools
(a made-up program for `render.pictures`) and the model tools refusing garbage.

## Example: More Player Models (`tools/mods/hero-looks/make/make.luau`)

Four heroes from two discs (XD and Colosseum): `disc.extra("colosseum")`, `disc.entries` / `disc.extract` to find the models and every archive entry that
holds the player's hero model, `model.retarget` for the bodies, the battle models and the joint maps, `render.pictures` for the heads, `picture.*` for the
faces, `out.write` for everything. It makes the same bytes as the old maker program (proof: the made folder compared file by file; the pictures differ only
where the graphics card's two runs differ). The script holds the hero tables (which body, which battle model, the texture names); the port holds only the
generic builders.
