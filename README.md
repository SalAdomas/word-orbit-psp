# Word Orbit for PSP

Two offline word puzzles for PlayStation Portable. Play a five-letter guessing game or turn a random word into **POOP** one letter at a time. Both games share points and remember where you left off.

**Ready to play?** Download **Word-Orbit-4.0-PSP.zip** from the Releases section. The player ZIP includes the complete game. The source archives are for people who want to build or change it.

| Poople | Wordle |
| --- | --- |
| ![Poople with the first four moves from GERM](docs/poople.png) | ![Wordle with two guesses and keyboard feedback](docs/wordle.png) |
| Change exactly one letter per move. Brown tiles match the goal. Compare your move count with the shortest route across 195 starting puzzles. | Find the hidden word in seven guesses. Green means a match, yellow means a different position, and gray means an absent or extra letter. |

## Install

1. Extract the **player ZIP** on your computer.
2. Open the extracted `PSP/GAME` folder. Copy just the **WORDORBIT** folder into `PSP/GAME` on your memory stick.
3. Eject the memory stick safely. On a PSP with homebrew support, select **Game → Memory Stick → Word Orbit**.

```text
Memory stick
└── PSP
    └── GAME
        └── WORDORBIT
            └── EBOOT.PBP
```

**PPSSPP** · Open the extracted `EBOOT.PBP` directly. The release was tested in PPSSPP 2.0.2.

**Updating** · Replace only `PSP/GAME/WORDORBIT/EBOOT.PBP`. Keep the separate `PSP/WORDORBIT` folder. It holds both games' progress, hints and points, including balances imported from versions 2 and 3.

## Controls

| PSP button | Action |
| --- | --- |
| D-pad | Choose a mode or move around the keyboard |
| Cross (X) | Play or type the selected letter |
| Circle | Delete a letter, cancel an edit or close Help |
| START | Submit a word or begin the next round |
| SELECT | Return to the mode menu |
| Square | Open Help |
| Triangle | Spend one point on a hint |
| L or R | In Poople, select a position to edit when the entry is empty |
| L + R | Give up and switch to a new puzzle for one point, free at zero |

Each win earns one point. A hint reveals one letter and its position in Wordle, or the next word on a shortest path in Poople. In Poople, try **COOL → COOP → POOP**. Each submitted word must be in the dictionary.

## Build from source

The game is written in C. Python generates the dictionaries, letter shapes and PSP menu artwork from the included assets.

Use [PSPDEV](https://github.com/pspdev/pspdev/releases) with PSPSDK, GNU Make, Python 3 and a C compiler for the optional host tests. Set `PSPDEV` to your toolchain directory and add its `bin` folder to `PATH`. Check that `psp-gcc` and `psp-config` work in the same shell.

From the project directory on macOS or Linux, run

```sh
python3 -m venv .venv
. .venv/bin/activate
python3 -m pip install -r requirements.txt
make
```

The result is `EBOOT.PBP`. The release build used PSPDEV v20261203 and Pillow 13.0.0.

- `make test` runs the host tests and writes screen captures to `build/test/`. This target needs Python, Pillow, Make and a C compiler. It can run without PSPDEV.
- `make package` builds the game and writes `dist/Word-Orbit-4.0-PSP.zip` using an explicit list of three files.
- `make clean` removes PSP build products. Changes to dictionaries, artwork generation and fonts trigger regeneration on the next build.

### Project layout

| Files | Purpose |
| --- | --- |
| `main.c`, `draw.h` | PSP controls, sound, display and screens |
| `game.h`, `points.h` | Game rules, hints and recovery from interrupted saves |
| `generate.py`, `ladder.py` | Asset generation and shortest paths to POOP |
| `assets/` | Font and editable word lists |
| `tests.c` | Input, scoring, puzzle, save and upgrade tests |
| `package.py`, `INSTALL.txt` | Player ZIP and instructions |

## Credits

Word Orbit is an independent homebrew project. The word lists include four- and five-letter entries from [ENABLE](https://github.com/dolph/dictionary/blob/master/enable1.txt) by Alan Beale and M. Cooper. [Inter](https://github.com/google/fonts/tree/main/ofl/inter) is included under the [SIL Open Font License](assets/OFL.txt). See the [PSPSDK](licenses/PSPSDK.txt) and [Newlib](licenses/Newlib.txt) notices for the runtime components.
