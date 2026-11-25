# MegaMan64Recompiled — Definitive

[![Latest release](https://img.shields.io/github/v/release/FilipeZuca/MegaMan64Recompiled-Definitive?include_prereleases&label=release)](https://github.com/FilipeZuca/MegaMan64Recompiled-Definitive/releases/latest)
[![Downloads](https://img.shields.io/github/downloads/FilipeZuca/MegaMan64Recompiled-Definitive/total)](https://github.com/FilipeZuca/MegaMan64Recompiled-Definitive/releases)
[![License: GPL v3](https://img.shields.io/badge/license-GPLv3-blue)](LICENSE)
![Platform: Windows](https://img.shields.io/badge/platform-Windows-lightgrey)

**Mega Man 64** on PC with modern controls, a free first and third person camera, aiming, lock-on, widescreen, an HD
texture pack and working mods. A fork of [MegaMan64Recompiled](https://github.com/MegaMan64Recomp/MegaMan64Recompiled),
the native PC port made with [N64: Recompiled](https://github.com/N64Recomp/N64Recomp).

### [Download the latest release](https://github.com/FilipeZuca/MegaMan64Recompiled-Definitive/releases/latest)

**This repository and its releases do not contain the game. To play, you need a dump of your own Mega Man 64
cartridge (North American version).**

> **Beta.** Everything was tested piece by piece, but the game has not been played start to finish with it yet.
> Expect bugs: see [Known issues](#known-issues) and [how to report one](#reporting-a-problem).

## Table of contents

- [System requirements](#system-requirements)
- [How to install](#how-to-install)
- [Features](#features)
- [Controls](#controls)
- [HD texture pack](#hd-texture-pack)
- [FAQ](#faq)
- [Known issues](#known-issues)
- [Reporting a problem](#reporting-a-problem)
- [Building](#building)
- [Credits](#credits)

## System requirements

- Windows 10 or 11, 64-bit, with a CPU that supports SSE4.1.
- A GPU with Direct3D 12 (Shader Model 6) or Vulkan 1.2. If the game crashes on startup, update your graphics driver
  first.
- A dump of your own Mega Man 64 cartridge, North American (US) version.

## How to install

1. From the [latest release](https://github.com/FilipeZuca/MegaMan64Recompiled-Definitive/releases/latest), download
   the `-windows.zip` and, for HD textures, `mm64_hd_textures.rtz`.
2. Extract the zip to a folder of its own.
3. Run `MegaMan64Recompiled.exe` and, in the launcher, choose your game dump.
4. HD textures: **drag `mm64_hd_textures.rtz` onto the game window** while you are still in the launcher (mods can't be
   installed once the game has started), or use **Mods → Install Mods**, or copy the file into the `mods` folder. The
   pack starts on.

Coming from the original MegaMan64Recompiled? See [the FAQ](#i-already-play-the-original-port-what-happens-to-my-saves).

## Features

### An edition, not a mod
The changes are built into the game instead of shipping as a `.nrm` mod, because they need the C++ runtime (controller
handling, menus, options) and hooks in the middle of game functions. To play like the base port, set **Options →
General → Definitive Features** to **Off** (it switches live): the game's own camera, controls and button icons come
back, while the graphics fixes and mod support stay.

### Modern controls
- One job per button, for DualSense, DualShock, Xbox controllers and keyboard/mouse, all rebindable.
- Button icons drawn like your controller (white PS5 style, classic colored PlayStation symbols, Xbox, keyboard), in
  high resolution, switching as soon as you change device.
- On-screen button hints on the pause and inventory menus, the title and save screens, shops, maps and dialogue boxes
  (work in progress: not every screen has them yet).

### Camera, aiming and lock-on
- Free camera in third person that stops at walls (dungeon walls included) and before large enemies, and a first
  person view with its own arm and buster that can stand right against a wall without cutting it open. Swap with
  L3 + R3 (LS + RS on Xbox, C on keyboard). The camera distance button cycles near, normal and far.
- With the modern camera the game no longer cuts away the walls next to the camera in dungeons.
- Over-the-shoulder aim with a crosshair; Mega Man raises the buster and walks or strafes while aiming, and shots go
  where the crosshair points. A light aim assist slows the crosshair over enemies but never moves the view by itself.
- A hit marker shows when a shot lands.
- Lock-on in both views aims at the parts of an enemy that take damage and can switch between them (flick the
  camera stick); it only picks enemies on screen. In first person the stick still fine-tunes the aim around the
  target.

### Movement
- Dodge in the direction you push, sprint (with a camera pull-in and a light vignette), smooth stick turning.
- Dropped zenny and energy are pulled to Mega Man from further away.

### Interface
- Interaction dots only near things you can use, larger on what the camera points at; people you already talked to
  fade.
- A "continue" button in dialogue boxes, drawn for your device.

### Graphics and widescreen
- 3x draw distance with remapped fog, the sky at infinity, exact terrain placement at high resolution (no cracks) and
  a texture filter option, including point-sampled terrain.
- Widescreen: the title, Load Data and pause screens fill the sides instead of showing black bars.
- High frame rate and resolution options from the base port (Options → Graphics).

### Mods
The base port's mod menu looked for another game's mods, so nothing could be installed. Code mods (`.nrm`) and RT64
texture packs (`.rtz`) now load and can be turned on or off in the Mods menu, texture packs even while playing.

## Controls

| Action | DualSense | Xbox | Keyboard / mouse |
|---|---|---|---|
| Jump · Interact · Dodge | ✕ · ○ · □ | A · B · X | Space · E · Q |
| Fire · Special weapon | R2 · R1 | RT · RB | Left click · Middle click / R |
| Aim · Strafe (hold) | L2 · L1 | LT · LB | Right click · — |
| Lock-on | R3 | RS | F |
| Sprint | L3 (toggle) | LS (toggle) | Shift (hold) |
| First / third person | L3 + R3 | LS + RS | C |
| Camera distance · Map · Pause | Create · △ · Options | View · Y · Menu | V · M / Tab · Enter |
| Menus: confirm · back · page · reset | ○ · ✕ · L1/R1 · △ | B · A · LB/RB · Y | Space/E · Backspace · Q/R · Tab |
| Dialogue: advance · skip ahead | ○ · □ (hold to keep skipping) | B · X (hold) | Space/E · Backspace |
| HD texture pack on/off (compare) | — | — | F8 |

Shops and the dungeon map use the menu buttons too; on the dungeon map the stick moves the view like a camera.
Everything can be rebound in the controls menu.

Options added by this edition: **Definitive Features** (on / off), **Modern Camera** (off / third / first person),
**Field of View**, **First Person Strafe**, **Fog** (off / subtle) and **Texture Filter** (three-point / bilinear /
sharp ground).

## HD texture pack

`mm64_hd_textures.rtz` replaces the game's textures with versions upscaled 4x using the [4x-Textures-GTAV-rgt-s-dither](https://openmodeldb.info/models/4x-Textures-GTAV-rgt-s-dither) model
by Phips (CC-BY-4.0). The dialogue font and the title menu text are sharpened without AI, and the title background is
extended to 16:9.

- Turn it on or off in the **Mods** menu, or press **F8** while playing to compare (F8 flips the same switch, so the
  choice is saved).
- To update it, install the new `.rtz` the same way and confirm replacing the old one.

## FAQ

#### Where are my saves and settings?
In `%LOCALAPPDATA%\MegaMan64Recompiled` (paste it in the Explorer address bar): saves in `saves`, settings in the
`.json` files, mods in `mods`. In [portable mode](#can-the-game-keep-its-saves-in-its-own-folder) they are in the game's
folder instead.

#### How do I update without losing my save?
Extract the new release over the old folder, or to a new one. Saves live in `%LOCALAPPDATA%\MegaMan64Recompiled`, not in
the game folder, so they stay. In portable mode, copy the `saves` folder to the new copy first. Making a backup of
`saves` before any update never hurts.

#### Can the game keep its saves in its own folder?
Yes, this is called portable mode. In the game folder, next to `MegaMan64Recompiled.exe`, create an empty text file
named `portable.txt`. From then on saves, settings and mods are stored in the game folder instead of
`%LOCALAPPDATA%`, so you can move or back up the whole folder at once, and it stays apart from the original port.

If you open the game from a shortcut, the shortcut's "Start in" field must be the game folder, or the game won't find
`portable.txt`.

#### I already play the original port. What happens to my saves?
Both use the same folder (`%LOCALAPPDATA%\MegaMan64Recompiled`), so your saves carry over, and so does your saved button
layout. To get this edition's controls, open **Options → Controls** and reset to the defaults. Use portable mode to keep
the two apart.

#### Which version of the game do I need?
The North American (US) Nintendo 64 version. Other regions aren't supported, and the launcher won't accept a dump that
doesn't match. `.z64`, `.n64` and `.v64` dumps all work.

#### Can I play it like the original?
Yes: **Options → General → Definitive Features: Off**. See [An edition, not a mod](#an-edition-not-a-mod).

#### How do I install other mods?
Same as the HD pack: drag the `.nrm` or `.rtz` onto the window in the launcher, use **Mods → Install Mods**, or copy it
into the `mods` folder.

## Known issues

Not yet played from a new save to the end, so expect more. This list is kept current: fixed items leave it (and go to
the [CHANGELOG](CHANGELOG.md)), new ones are added.

Controls and menus
- Dodge: the animation is always the side hop, and the start of the dodge may still feel off (being checked).
- Yes/No choices in dialogue: not yet confirmed that the choice can always be changed, in both views; the button icon
  can be missing in that box.
- Some enemies can't be locked on.
- Options menu with the modern camera on: the first Esc frees the mouse and the second opens the menu; the first click
  after opening it is sometimes ignored.
- The on-screen button hints show the default layout, not remapped buttons.
- No aim assist on the third person free aim (only while holding aim).

Camera and view
- Third person: right next to a large enemy (like the tank) the camera can end up behind it.
- First person: walking along corridors the view can shift a little (the eye is smoothed against the steps of
  diagonal walls). In town some walls and backgrounds can go missing (the game's own culling was made for a narrower
  view).
- First person: the arm floats in the air while firing.
- Fog differs between first person (off or subtle) and third person (the game's own) in dungeons.

Graphics
- Models switch to their lower detail versions close to the camera (visible pop-in); some ground textures sharpen only
  up close.
- Automatic dungeon doors briefly show geometry during their transition, in both views.
- Faint light lines can show on the ground in a few places (sub-pixel gaps between terrain pieces).
- The sky moves in small steps at high frame rates (it is drawn as 2D rectangles that RT64 doesn't interpolate).
- A thin blue line crosses the sky in the intro.
- Some cutscenes have backgrounds made for 4:3 that don't cover a widescreen view (for example a red background).
- Tutorial sea cutscene: the sea doesn't reach the horizon in every shot.
- The shadow of a robot enemy is cut off.
- HD pack: the HUD (LIFE, ZENNY, TIME), weapon titles and some menu text are still blurry.

Other
- The dungeon map only reveals walls Mega Man passes very close to.
- Occasional short audio stutters.
- A crash during an actor animation was seen once; please report it if it happens to you.

## Reporting a problem

Open an issue in the [Issues tab](https://github.com/FilipeZuca/MegaMan64Recompiled-Definitive/issues) and include:
- the release version, your controller (or keyboard/mouse) and your GPU;
- where it happens and the steps to make it happen again;
- a screenshot or a short video;
- whether it also happens with **Definitive Features: Off** or with the HD pack off (F8).

## Building

See [BUILDING.md](BUILDING.md): Windows with Visual Studio 2022 and LLVM 18 or 19.1.3, plus how the project is
organized and the development tools.

## Credits

- [MegaMan64Recompiled](https://github.com/MegaMan64Recomp/MegaMan64Recompiled) by the MegaMan64Recomp team
  (RaieFox and contributors), the base of this fork, and its
  [decompilation](https://github.com/MegaMan64Recomp/MegaMan64Decomp).
- [randygil](https://github.com/randygil): mouse camera and terrain seam work
  ([#20](https://github.com/MegaMan64Recomp/MegaMan64Recompiled/pull/20),
  [#21](https://github.com/MegaMan64Recomp/MegaMan64Recompiled/pull/21)) this fork builds on.
- [Zelda64Recomp](https://github.com/Zelda64Recomp/Zelda64Recomp), whose runtime and menus the port derives from.
- [N64Recomp](https://github.com/N64Recomp/N64Recomp) and [N64ModernRuntime](https://github.com/N64Recomp/N64ModernRuntime)
  by Wiseguy, [RT64](https://github.com/rt64/rt64), [RmlUi](https://github.com/mikke89/RmlUi),
  [lunasvg](https://github.com/sammycage/lunasvg) and [FreeType](https://freetype.org/).
- HD textures upscaled with [4x-Textures-GTAV-rgt-s-dither](https://openmodeldb.info/models/4x-Textures-GTAV-rgt-s-dither)
  by Phips (CC-BY-4.0).
- Fork changes by akuz, developed with Claude (Anthropic).

Licensed under the [GNU GPL v3](LICENSE), like the original. Mega Man is a trademark of Capcom; this project is not
affiliated with Capcom.
