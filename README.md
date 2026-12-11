# AlphaCraft

Minecraft Alpha 1.1.2_01, recreated for the original Nintendo 3DS. Built on a fork of [Craftus Reloaded](https://github.com/RSDuck/craftus_reloaded) by RSDuck.

Not affiliated with Mojang or Microsoft. No Mojang assets are in this repo: the textures, sounds and music are free assets from [VoxeLibre](https://git.minetest.land/VoxeLibre/VoxeLibre).

## What's in it

- **Alpha 1.1.2_01's blocks,** with Minecraft's block IDs.
- **Alpha terrain:** hills, cliffs and overhangs, oceans at sea level 64, sand and gravel beaches, caves with lava below y = 10, and trees. Worlds generate as you explore.
- **Seeds:** enter a number or any text when creating a world, or leave it blank for a random one.
- **Alpha's look:** drifting world-anchored clouds, Fast-style leaves, matched sky and fog.
- **Sound:** digging and footsteps per block material, menu clicks, background music.
- **A loading screen** that waits until the visible world is fully built, so nothing pops in.
- **Creative inventory** with 50 Alpha blocks.

Non-cube blocks (torches, flowers, rails, doors and so on) are still drawn as full cubes.

## Layout

```
source/              Craftus engine: rendering, input, audio, saving, 3DS glue
source/core/         Pure game logic (physics, noise, world generation). No <3ds.h>, so it builds and tests on a PC
source/core/alpha/   Alpha world generation, in steps: Noise, Shape, Surface, Caves
tests/               Unit tests for source/core (Unity framework), run on a PC
romfs/               Textures, sounds and music packed into the .3dsx
.githooks/           Pre-commit check that only the free asset set gets committed
```

## Build and run

Needs [devkitPro](https://devkitpro.org/wiki/Getting_Started) with the `3ds-dev` group and `3ds-libvorbisidec` (pacman pulls in `3ds-libogg`).

```
make
```

That produces `AlphaCraft.3dsx`.

On Windows, `run.cmd` does everything in one go: it runs the unit tests, builds, and launches the game in [Azahar](https://azahar-emu.org/) if Azahar sits in a folder next to this repo.

```
.\run.cmd              # tests, build, launch
.\run.cmd -TestsOnly   # unit tests only
.\run.cmd -SkipTests   # build and launch
.\run.cmd -NoRun       # tests and build
.\run.cmd -Clean       # clean rebuild
```

In VS Code, Ctrl+Shift+B runs the same thing.

### Unit tests

Needs CMake 3.16+ and a C compiler (gcc, clang, or `zig cc`).

```
cmake -S . -B build-host
cmake --build build-host
ctest --test-dir build-host --output-on-failure
```

Tests build with `-fsanitize=undefined` to catch integer overflow and other undefined behavior.

### Playing

- **Emulator:** in Azahar, File > Load File > `AlphaCraft.3dsx`. Turn New 3DS mode off to match an original 3DS.
- **3DS:** needs custom firmware and the Homebrew Launcher. Copy `AlphaCraft.3dsx` to `sdmc:/3ds/`, or open the Homebrew Launcher, press Y and run `3dslink AlphaCraft.3dsx`. Test on real hardware often: the emulator is faster than an original 3DS and hides slowdowns.

Saves live in `sdmc:/alphacraft/`.

## Contributing

Turn on the asset check once per clone:

```
git config core.hooksPath .githooks
```

It blocks commits that put anything other than the free asset set under `romfs/textures`, `romfs/sounds` or `romfs/licenses`, and any `.zip`. Please don't commit Mojang's assets or texture packs you don't have the rights to.

## Licenses and credits

- **Code:** MIT, see [`license`](license). AlphaCraft by Anthony Clemens, based on Craftus Reloaded by Kemal Afzal (RSDuck).
- **World generation** (`source/core/alpha/`, `source/core/AlphaPort.c`): a port of [Modern Beta](https://github.com/b3spectacled/modern-beta-fabric) by B3spectacled, MIT, see [`source/core/alpha/LICENSE-modern-beta`](source/core/alpha/LICENSE-modern-beta). It reproduces Minecraft's original generation algorithm.
- **Block textures, sounds and music:** from VoxeLibre, under Creative Commons (mostly CC BY-SA 3.0 and 4.0, some CC BY and CC0). Textures are based on Pixel Perfection by XSSheep. Every author and license is in [`romfs/licenses/voxelibre/`](romfs/licenses/voxelibre/).
- **GUI, font and player textures:** XSSheep, CC BY-SA, from Craftus Reloaded.
- **Libraries** in `dependencies/` keep their own licenses, collected in [`romfs/licenses.txt`](romfs/licenses.txt).
