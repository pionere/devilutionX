# DevilutionX (Diablo 1) for PlayStation Portable

## Installation

Installation instructions can be found on the [Installing](/docs/installing.md) page.

## Building from Source

Install the [PSPDEV](https://pspdev.github.io/) toolchain, then run:

```bash
cmake -S. -Bbuild -DCMAKE_TOOLCHAIN_FILE=${PSPDEV}/psp/share/pspdev.cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build -j $(getconf _NPROCESSORS_ONLN)
```

`EBOOT.PBP` will be generated in the build folder.

### ARK-5

On ARK-5, set **Extra RAM** (high memory) to **Force Max** in the ARK-5 settings before playing.
With extra RAM off, the game runs out of memory and crashes on the loading screen after you pick a character.
Force 16 may also be enough. Leave it off for retail games that use cheat plugins.

## Usage

Launch DevilutionX from the Game menu of the PSP.

## Multiplayer
 - Not supported
