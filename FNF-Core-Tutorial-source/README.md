# Friday Night Funkin’ for the Casio fx-CG100 and Graph Math+

This source package includes the current main game, menus, controls, scoring, save system and built-in **Tutorial**. The optional track loader remains available. The only bundled level is Tutorial.

![Title screen](fnf/assets/title.png)

## Play

Choose **Freeplay → Tutorial** with EXE or OK. Watch the left arrows and answer on the right. Hold the last blue arrow until its tail reaches the target. The silent 60.38-second round has 32 player notes and a perfect score of 11,200. Use ← and → in Freeplay to choose Easy, Normal or Hard.

### Controls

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

## Install

Build the project using the commands below. On a calculator with the MPM add-in menu, copy only `fnf/FNF.g3a` to the drive root in USB flash drive mode, eject and open FNF. Keep existing configuration and save files. Freeplay will detect any compatible track files already on the calculator.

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

The simulator can run without the calculator toolchain. The download script verifies the compiler archive and reuses an existing installation. The strict check produces **`fnf/FNF.g3a`** and rejects packages of 2,000,000 bytes or more. The tests cover full combos, broken holds, remapping, retry and record persistence.

## Project layout

| Path | Contents |
|---|---|
| `fnf/src/` | Menus, controls, Tutorial chart, external track loader, gameplay and scoring |
| `fnf/assets/` | Launcher icons, backgrounds, lettering and stage poses |
| `fnf/test/` | Simulator inputs, reference frame, gameplay and persistence tests |
| `lib/`, `sim/`, `tools/` | SDK library, simulator and build utilities |

## Credits

- [Funkin’ Crew](https://github.com/FunkinCrew/Funkin) created the original game. This unofficial project uses artwork adapted from supplied screenshots and video. See the [artwork notes](fnf/ART.md).
- The bundled SDK files come from [PointOfPressure/cg100-sdk at 4a7b074](https://github.com/PointOfPressure/cg100-sdk/tree/4a7b07477658ed849ef498140f7137f6660fbaac). See [NOTICE.md](NOTICE.md), [LICENSE](LICENSE) and [COPYING](COPYING) for SDK credits and license terms.
