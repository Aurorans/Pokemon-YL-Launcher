# A minigame screen of your own (slots, roulette, cards ...)

> Early version: the format can still change. XD only (not available on Pokémon XG).

**What this page covers:** how a mod puts up a full screen of its own in the middle of the game: a slot machine, roulette, a card table. The
game stops listening to the field, the mod draws the screen and reads the buttons, and when the mod says "done" the player stands at the
same spot of the same room, and your script goes on with a number (the result). One shared screen serves every minigame, so you write only
the game itself: pictures, rules and coins.

**What you get:** pictures from your own PNG files, plain rectangles, text in the game's own font, the game's own windows, buttons read the
way the game reads them, the game's own sounds, and short sounds of your own (16-bit WAV). Everything is laid out on the game's 640 x 480
picture (4:3). On a wide window it stays 4:3 in the middle; the sides show the backdrop colour you choose.

**What it does not do:** it changes nothing in the save and nothing in the game. Coins, prizes and rules are your mod's own saved numbers
(`value_set`, `value_get`, `store_put` ... see [story-scripts.md](story-scripts.md)). A mod that never calls `minigame` has no screen at all.

The worked example is `tools/story/examples/minigame_slot/` (a one-reel slot machine, A to spin, B to leave), made into a mod by
`python -I tools/story/make_minigame_mod.py --out <folder>`: the guide of the example's side room offers a spin when you talk to her.

## How it runs, in plain words

1. A person in your room talks (or a room event happens). Their script says `lua "play_slot" 0`, as for any story function.
2. Your Luau function `play_slot` calls `minigame{ on_frame = "slot_frame", on_done = "slot_done" }` and returns.
3. The screen comes up with a short fade. The game's field stays where it is underneath; nobody can walk.
4. Once per game frame (about 60 a second) the game calls your function `slot_frame(input)`. It draws the whole picture again with the
   `mg_` functions below and reads the buttons from `input`. It calls `mg_end(result)` when the player is done.
5. The screen fades out, and your `slot_done(result)` runs (if you named one). The `lua` command of the story script **answers with the same
   number**, so the script can use it (or ignore it).
6. The player is back where they were.

The call waits, like the game's own name-entry keyboard. Because of that, `minigame` only works from a story function that a person's talk or
a room event calls, never from a hook such as `on_step`. A refused call writes a line in the log and returns `false`.

## The functions

### Starting it

```lua
minigame{ on_frame = "slot_frame", on_done = "slot_done", background = 0x101830 }
```

| Key | What it is |
|---|---|
| `on_frame` | the name of your `story_function` that draws one frame. Needed. |
| `on_done` | the name of a `story_function` called once with the result after the screen is gone (optional). Pages you ask for there are shown next, in the room. |
| `background` | colour of the backdrop, `0xRRGGBB` (default black). It fills the whole window, including the sides of a wide one. |

`minigame_result()` gives the result of the last minigame (0 before any).

### Inside `on_frame(input)`

All numbers are whole numbers. Positions are on the 640 x 480 picture (0, 0 is the top left). Colours are `0xRRGGBB`; `alpha` is 0 to 255.
Scale is a percentage (100 = normal size). The `mg_` drawing functions only work inside `on_frame`; anywhere else they are refused and log a
line. Things are drawn in the order you call them (the last on top). You draw the **whole** picture every frame.

| Function | What it does |
|---|---|
| `mg_rect(x, y, w, h [, color [, alpha]])` | a solid rectangle. |
| `mg_image("name.png", x, y [, w, h [, sx, sy, sw, sh [, alpha [, flip]]]])` | a picture of your `minigame/` folder, stretched to `w` x `h` (left out or 0: its own size). `sx, sy, sw, sh` pick a piece of a sheet. `flip` = 1 mirrors it left to right. Returns `false` when the file is missing. |
| `mg_image_size("name.png")` | `{ w = ..., h = ... }`, or nil when there is no such picture. |
| `mg_text(x, y, "text" [, color [, scale [, font [, alpha]]]])` | text in the game's font. `font` 0 is the field menu's, 1 the bold title font. |
| `mg_text_center(x, y, width, "text" [, color [, scale [, font [, alpha]]]])` | the same, centred inside `width`. |
| `mg_window(x, y, w, h [, "title"])` | one of the game's own windows, as the settings screens draw them. |
| `mg_button("A", x, y [, size])` | **Needs 0.9.13.** The picture of a GameCube button (`"A" "B" "X" "Y" "Z" "L" "R" "START"`) as the game's own screens show it now: the GameCube's, or the one of the controller or keyboard the player uses (the Button pictures setting and their controls). `x, y` is the **middle** of the picture; `size` is a percentage (100 = the size of a hint bar's button, 25 to 400). It follows the player's device live. Use `button_label` ([story-scripts.md](story-scripts.md), "Button names and pictures") when you want the words ("Enter", "Cross") instead. Drawing only: nothing in the game changes. |
| `mg_menu_sound(1, 2 or 3)` | the game's menu sounds: 1 cursor, 2 chosen, 3 back. |
| `mg_sound(id)` | any of the game's own sounds by its number (the game's own sound call, as its scripts make it). The numbers are the game's; the decomp's source lists the ones its screens use. |
| `mg_cue("name.wav")` | a short sound of your own from the `minigame/` folder (see the rules below). One cue at a time: a new one cuts the old. |
| `mg_end(result)` | ends the minigame after this frame. `result` is any whole number (negative too). |

Each drawing function returns `true` when it worked. At most 1500 drawing calls in a frame.

### The `input` table

| Field | What it holds |
|---|---|
| `input.tick` | frames since the screen came up (0 on the first call). |
| `input.pressed.A` | true only on the frame the button went down. Names: `A B X Y START Z L R UP DOWN LEFT RIGHT`. A button that is not down is nil. |
| `input.held.A` | true while the button is held. |
| `input.repeated.UP` | like `pressed`, and again every few frames while a direction is held (for moving a cursor). |
| `input.stick_x`, `input.stick_y` | the main stick, -128 to 127 (right and up are positive). The stick also counts as UP / DOWN / LEFT / RIGHT in the tables above, as in the game's menus. |

A button already held when the screen opens must be let go first (so the A that started the talk does not spin the reel). The buttons are
the ones **the game** gets, so a recording and its replay make the same choices.

## Your files: the `minigame/` folder

```
my-mod/
  mod.json            "scripts": true
  scripts/slots.luau
  minigame/bg.png
  minigame/symbols.png
  minigame/win.wav
```

- **Pictures:** PNG, up to 2048 x 2048 and 4 MB each, at most 96 pictures. Names are letters, digits, `_`, `-`, `.` and `/` only.
  A sheet of cells (`mg_image` with `sx, sy, sw, sh`) is cheaper than many small files.
- **Cues:** WAV, 16-bit, mono or stereo, any rate from 4000 to 96000 Hz, up to 10 seconds and 2 MB. **OGG files are not read for cues**
  (the game's own sounds with `mg_sound` / `mg_menu_sound` are there for the rest).
- The folder may also sit under `games/GXXE01/minigame/` for one game ([two-games.md](two-games.md)).
- **Pictures a make script writes.** A mod with a make script ([building-from-the-disc.md](building-from-the-disc.md)) can write its pictures
  into `made/minigame/` (`out.write("minigame/face.png", picture.png(pic))`). `mg_image` and `mg_image_size` find them by the same name, as if they
  lay in `minigame/`; when both folders have the name, the one in `made/` wins. This is how a minigame shows pictures from the player's own
  disc (a Pokemon's face, say) without the mod containing any: the script cuts them on the player's PC when the mod is added, and `made/`
  is not part of the mod you share. The same limits apply (PNG, up to 2048 x 2048 and 4 MB).
- A mod holds only your own work: never put the game's pictures or sounds in it ([sharing.md](sharing.md)). The mod checker reads the folder
  like `textures/` and `sounds/` (PNG and WAV only).

## When the player wants out of a stuck screen

If your mod never calls `mg_end`, the player holds **L + R + START** for about two seconds: the screen closes and the result is -1. If
`on_frame` fails (a script error, or the function is missing) the screen closes by itself with result -1 and the mod's scripts are switched
off with the usual message.

## Coins and rules

Keep them in your mod: `value_set("coins", n)`, `value_add(...)`, or `store_put` for more. They are saved with the playthrough's setup file
like every saved number, so a save and CONTINUE keep them. A number changed on the screen but not yet saved is lost on a reset, as with a
flag. The screen itself changes no save data.

## Minimal example

```lua
story_function("play", function()
  minigame{ on_frame = "frame", on_done = "done", background = 0x000000 }
  return 0
end)

story_function("frame", function(input)
  mg_rect(0, 0, 640, 480, 0x203060)
  mg_text_center(0, 200, 640, "Press A for 7, B to leave", 0xFFFFFF, 120)
  if input.pressed.A then mg_menu_sound(2) mg_end(7) end
  if input.pressed.B then mg_menu_sound(3) mg_end(0) end
end)

story_function("done", function(result)
  mod_page{ title = "Guide", text = "You got " .. result .. "." }
end)
```

A person's talk script calls it with `lua "play" 0`; after the screen the same command answers 7 or 0.

## Notes for mod makers

- A minigame is a **place** feature: a mod that only adds a place (its own room) and uses `minigame` may still say `"applies": "place"`.
- Calls that wait (`mod_page`, `name_entry`, `save_game`) are refused inside `on_frame`. Show pages from `on_done`.
- The screen is drawn by the port's own screen layer, over the game's picture inside the game's window, like the other port screens (the
  mod pages, the trainer card). It is not a separate window. It also shows in the game's screenshots and recordings.
- Your function has a work budget per frame like every script: keep `on_frame` short (draw, test buttons, move numbers).
- Random numbers: use `random_int` (never the game's own).
