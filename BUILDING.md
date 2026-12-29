# Building Guide

The US Mega Man 64 ROM is required and is not included (`.z64`, big endian, SHA-1
`f24fe0aff01aec018e2dd558ec4f076cf328129f`). It is used to generate the code and is later selected in the launcher.

## 1. Clone with submodules

```bash
git clone --recurse-submodules <this repository>
# If the repository was cloned without --recurse-submodules:
git submodule update --init --recursive
```

## 2. Install dependencies

### Windows
- [Visual Studio 2022](https://visualstudio.microsoft.com/downloads/) with: Desktop development with C++, C++ Clang
  Compiler for Windows, C++ CMake tools for Windows.
- [LLVM](https://github.com/llvm/llvm-project/releases) 18 or 19.1.3 (the version the original project's CI uses),
  installed to `C:\Program Files\LLVM` (or pass `-Llvm`). It compiles the MIPS patches: Visual Studio's clang has no
  MIPS target, and LLVM 19.1.0 miscompiles MIPS.

### Linux
For Ubuntu (use the equivalent packages on other distributions):

```bash
sudo apt-get install cmake ninja-build libsdl2-dev libgtk-3-dev lld llvm clang
```

## 3. Place the ROM

Copy the ROM to the repository root as `MegaMan64.us.rev1.z64`.

## 4. Generate the C code

Build [N64Recomp](https://github.com/N64Recomp/N64Recomp) (targets `N64RecompCLI` and `RSPRecomp`, see its README) and
copy `N64Recomp` and `RSPRecomp` to the repository root. Then, from the root:

```bash
./N64Recomp us.rev1.toml
./RSPRecomp aspMain.us.rev1.toml
```

Run this again whenever `us.rev1.toml` changes.

## 5. Build

### Windows (build script)

```bash
powershell -ExecutionPolicy Bypass -File tools/build-windows.ps1 -Stage recomp,game
```

The script loads the Visual Studio environment, runs step 4 (`recomp`) and builds into `cmake-build/` (`game`). Add `tools`
and `-N64Recomp <path to its checkout>` to build N64Recomp too. After changes in `patches/` or `src/` only,
`-Stage game` is enough.

### CMake

```bash
cmake -S . -B build-cmake -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++
cmake --build build-cmake --target MegaMan64Recompiled
```

On Windows add `-DPATCHES_C_COMPILER=<LLVM 18>\clang.exe -DPATCHES_LD=<LLVM 18>\ld.lld.exe` and use `clang-cl` as the
C/C++ compiler (the script above shows the full set of flags).

## 6. Run

Run `MegaMan64Recompiled` from a folder that also has `assets/` (copy it next to the executable, or run from the
repository root) and select the same ROM in the launcher.

## Optional mods

```bash
powershell -ExecutionPolicy Bypass -File mods/build.ps1 -Mod quick-continue -ModTool <RecompModTool.exe>
```

`RecompModTool` is built with N64Recomp. Copy the resulting `.nrm` from `mods/quick-continue/build/` into the game's
`mods/` folder and enable it in the mods menu.

## Project structure

| Path | Contents |
|---|---|
| `patches/` | C compiled to MIPS that replaces game functions (`RECOMP_PATCH`): camera, aim and input in `mouse_camera.c`, sprint in `sprint.c`, frame building in `gfx_patches.c`, terrain in `terrain_seams.c`, 3D trees in `terrain_trees.c` and `terrain_palms.c` |
| `us.rev1.toml` | Recompiler config: hooks that run C++ at given game addresses, instruction replacements |
| `src/` | C++ runtime: input and bindings, config, menus, and the `recomp_*` functions the patches call |
| `assets/` | Menu documents (RmlUi) |
| `mods/` | Optional `.nrm` mods |
| `tools/` | Windows build script and the live debugging toolkit (`tools/re/`) |

Changes can be applied in three ways, from least to most invasive: a **mod hook** (`RECOMP_HOOK`, coexists with other mods),
a **toml hook** (C++ before an instruction), a **patch** (whole function). C++ functions are exposed to patches in four
places: an address in `patches/syms.ld`, the `extern "C"` function, `REGISTER_FUNC` in `src/main/main.cpp` and
`DECLARE_FUNC` in the patch header.

Game conventions: 12-bit angles (`0x1000` = 360°), **+Y points down**, positive pitch looks down, game logic at 30 Hz
with RT64 interpolating to the display rate.

## Development workflow

- **Live tuning.** Tunable values are globals (`gFocusRange`, `gAimFriction`, `gDbgForceMode`...) that
  `tools/re/poke.py NAME VALUE` writes to the running game, so values can be compared without rebuilding.
- **Measurement.** `tools/re/` reads RAM through `patches/patches.map`: `peek.py`, simulated input (`btnscan.py`,
  `gDbgPadOn`), screenshots (`fastshot.py`), per-frame traces, and `rec.py`, which saves the last 15 seconds of video and
  state when F9 is pressed. Run them from `tools/re/` with Python 3 and Pillow.
- **Matching builds.** `patches.map` always describes the latest build. Install that build before writing to the game.
- **Comments** explain the reason for a change and how each value was measured.

## Contributing

- Keep changes small and limited to one behavior, controlled by a live switch where possible.
- Prefer hooks over patches.
- Do not rename symbols from the decompilation.
- Do not add game data to the repository.
