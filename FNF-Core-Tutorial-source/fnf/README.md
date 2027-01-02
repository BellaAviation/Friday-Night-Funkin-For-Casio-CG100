# Main game and Tutorial

Use this `fnf/` project inside the [CG100 SDK](https://github.com/PointOfPressure/cg100-sdk/tree/4a7b07477658ed849ef498140f7137f6660fbaac). Run all commands from the SDK root. The complete source bundle already includes the required SDK files.

## Source guide

| File | Purpose |
|---|---|
| `src/main.c` | Title, navigation, options, controls and preferences |
| `src/tutorial.c` | Freeplay, built-in chart, play loop, scoring, results and records |
| `src/track.c`, `src/track.h` | Shared chart types and optional external track loader |
| `src/art.c`, `src/art.h`, `src/art.inc` | Compressed built-in artwork and decoder |
| `assets/compile.py` | Regenerates the artwork from the PNG sources |

Select Freeplay and press EXE on Tutorial. No additional files are required. The other song slots stay locked without compatible track files. The tutorial is silent and uses a 100 BPM visual beat. See [ART.md](ART.md) for the sources of the art.

| Direction | Menu | Game |
|---|---|---|
| Left | ← | 4 |
| Down | ↓ | 5 |
| Up | ↑ | 6 |
| Right | → | × |

EXE or OK pauses and resumes. While paused, AC retries. BACK leaves a round, returns one screen from menus, and exits at the title. On the results screen, EXE replays and BACK returns to Freeplay.

### Options

Motion controls beat effects and idle movement. Key Labels toggles the game binding hints. Under Controls, choose Menu or Game with left and right, and the direction with up and down. Press EXE or OK and tap a new key. BACK cancels. Reusing a key within a column swaps the two assignments. Changes take effect immediately and save to FNF.CFG when leaving Controls or Options. EXE, OK, BACK, HOME, ON and AC are reserved. AC in Controls or Reset Keys in Options restores both columns after confirmation.

### Timing and scoring

Tutorial follows the arrow timings in the supplied recording. All difficulties play the same chart. The largest accepted timing error is 200 ms on Easy, 166 ms on Normal, and 125 ms on Hard. The four timing grades split that interval into equal parts and award 350, 200, 100 or 50 points. A miss costs 10 points and breaks the combo. Stray presses near a target also cost points and health. Zero health stops the run.

Clear percentage counts Sick and Good judgments as a share of all player notes in the chart. The best score and best clear percentage for each difficulty are stored independently in `FNFTUT.SAV` for Tutorial. Timing windows, scoring and health are implementation choices.

## Rebuild and test

```sh
./sim.sh fnf
./check.sh fnf --strict
bash fnf/test/persistence.sh
bash fnf/test/gameplay.sh
```

The strict check requires the calculator toolchain. The output is `fnf/FNF.g3a`. The default build rejects add-ins of 2,000,000 bytes or more.

After changing a PNG, run `python3 fnf/assets/compile.py` to regenerate `src/art.inc` before rebuilding.
