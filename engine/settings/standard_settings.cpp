#include "settings.h"

namespace engine::settings {

namespace {

#ifdef __ANDROID__
constexpr bool kPerformanceDefault = true;
#else
constexpr bool kPerformanceDefault = false;
#endif

#if defined(_WIN32) || defined(__ANDROID__) || defined(__linux__)
constexpr bool kGraphicsModesToPick = true;
#else
constexpr bool kGraphicsModesToPick = false;
#endif

std::vector<Definition> StandardSettings() {
  using D = Definition;
  using C = Category;
  return {
      D::Int("video.resolution_scale", C::Video, "Resolution",
             "How sharp the picture is drawn: at the GameCube's own 640x480 (Native), at a multiple of it, or at "
             "the window's size. Sharper edges and text, the same picture otherwise. Native is scaled up to fill "
             "the window and looks softer, as on the console.",
             0, 8, 1, 0)
          .IntNames({{1, "Native (640x480)"},
                     {2, "2x (1280x960)"},
                     {3, "3x (1920x1440)"},
                     {4, "4x (2560x1920)"},
                     {5, "5x (3200x2400)"},
                     {6, "6x (3840x2880)"},
                     {8, "8x (5120x3840)"},
                     {0, "Match the window"}})
          .OriginalNote("the GameCube draws 640x480 (Native).")
          .Implemented(),
      D::Bool("video.performance", C::Video, "Performance mode",
              "For slow PCs: the picture is drawn at the GameCube's own 640x480, whatever Resolution says, and the "
              "in-between pictures of Frame rate 60 are left out, so the graphics chip has far less to do. "
              "Only how the picture is drawn changes; the game itself runs exactly as before. It replaces the "
              "Resolution and Frame rate choices while it is on. Applies at once.",
              kPerformanceDefault, kPerformanceDefault)
          .OriginalNote("the GameCube's own picture, drawn at its own size.")
          .Implemented(),
      D::Enum("video.anti_aliasing", C::Video, "Anti-aliasing",
              "Smooths the jagged edges of 3D models. FXAA: a smoothing pass over the finished picture (cheap; also "
              "softens some text a little). MSAA 4x: the 3D is drawn with four samples per pixel (cleaner edges, uses "
              "more of the graphics card; takes effect the next time the game starts). Only how the picture is drawn "
              "changes.",
              {{"off", "Off"}, {"fxaa", "FXAA"}, {"msaa4", "MSAA 4x"}, {"msaa4_fxaa", "MSAA 4x + FXAA"}}, "off", "off")
          .OriginalNote("no smoothing, as on the console.")
          .Implemented(),
      D::Enum("video.texture_filtering", C::Video, "Texture filtering",
              "Keeps textures sharp when seen at a slant (anisotropic filtering: the ground and walls far away). "
              "Applies at once; only how textures are sampled changes.",
              {{"original", "Original"}, {"2x", "2x"}, {"4x", "4x"}, {"8x", "8x"}, {"16x", "16x"}}, "original", "original")
          .OriginalNote("the filtering the game itself asks for, as on the console.")
          .Implemented(),
      D::Enum("video.graphics_mode", C::Video, "Graphics mode",
              "Which graphics system the game draws with. Takes effect the next time the game starts. Automatic "
              "picks the best one for this computer and is right for nearly everyone. If the picture stutters or "
              "flickers, or the game does not start, try another mode. If the mode you choose does not work on "
              "this computer, the game says so once and starts in Automatic instead."
#ifdef __APPLE__
              " (This Mac always uses Metal, so there is nothing to choose.)"
#endif
              ,
              {{"auto", "Automatic"}
#if defined(_WIN32)
               ,
               {"d3d12", "DirectX 12"},
               {"vulkan", "Vulkan"},
               {"d3d11", "DirectX 11"}
#elif defined(__ANDROID__) || defined(__linux__)
               ,
               {"vulkan", "Vulkan"},
               {"opengles", "OpenGL ES"}
#endif
              },
              "auto", "auto")
          .Preference()
          .OriginalNote("not part of the game; the picture is the same in every mode.")
          .Implemented(kGraphicsModesToPick),
      D::Bool("video.battle_revolution_models", C::Video, "Battle Revolution models",
              "Shows Pokemon Battle Revolution's models for the Pokemon in battle instead of XD's, where there is one "
              "(from the models you made on the launcher's Extra assets page, with your own Battle Revolution disc; built in, not a mod). "
              "Only how they look changes. Takes effect the next time the game starts (also after a soft reset). "
              "Off: XD's own models.",
              false, false)
          .OriginalNote("XD's own models.")
          .Implemented(),
      D::Bool("video.widescreen", C::Video, "Widescreen",
              "Shows a wider picture (Widescreen shape): 3D scenes show more at the sides, while menus, text and "
              "the on-screen displays keep their shape (menus at the screen's sides move out to the wide edges: "
              "Menus at the screen edges). Off: the original 4:3.",
              false, true)
          .Implemented(),
      D::Enum("video.widescreen_shape", C::Video, "Widescreen shape",
              "The shape of the picture when Widescreen is on: 16:9 (most monitors and TVs), 16:10, 21:9 "
              "(ultrawide) or the window's own shape (resize the window freely).",
              {{"16_9", "16:9"}, {"16_10", "16:10"}, {"21_9", "21:9"}, {"window", "The window's shape"}}, "16_9",
              "16_9")
          .Preference()
          .Implemented(),
      D::Bool("video.widescreen_edge_menus", C::Video, "Menus at the screen edges",
              "When Widescreen is on: menus and battle displays that sit at the left or right edge of the 4:3 "
              "picture move out to the edges of the wide picture. Off: every menu stays in the 4:3 middle. Centred "
              "menus and text boxes always stay in the middle. Does nothing while Widescreen is off.",
              true, true)
          .Preference()
          .Implemented(),
      D::Enum("video.frame_pacing", C::Video, "Frame pacing",
              "How pictures are handed to the monitor. The game always runs at the GameCube's own speed (59.94 "
              "pictures a second); this only decides how they reach the monitor. Original: every picture waits "
              "for the monitor's next refresh (vsync). Matched to the monitor: pictures are handed over on an "
              "exactly even 59.94 Hz rhythm, so on a 120/144/180 Hz monitor each stays on screen as evenly as "
              "the monitor allows; on monitors slower than 59.94 Hz (50 Hz TVs) a picture that can't be shown "
              "in time is skipped instead of holding the game up. Lowest delay: never waits for the monitor "
              "(the newest picture is shown at each refresh). With Frame rate above 30, Original behaves as Matched "
              "to the monitor (the in-between pictures need the even rhythm).",
              {{"original", "Original"}, {"auto", "Matched to the monitor"}, {"low_latency", "Lowest delay"}},
              "original", "auto")
          .OriginalNote("vsync on every picture, as the port always did; on a 60 Hz TV that is the console's "
                        "own rhythm.")
          .Implemented(),
      D::Enum("video.frame_rate", C::Video, "Frame rate",
              "30: the game's own pictures, as on the GameCube (most of the game draws 30 a second). 60 and up: "
              "between two of the game's pictures the port shows in-between pictures, with the camera and every 3D "
              "object part of the way, so movement looks smoother: one picture at 60, more at 120, 144, 165, 180 or "
              "240 (pick the number your monitor shows; \"Match the monitor\" counts it for you). The game itself "
              "still runs exactly as before (same speed, same timing, same random numbers: it can be used in a "
              "Faithful playthrough); menus, text and effects that can't be matched stay at the game's own rate. "
              "While it is on the game's picture is shown 1/60 s later, frame pacing is matched to the monitor, and "
              "each picture is drawn once for every refresh: on a PC that can't afford that the in-between pictures "
              "are left out by themselves. Applies at once.",
              {{"original", "30 (original)"},
               {"60", "60"},
               {"120", "120"},
               {"144", "144"},
               {"165", "165"},
               {"180", "180"},
               {"240", "240"},
               {"monitor", "Match the monitor"}},
              "original", "original")
          .OriginalNote("the game's own pictures only.")
          .Implemented(),
      D::Bool("video.original_fog_bloom", C::Video, "Original fog and glow",
              "Keeps the game's fog and bloom (glow) effects as on the GameCube.", true, true),
      D::Bool("video.cutscene_glow", C::Video, "Glow in cutscenes",
              "The soft, hazy glow the game puts over some cutscenes (the opening on the ship, for one): the "
              "picture is drawn again a few times, a little shifted, which makes bright lights and edges look "
              "doubled or tripled. On: as the game does it. Off: no glow, a sharper picture that is easier on the "
              "eyes. Only how the picture is drawn changes: the story, the timing and the battles stay the same. "
              "Takes effect from the next scene.",
              true, true)
          .Preference()
          .Implemented(),
      D::Bool("video.photo_mode", C::Video, "Photo mode",
              "A key (Photo mode key, F8 at first) pauses the game and lets you move the camera freely, hide the "
              "menus and text, and save pictures (PNG, in the photos folder) at full or higher resolution. The game "
              "carries on as if no time had passed.",
              false, true)
          .Implemented(),
      D::Bool("video.mega_effect", C::Video, "Mega Evolution light show",
              "When a Pokemon Mega Evolves in battle, its Mega Stone glows, a rainbow helix and lights gather round it "
              "and a burst of light covers the change. Only painted over the picture: the battle plays out the same "
              "and takes the same time.",
              false, true)
          .Implemented(),
      D::Bool("video.hd_textures", C::Video, "HD textures",
              "Uses the HD texture packs that are on in the mod list (the pictures you made with Make HD textures on the "
              "launcher's Extra assets page, or a pack from elsewhere) instead of the game's own pictures. Applies at "
              "once, also in the middle of the game: only the pictures change, nothing the game runs. Off: the game's own "
              "pictures. GameCube: the game's own pictures.",
              false, true)
          .OriginalNote("the game's own pictures only.")
          .Implemented(),
      D::Text("video.hd_pack", C::Video, "HD texture pack",
              "The name of the one pack to use (its folder name in textures\\GXXE01). Empty: every pack that is on in the mod "
              "list, later ones winning. Applies at once.",
              "", "", [](std::string_view text) { return text.size() <= 120; })
          .Preference()
          .Implemented(),
      D::Bool("video.hd_textures_dump", C::Video, "Save the game's textures (for pack makers)",
              "Writes every texture the game uses once as a PNG with Dolphin's file name into the texture_dump "
              "folder of the data folder, so a pack can be made from it (and works in Dolphin too). It slows the "
              "game down while it saves. Leave off when you only play.",
              false, false)
          .Implemented(),
      D::Text("video.photo_mode_key", C::Video, "Photo mode key",
              "The key that opens and closes the photo mode, by its name (F8, F7, Home, P...).", "F8", "F8",
              [](std::string_view text) { return !text.empty() && text.size() <= 24; })
          .Preference()
          .Implemented(),
      D::Bool("video.fullscreen", C::Video, "Full screen",
              "Shows the game on the whole screen instead of in a window (the monitor keeps its own resolution and "
              "refresh rate, so switching is quick and the game's speed doesn't change). Alt+Enter switches it while "
              "playing. The picture keeps its shape, with black bars at the sides or top as needed.",
              false, false)
          .Preference()
          .Implemented(),
      D::Bool("video.borderless_window", C::Video, "Borderless window",
              "Shows the game in a window without a frame or title bar that covers its whole monitor (when Full "
              "screen is off). Off: a normal window you can move and resize.",
              false, false)
          .Preference()
          .Implemented(),
      D::Bool("video.fps_counter", C::Video, "Frame rate counter",
              "Shows a small line in the top left corner: how many pictures a second the game is making (the game "
              "itself makes 30 in most places) and its speed against a GameCube (100% = full speed). Only something "
              "drawn over the picture: the game is not changed.",
              false, false)
          .Preference()
          .Implemented(),

      D::Enum("video.speedrun_timer_position", C::Video, "Speedrun timer position",
              "Which corner of the window the speedrun timer and its split list are drawn in (the frame rate counter "
              "keeps the top left).",
              {{"top_right", "Top right"}, {"top_left", "Top left"}, {"bottom_right", "Bottom right"}, {"bottom_left", "Bottom left"}},
              "top_right", "top_right")
          .Preference()
          .Implemented(),
      D::Int("video.speedrun_timer_size", C::Video, "Speedrun timer size",
             "How big the speedrun timer is drawn, in percent of its normal size.", 50, 300, 100, 100)
          .Preference()
          .Implemented(),
      D::Bool("video.speedrun_timer_splits", C::Video, "Speedrun split list",
              "Under the timer, list the splits (the story's bosses) with the time of each one and, once you have a best "
              "run, how far ahead or behind it you are. Off: only the timer.",
              true, true)
          .Preference()
          .Implemented(),
      D::Bool("video.speedrun_checklist", C::Video, "Speedrun 100% checklist",
              "In the 100% category, a list of the run's requirements under the timer (Shadow Pokemon snagged and purified, Battle CD "
              "Sim Battles, Bingo cards, ...) with what the game's own state says is done. Draw only.",
              true, true)
          .Preference()
          .Implemented(),
      D::Enum("system.speedrun_timer_new_games", C::System, "Speedrun timer for new games",
              "The timer a NEW playthrough starts with (a save keeps its own: change it later on the SETTINGS page). "
              "Real time counts everything from NEW GAME on (what speedruns use); Without loads takes the time the game "
              "spends loading out of it. The timer is only drawn over the picture: it works in the Original preset and "
              "the game plays exactly the same with it on or off.",
              {{"off", "Off"}, {"real_time", "Real time"}, {"without_loads", "Without loads"}}, "off", "off")
          .Preference()
          .Implemented(),

      D::Enum("system.speedrun_start", C::System, "Speedrun timer starts (Custom)",
              "Custom category only: where a new playthrough's clock starts (a save keeps its own choice). A on NEW GAME: "
              "choosing NEW GAME on the title menu. First control: the first moment you can move after the opening. "
              "Confirm New Game: the YES to \"start a new story?\". The speedrun.com categories always start at Confirm New Game.",
              {{"new_game", "A on NEW GAME"}, {"first_control", "First control"}, {"confirm", "Confirm New Game"}}, "confirm",
              "confirm")
          .Preference()
          .Implemented(),
      D::Enum("system.speedrun_category", C::System, "Speedrun category",
              "How a new playthrough's speedrun is timed (a save keeps its own). Any%, Any% ENG and 100% follow the "
              "speedrun.com rules: the clock starts at Confirm New Game and is real time (the port's own menus do not stop it; "
              "only breaks do), the end is a fully black picture (Any%: before the ending cinematic; ENG: after the last "
              "textbox), breaks only in the bag or party screen (Any%: 3 breaks, 15 minutes in all; 100%: 7 breaks, 12 hours "
              "in all, +9 hours past 20 hours). Custom: your own start and end, the port's menus stop the clock, no breaks.",
              {{"custom", "Custom"}, {"any", "Any%"}, {"any_eng", "Any% ENG"}, {"hundred", "100%"}}, "any", "any")
          .Preference()
          .Implemented(),
      D::Enum("system.speedrun_end", C::System, "Speedrun timer ends (Custom)",
              "Custom category only: where a new playthrough's run ends (a save keeps its own choice). Greevil defeated: the "
              "final boss's battle is won. Credits start. Black before cinematic / black after last textbox: the speedrun.com "
              "endings (Any% / Any% ENG), which the other categories use.",
              {{"greevil", "Greevil defeated"}, {"credits", "Credits start"}, {"black_before", "Black before cinematic"},
               {"black_after", "Black after last textbox"}},
              "black_before", "black_before")
          .Preference()
          .Implemented(),

      D::Bool("system.pause_on_focus_loss", C::System, "Pause in the background",
              "Pauses the game (and its sound) while its window isn't in front, for example when you switch to "
              "another program; it carries on when you come back as if no time had passed. Off: it keeps running, "
              "as a console does.",
              false, true)
          .Implemented(),
      D::Bool("system.background_controller", C::System, "Controller in the background",
              "Lets a controller keep working while the game's window isn't in front, for example when you watch the game "
              "through a streaming overlay in another program. Controllers only: the keyboard is never read in the "
              "background. It needs \"Pause in the background\" to be off, or the game waits for you instead.",
              false, false)
          .Preference()
          .Implemented(),
      D::Enum("system.disc_timing", C::System, "Loading speed",
              "How long the game waits for the disc. GameCube: as long as the GameCube's disc drive takes, so "
              "every load lasts as long as on the console. Fast: loads finish at the next frame. GameCube drive "
              "(testing): the drive as Dolphin emulates it - seeks, the disc's speed by position, its read-ahead "
              "buffer, each read finishing at its exact time (TIMING_STEP2D.md). Buffered drive (testing): Dolphin's "
              "fast disc speed (every read as if from the drive's buffer).",
              {{"gamecube", "GameCube"}, {"fast", "Fast"}, {"drive", "GameCube drive (testing)"},
               {"buffered", "Buffered drive (testing)"}},
              "gamecube", "fast")
          .OriginalNote("about 2.7 MB a second, like its disc drive.")
          .Implemented(),
      D::Enum("system.card_timing", C::System, "Memory card speed",
              "How long saving and loading take. GameCube: as long as a GameCube memory card takes, so a save "
              "takes about two seconds as on the console. Instant: saves and loads finish at once.",
              {{"gamecube", "GameCube"}, {"instant", "Instant"}}, "gamecube", "instant")
          .OriginalNote("about 96 KB a second writing and 512 KB a second reading, like the memory card.")
          .Implemented(),
      D::Enum("system.game_clock", C::System, "Game clock (testing)",
              "Which clock the game measures its frame times with. GameCube: the time of the last vertical "
              "blank, so every frame measures whole fields as on the console (battle and script waits keep the "
              "console's pace; a PC stall pauses the game instead of making it jump). PC: this PC's own clock "
              "at the moment the game reads it, as the port did before 2026-11-08 (waits that drop the "
              "fraction then run up to 45 % long).",
              {{"gamecube", "GameCube"}, {"pc", "PC"}}, "gamecube", "gamecube")
          .OriginalNote("whole fields, like the console.")
          .Testing()
          .Implemented(),
      D::Enum("system.cpu_timing", C::System, "CPU time per frame (testing)",
              "How long the game's work takes each frame. GameCube: as long as the GameCube's processor takes "
              "(a model of it, measured against Dolphin), so heavy frames - a scene being set up, a big load - "
              "take several fields as on the console and the game measures them. Instant: the PC's speed, "
              "every frame's work done at once, as the port did before (timing step 2b, not yet complete).",
              {{"gamecube", "GameCube"}, {"instant", "Instant"}}, "instant", "instant")
          .OriginalNote("the PC's speed for now: the model isn't complete yet (TIMING_STEP2B.md).")
          .Testing()
          .Implemented(),
      D::Float("system.game_speed", C::System, "Game clock speed (testing)",
               "Runs the game's clock this many times faster than real time, for test runs. The game does exactly "
               "the same, only the waiting is shorter.",
               1.0f, 16.0f, 1.0f, 1.0f)
          .Testing()
          .Implemented(),
      D::Text("system.disc_path", C::System, "Disc image",
              "The disc image file the game starts with, as chosen in the launcher (empty: none chosen yet).", "",
              "")
          .Preference()
          .Implemented(),
      D::Text("system.extra_disc.pbr", C::System, "Pokemon Battle Revolution disc image",
              "The Pokemon Battle Revolution disc image the launcher's Extra assets page makes the Battle Revolution "
              "models from (empty: none chosen yet).", "", "")
          .Preference()
          .Implemented(),
      D::Text("system.extra_disc.colosseum", C::System, "Pokemon Colosseum disc image",
              "The Pokemon Colosseum disc image the launcher's Extra assets page makes the Colosseum characters from "
              "(empty: none chosen yet).", "", "")
          .Preference()
          .Implemented(),
      D::Bool("system.launcher_stays_open", C::System, "Keep the launcher open",
              "Keeps the launcher's window open while the game runs. Off: it closes when the game starts.", false,
              false)
          .Preference()
          .Implemented(),
      D::Text("system.app_icon", C::System, "Icon",
              "The icon of the windows, the taskbar and the shortcuts, as chosen in the launcher: one of the "
              "program's own (\"original\"...) or of the icons made from your disc, by name. Empty: the first one "
              "made from your disc, or the program's own before a disc has been checked.",
              "", "")
          .Preference()
          .Implemented(),
      D::Text("system.launcher_background", C::System, "Launcher background",
              "The picture behind the launcher's pages, from your disc, as chosen in the launcher: \"none\" (plain), "
              "a picture's name, or empty (the first picture from your disc).",
              "", "")
          .Preference()
          .Implemented(),
      D::Bool("system.update_check", C::System, "Check for updates",
              "When the launcher starts, it asks the publisher's page whether a newer version exists and, if so, "
              "asks you whether to install it. Nothing is ever downloaded or installed without your yes. Off: the "
              "launcher never goes online by itself (\"Check now\" in the launcher still works).",
              false, false)
          .Preference()
          .Implemented(),

      D::Bool("system.discord_presence", C::System, "Discord presence",
              "Show what you're playing in Discord (only on this PC, through the Discord app).",
              true, true)
          .Preference()
          .Implemented(),

      D::Bool("system.stream_overlay", C::System, "Stream overlay",
              "Shows your party in OBS. Launcher > Settings has the folder and a guide.",
              false, false)
          .Preference()
          .Implemented(),
      D::Bool("system.stream_overlay_moving", C::System, "Moving pictures",
              "While the Stream overlay is on, the Pokemon in your stream move (their idle animation). To make those pictures the program "
              "starts a second copy of the game, hidden and muted, for a few seconds per Pokemon; the game you play is never touched. Off: "
              "no second copy is started and the overlay shows still pictures. Pictures already made are kept.",
              true, true)
          .Preference()
          .Implemented(),
      D::Enum("system.stream_overlay_look", C::System, "Stream overlay look",
              "Which look overlay.html has while the Stream overlay is on. Battle belt: one slim belt of cards while you walk about "
              "that opens into the battle's name capsules with the 3D picture coming out of the window. Showcase: the Pokemon stand "
              "on round metal stands above one metal rail. Native XD: the party screen's own cards and the battle's own capsules. "
              "A page picked by its own name in OBS (overlay_belt.html, overlay_showcase.html, overlay_native.html) keeps its look. "
              "Only the picture of the overlay changes, never the game.",
              {{"belt", "Battle belt"}, {"showcase", "Showcase"}, {"native", "Native XD"}}, "belt", "belt")
          .Preference()
          .Implemented(),

      D::Bool("system.settings_entry", C::System, "SETTINGS in the game's menu",
              "Adds SETTINGS after EXIT in the menu the game opens with START, and left of OPTIONS on the title "
              "screen: picture, sound and the other settings you may change while playing. The game is paused while it is open and never notices it.",
              true, true)
          .Preference()
          .Implemented(),
      D::Bool("system.settings_page_drawn", C::System, "Old SETTINGS page",
              "Shows the in-game SETTINGS page as the port drew it before 0.9.0 instead of the page built from the game's own "
              "windows. Only meant as a way back if the new page gives trouble; it goes away in a later version.",
              false, false)
          .Preference()
          .Implemented(),
      D::Bool("system.newgame_setup", C::System, "New Game setup screen",
              "After NEW GAME on the title screen, a screen to choose how the new playthrough plays: Faithful (exactly "
              "the GameCube game) or Enhanced (speed-ups allowed), and which mods it uses. The choice is kept with the "
              "save and checked when you CONTINUE. The game is paused while it is open. Off: NEW GAME starts at once.",
              false, true)
          .Implemented(),

      D::Enum("gameplay.text_speed", C::Gameplay, "Text speed",
              "How fast message boxes write out their text, in the field and in battle: 2x and 3x write that many "
              "letters per frame (pauses inside the text get as much shorter), Instant shows the whole box at "
              "once. What the text says and the button press to go on stay as they are.",
              {{"original", "Normal"}, {"2x", "2x"}, {"3x", "3x"}, {"instant", "Instant"}}, "original", "2x")
          .OriginalNote("one letter per frame (holding A or B: three).")
          .Implemented(),
      D::Enum("gameplay.battle_speed", C::Gameplay, "Battle speed", "Speeds up battles.",
              {{"original", "Original"}, {"2x", "2x"}, {"3x", "3x"}}, "original", "original"),
      D::Bool("gameplay.fast_battle_animations", C::Gameplay, "Fast battle animations",
              "While a move's (or an ability's) animation plays in battle, the game runs at the Fast-forward speed "
              "by itself, then carries on at normal speed. The animations are all still there, only shorter; the "
              "battle plays out the same.",
              false, false)
          .FormerIds({"gameplay.skip_animations"})
          .Implemented(),
      D::Bool("gameplay.skip_opening", C::Gameplay, "Speed up the opening",
              "Hold START for a second during the opening cutscene on the ship (right after the name entry) and the "
              "scene plays at the Fast-forward speed until you let go. The scene is not cut: every part of it still "
              "happens, in the same order, only sooner, so the story and your save are the same as if you had "
              "watched it all.",
              false, true)
          .Implemented(),
      D::Bool("gameplay.physical_special_split", C::Gameplay, "Physical/special split",
              "Whether a move hits with Attack or Sp. Atk follows the move itself, as from Pokemon Diamond and "
              "Pearl on, instead of its type: Fire Punch, Crunch and Dragon Claw become physical; Shadow Ball, "
              "Hyper Beam, Sludge Bomb and Hidden Power special (54 moves change). Shadow moves stay as they are. "
              "Changes how battles play, so it is off unless you turn it on.",
              false, false)
          .OriginalNote("physical or special by the move's type, as in every game before Diamond and Pearl.")
          .Implemented(),
      D::Bool("gameplay.tm_move_names", C::Gameplay, "TMs show their move",
              "TMs and HMs are listed with their move, as in the later games: \"TM01 Focus Punch\" instead of "
              "\"TM01\" in shops, item messages and the PC. With the randomizer or Gen 4 rules it shows the move the "
              "machine really teaches. Text only: nothing in the game changes.",
              false, true)
          .OriginalNote("only the machine's number (the bag's TM case shows the move as it always did).")
          .Implemented(),
      D::Bool("gameplay.pokedex", C::Gameplay, "Pokédex",
              "The PDA's Strategy Memo becomes a Pokédex: National numbers, what you have seen and caught, sorting and "
              "filters, and a page each for Details, Stats, Moves, Evolution and Where, next to the game's own View, "
              "Size and Matchup. It only shows things and never changes the game or your save. Pokemon you have not "
              "met are only a number.",
              false, true)
          .OriginalNote("the Strategy Memo exactly as the GameCube game has it.")
          .Implemented(),
      D::Bool("gameplay.random_forms", C::Gameplay, "Random looks",
              "A new wild, Poke Spot, gift or trainer Pokemon of a species with look-only forms (Unown's letters, Vivillon's patterns, Furfrou's trims, "
              "Pikachu's caps) appears in one of them chosen by chance, some rarer than others. Only when the Ultra Sun models are made. It changes how the Pokemon "
              "looks, never its stats, types, ability or moves, and takes no random number of the game's own.",
              false, true)
          .OriginalNote("every Pokemon appears in its plain form.")
          .Implemented(),
      D::Bool("gameplay.pokedex_show_all", C::Gameplay, "Pokédex: show everything",
              "The Pokédex shows every Pokemon, every evolution, every trainer and every shiny colour from the start, "
              "like a reference book, instead of only what you have met.",
              false, false)
          .Preference()
          .Implemented(),
      D::Bool("gameplay.pokedex_moon_entries", C::Gameplay, "Pokédex: Ultra Moon entries",
              "The Pokédex entry texts come from the Ultra Sun or Ultra Moon you added on the Extra assets page. With "
              "both added it uses Ultra Sun's; turn this on for Ultra Moon's.",
              false, false)
          .Preference()
          .Implemented(),
      D::Bool("gameplay.fast_forward", C::Gameplay, "Fast-forward key",
              "While the fast-forward key is held (Tab at first, or the right stick pressed in; Controls page), the "
              "whole game runs faster (Fast-forward speed) and its sound plays sped up. Only the waiting gets "
              "shorter: the game itself plays out the same. It waits at normal speed while the memory card saves.",
              false, true)
          .Implemented(),
      D::Enum("gameplay.fast_forward_mode", C::Gameplay, "Fast-forward key works",
              "Hold: fast while the key is held. Toggle: one press turns fast-forward on, the next off.",
              {{"hold", "Hold"}, {"toggle", "Toggle"}}, "hold", "hold")
          .Preference()
          .Implemented(),
      D::Int("gameplay.fast_forward_speed", C::Gameplay, "Fast-forward speed",
             "How many times faster the game runs while fast-forwarding (the key, and Fast battle animations).", 2,
             16, 4, 4)
          .Preference()
          .Implemented(),
      D::Enum("gameplay.keep_battle_replays", C::Gameplay, "Keep battle replays",
              "After a battle, the game keeps it as a small replay file (the starting state, every choice of both "
              "sides and a check number per turn) in the replays folder of the data folder; watch it later with "
              "xd.exe --replay <file>. Online and important battles: online battles and every trainer battle, "
              "not the wild ones. Every battle: all. The game plays exactly the same with it on or off.",
              {{"off", "Off"}, {"important", "Online and important battles"}, {"every", "Every battle"}}, "off", "important")
          .Preference()
          .Implemented(),
      D::Int("gameplay.battle_replays_kept", C::Gameplay, "Battle replays kept",
             "How many automatically kept battle replays stay in the replays folder: the newest ones; older ones are deleted. "
             "A replay you saved with the replay key (F7) is never deleted by this.",
             1, 500, 50, 50)
          .Preference()
          .Implemented(),
      D::Bool("gameplay.skip_intro_movies", C::Gameplay, "Skip the logo movies",
              "The two studio logo movies at the start (before the title screen) are skipped. Everything else at "
              "the start plays as before; the game's own random numbers start from the clock, so a run that skips "
              "them is not the same run as one that does not.",
              false, false)
          .OriginalNote("both logo movies play to their end.")
          .Implemented(),
      D::Bool("gameplay.run_toggle", C::Gameplay, "Run button",
              "A button switches between walking and running faster. Off: as the original.",
              false, true),
      D::Bool("gameplay.fix_original_bugs", C::Gameplay, "Fix original bugs",
              "Fixes known bugs of the original game. This can change how some things play out.", false, false),

      D::Enum("controls.button_icons", C::Controls, "Button pictures",
              "Which buttons the game's menus show next to their help texts (A, B, X, R...): the GameCube's, or "
              "the buttons and keys that press them on your own device, as your controls are set. The controller "
              "in use: whatever you pressed last, the keyboard or controller 1's controller; it changes as soon as "
              "you switch. Only the pictures change.",
              {{"gamecube", "GameCube"}, {"auto", "The controller in use"}, {"xbox", "Xbox"},
               {"playstation", "PlayStation"}, {"nintendo", "Nintendo Switch"}, {"keyboard", "Keyboard"}},
              "gamecube", "auto")
          .Implemented(),

      D::Enum("touch.layout", C::Controls, "Touch layout",
              "Where the on-screen buttons sit. Classic pad: the whole GameCube controller over the picture. Side bars: "
              "the picture stays 4:3 and every button sits in the black bars beside it (with Widescreen on they sit over "
              "the picture like the classic pad). Few buttons: the stick, A, B, Y and START; the others (L, R, Z, X) "
              "appear on the screens that show them, and the ... button shows them all for a moment.",
              {{"classic", "Classic pad"}, {"sidebars", "Side bars"}, {"few", "Few buttons"}}, "sidebars", "sidebars")
          .Preference()
          .Implemented(),
      D::Enum("touch.show", C::Controls, "Show the touch buttons",
              "Auto: hidden as soon as a controller or a keyboard is used, shown again when you touch the screen. "
              "Always / Never. On a PC they only ever appear once its touch screen (a tablet, the Steam Deck) is touched.",
              {{"auto", "Auto"}, {"always", "Always"}, {"never", "Never"}}, "auto", "auto")
          .Preference()
          .Implemented(),
      D::Int("touch.size", C::Controls, "Touch button size", "How big the on-screen buttons are, in percent.", 50, 150,
             100, 100)
          .Preference()
          .Implemented(),
      D::Int("touch.opacity", C::Controls, "Touch buttons see-through",
             "How see-through the on-screen buttons are, in percent (0 = solid).", 0, 90, 30, 30)
          .Preference()
          .Implemented(),
      D::Enum("touch.stick", C::Controls, "Touch stick",
              "Stays put: the stick is where it is drawn. Follows your thumb: its middle is where the thumb lands.",
              {{"fixed", "Stays put"}, {"floating", "Follows your thumb"}}, "fixed", "fixed")
          .Preference()
          .Implemented(),
      D::Bool("touch.haptics", C::Controls, "Vibrate on press",
              "A short buzz when an on-screen button is pressed (phones with a vibrator).", true, true)
          .Preference()
          .Implemented(),
      D::Bool("touch.ff_button", C::Controls, "Touch fast-forward button",
              "Shows the fast-forward button next to the pause button (only while Fast-forward is switched on).", true,
              true)
          .Preference()
          .Implemented(),
      D::Text("touch.positions_classic", C::Controls, "Touch button places (classic pad)",
              "Moved and resized buttons of this layout, written by \"Move the buttons\".", "", "")
          .Preference()
          .Implemented(),
      D::Text("touch.positions_sidebars", C::Controls, "Touch button places (side bars)",
              "Moved and resized buttons of this layout, written by \"Move the buttons\".", "", "")
          .Preference()
          .Implemented(),
      D::Text("touch.positions_few", C::Controls, "Touch button places (few buttons)",
              "Moved and resized buttons of this layout, written by \"Move the buttons\".", "", "")
          .Preference()
          .Implemented(),

      D::Int("audio.master_volume", C::Audio, "Volume", "Volume of all the game's sound, in percent.", 0, 100, 100,
             100)
          .Preference()
          .Implemented(),
      D::Int("audio.music_volume", C::Audio, "Music volume", "Volume of the music, in percent.", 0, 100, 100, 100)
          .Preference()
          .Implemented(),
      D::Int("audio.sfx_volume", C::Audio, "Sound effects volume", "Volume of the sound effects, in percent.", 0, 100,
             100, 100)
          .Preference()
          .Implemented(),
      D::Int("audio.cry_volume", C::Audio, "Pokemon cry volume", "Volume of the Pokemon cries, in percent.", 0, 100,
             100, 100)
          .Preference()
          .Implemented(),
      D::Enum("audio.ff_music", C::Audio, "Music while fast-forwarding",
              "While fast-forward is held, the music plays at normal speed (new), played by a second copy of the "
              "sound engine, or sped up with the rest of the sound (old). The game itself plays out the same.",
              {{"sped", "Sped up (old)"}, {"realtime", "Normal speed (new)"}}, "realtime", "realtime")
          .Preference()
          .Implemented(),
      D::Enum("audio.ff_effects", C::Audio, "Sound effects while fast-forwarding",
              "With the music at normal speed: the sound effects and cries while fast-forwarding are sped up as "
              "before (Sped up), left out (Muted) or played with a higher pitch (Tape).",
              {{"sped", "Sped up"}, {"muted", "Muted"}, {"tape", "Tape (higher pitch)"}}, "sped", "sped")
          .Preference()
          .Implemented(),
      D::Int("audio.ff_music_fade", C::Audio, "Fast-forward music crossfade",
             "Milliseconds the music takes to blend back into the game's own when fast-forward is let go.", 50,
             2000, 400, 400)
          .Preference()
          .Implemented(),
      D::Enum("audio.menu_music", C::Audio, "Music in menus",
              "What the music does while the SETTINGS page is open (the game itself is paused). Fades out: fades "
              "out and back in. Plays on: the music carries on as far as the game had already loaded it (for music "
              "read from the disc, a few seconds), then fades out; sound effects fade out at once. Stops: stops at "
              "once. Either way the game carries on exactly as if it had never been paused.",
              {{"fade", "Fades out"}, {"keep", "Plays on"}, {"stop", "Stops"}}, "fade", "fade")
          .Preference()
          .Implemented(),
  };
}

}

void RegisterStandardSettings(Registry& registry) {
  for (const Definition& d : StandardSettings()) {
    registry.Add(d);
  }
}

}
