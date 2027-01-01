# Friday Night Funkin’ — CG100 Edition

A fan-made rhythm game for the **Casio fx-CG100 and Graph Math+**, written in C with the [CG100 SDK](https://github.com/PointOfPressure/cg100-sdk). Play the 60-second Tutorial, follow the coach’s arrows and finish with a sustained note.

![Title screen](fnf/assets/title.png)

## Play

Open **Freeplay → Tutorial** with EXE or OK. Watch the left side and play the arrows on the right as they reach their targets. The Tutorial has 23 demonstration cues and 32 player notes. The three difficulties share the same chart and use different timing windows.

| Direction | Menu | Game |
|---|---|---|
| Left | ← | 4 |
| Down | ↓ | 5 |
| Up | ↑ | 6 |
| Right | → | × |

- **EXE / OK** selects, pauses, resumes or replays. **BACK** returns one screen and quits at the title.
- **AC** opens the key test in Freeplay or retries a paused run.
- **Options → Controls** lets you remap each column separately. Press EXE and then a replacement key. Selecting a key already in the same column swaps the two bindings. BACK saves when you leave.
- **Motion** and **Key Labels** control visual cues. Settings and personal bests are saved in `FNF.CFG` and `FNFTUT.SAV`.

Only Tutorial is playable. The current build is silent and uses a visual beat cue. It has been tested in the SDK simulator. Physical calculator performance remains unverified.

## Install

The calculator needs the MPM add-in menu. Connect in USB flash drive mode, copy the built `FNF.g3a` to the drive root, eject safely and open FNF in MPM. All artwork is embedded.

## Build and test

This repository includes the required SDK sources, simulator and tests. Use Linux x86-64 or WSL with Bash, GCC, binutils, CMake, Make, Python 3 with Pillow, libpng, curl and xz. Run the following commands from the repository root. The first line restores script permissions after a browser upload.

```sh
chmod +x build.sh check.sh sim.sh tools/*.sh
./sim.sh fnf
export CG100_TOOLCHAIN="${CG100_TOOLCHAIN:-$PWD/../toolchain}"
./tools/get-toolchain.sh "$CG100_TOOLCHAIN"
./check.sh fnf --strict
bash fnf/test/persistence.sh
bash fnf/test/gameplay.sh
```

The simulator can run without the calculator toolchain. The download script verifies the compiler archive and reuses an existing installation. The strict check produces **`fnf/FNF.g3a`** and rejects packages of 2,000,000 bytes or more. A perfect scripted run scores 11,200 points.

## Project layout

| Path | Contents |
|---|---|
| `fnf/src/` | Menus, controls, Tutorial chart, gameplay and scoring |
| `fnf/assets/` | Launcher icons, backgrounds, lettering and stage poses |
| `fnf/test/` | Simulator inputs, reference frame, gameplay and persistence tests |
| `lib/`, `sim/`, `tools/` | SDK library, simulator and build utilities |

## Credits

- [Funkin’ Crew](https://github.com/FunkinCrew/Funkin) created the original game. This unofficial project uses artwork adapted from supplied screenshots and video. See the [artwork notes](fnf/ART.md).
- The bundled SDK files come from [PointOfPressure/cg100-sdk at 4a7b074](https://github.com/PointOfPressure/cg100-sdk/tree/4a7b07477658ed849ef498140f7137f6660fbaac). See [NOTICE.md](NOTICE.md), [LICENSE](LICENSE) and [COPYING](COPYING) for SDK credits and license terms.
