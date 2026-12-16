# Pokémon XD: Gale of Darkness — PC Port

[![Discord: join](https://img.shields.io/badge/Discord-Join%20the%20server-5865F2?logo=discord&logoColor=white)](https://discord.gg/XVbDVXH4Pn)

A native port of **Pokémon XD: Gale of Darkness** (GameCube, USA, `GXXE01`) for Windows, Linux, Mac and Android, built from the
[Pokémon XD decompilation](https://github.com/imyourhuckleberryponcho/Pokemon-XD-Decomp). Not an emulator: the game's own code, rebuilt for today's systems. The goal is a
"definitive edition": with the default settings the game plays exactly like the GameCube release (same timing, same random
numbers, same quirks), and every enhancement is an option you turn on yourself.

**Bring your own disc.** This repository contains **no game assets, ROMs, ISOs or executables**, and none are compiled into the
program. You need your own legally obtained copy of the game (USA, `GXXE01`) as a disc image; the port reads everything from it
while it runs.

## Status: public beta — version 0.9.12

**Playable from New Game into the story, with known bugs.** It is not finished: expect crashes, stalls and graphics differences,
and keep backups of saves you care about.

| System | State |
|---|---|
| **Windows** 10 / 11 (64-bit) | The main build: what is developed and tested every day. |
| **Linux** (x86_64) | Test build, checked against the Windows build in automatic runs. More testers wanted. |
| **Mac** (macOS 13.3 or newer) | Test build. An Intel program: Macs with Apple silicon run it through Rosetta 2. More testers wanted. |
| **Android** 9 or newer | Beta: one `.apk` for phones, tablets and BlueStacks. More testers wanted. |

## Download and start

Downloads are on the [Releases](../../releases) page, one file per system.

- **Windows:** unzip the download and open `Pokemon XD Launcher.exe`. Needs a graphics card with Direct3D 12 (Vulkan or
  Direct3D 11 as fall-backs).
- **Linux:** unpack the `.tar.gz` and open `Pokemon XD Launcher.sh`.
- **Mac:** unzip and open the app. It is not signed by Apple: the first time, right-click it and choose Open (or System Settings >
  Privacy & Security > Open Anyway). `Read me (Mac).txt` has the steps.
- **Android:** install the `.apk` (allow "install unknown apps" once). It is not in the Play Store.

Then, in the launcher:

1. On the **Disc** page, choose your disc image (`.iso`, `.rvz`, `.gcm`, `.wia`, `.gcz`, `.ciso`).
2. **Pick how you play** (the launcher asks the first time): **Original** is exactly the GameCube game, **Enhanced** adds the
   port's improvements (recommended), **Custom** is your own mix.
3. Press **Play**.

Each download's `Read me.txt` has the same steps. The launcher can check for new versions (it asks first).

## Highlights

- **Faithful by default**: the Original preset is the GameCube game, timing and random numbers included. Saves are GameCube saves:
  they move between the port, Dolphin and a real GameCube.
- **Looks**: higher resolution, widescreen, 60 frames a second and more, anti-aliasing, HD texture packs (and a maker for them).
- **Comfort**: fast-forward, faster text, auto save, settings inside the game, several saves with automatic backups.
- **Online and local battles**: rooms with a friend (or up to 8 people), trades, and two players at one PC.
- **Randomizer, challenges and rule sets**: Nuzlocke, level caps, More Shadow Pokémon, the Gen 4 to Gen 7 rules.
- **More Pokémon** from your own discs: Gen 4 to 7 Pokémon and models from Pokémon Battle Revolution and Ultra Sun / Ultra Moon,
  the game in Japanese, German, French, Italian or Spanish, and the fan game Pokémon XG.
- **Mods**, with a Mods page in the launcher and in the game, and a browser for the port's community on Thunderstore. Optional
  mods from the port's makers (separate downloads): a Battle Tower, a Safari Zone, a Pokemon that follows you, co-op for a second player, and
  playing as Wes, Brendan, Rui or May.
- **Tools**: battle replays, photo mode, a stream overlay for OBS, Discord presence, bug reports with one key (F10).

## Find your way

| Page | What is there |
|---|---|
| [Features](docs/FEATURES.md) | Everything the port can do, which systems it works on, which discs it needs, and the known limits |
| [Player guide](docs/PLAYER_GUIDE.md) | How to do things step by step: controls, settings, mods, online, saves, languages, XG, Mac and Android notes |
| [What's new](docs/CHANGELOG.md) | The notes of every version |
| [Randomizer guide](docs/RANDOMIZER_GUIDE.md) | Every randomizer option, with examples |
| [Stream overlay guide](docs/STREAM_OVERLAY_GUIDE.md) | Your party on your stream, in four steps in OBS |
| [Modding guide](docs/modding/README.md) | Make your own mods: start here |
| [Building](docs/BUILDING.md) | Build the port from source |

## Bugs and help

**Found a bug, or want to help test?** Join the [Discord](https://discord.gg/XVbDVXH4Pn).

1. **Press F10 when something goes wrong** (Android: pause list, BUG REPORT). That saves a bug report with a screenshot, the
   input that led there, the log and your settings. If the game crashes or gets stuck, a report is written by itself.
2. **Launcher, Reports page, Export.** It makes one zip; your user name is hidden in it. Nothing is ever sent by the program
   itself: you decide what leaves your PC.
3. **Post the zip in the [Discord](https://discord.gg/XVbDVXH4Pn)** with a sentence on what you saw and what you expected. (No
   Discord? Open an issue on this repository and attach the zip.)

Please do not post screenshots, videos or files of the game itself in issues on this repository.

## Other ways to install

The game is also listed on [RecompLauncher](https://recomplauncher.com/game/pokemon-xd-pc-port), which can install and update it
from these releases. It opens this project's own launcher, as the downloads above do.

## Thanks

- **Count-Sheep** for the data folder, portable mode and disc picker, and for ideas on testing and validation.
- **encounter** for [Aurora](https://github.com/encounter/aurora), [Borealis](https://github.com/encounter/borealis)
  and [nod](https://github.com/encounter/nod) (reading GameCube disc images, including compressed ones).
- The [Dolphin](https://dolphin-emu.org) emulator, which this port is compared against to stay faithful.

## About the original game

Pokémon XD: Gale of Darkness was developed by Genius Sonority and published by Nintendo and The Pokémon
Company (2005). Pokémon is a trademark of Nintendo, Creatures Inc. and GAME FREAK inc.

## Legal

This project is not affiliated with or endorsed by Nintendo, The Pokémon Company, Genius Sonority, Creatures
or GAME FREAK. It contains no copyrighted game data. The port's own code is released under the MIT license (see `LICENSE`; releases before 0.6.0 stay CC0); the decomp code it
builds on is CC0, and the third-party libraries in `third_party/` keep their own licenses.
