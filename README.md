# MegaMan64Recompiled — Definitive

[![Latest release](https://img.shields.io/github/v/release/FilipeZuca/MegaMan64Recompiled-Definitive?include_prereleases&label=release)](https://github.com/FilipeZuca/MegaMan64Recompiled-Definitive/releases)
[![Downloads](https://img.shields.io/github/downloads/FilipeZuca/MegaMan64Recompiled-Definitive/total)](https://github.com/FilipeZuca/MegaMan64Recompiled-Definitive/releases)
[![License: GPL v3](https://img.shields.io/badge/license-GPLv3-blue)](LICENSE)
![Platform: Windows](https://img.shields.io/badge/platform-Windows-lightgrey)

A fork of [MegaMan64Recompiled](https://github.com/MegaMan64Recomp/MegaMan64Recompiled), the native PC port of Mega Man 64
made with [N64: Recompiled](https://github.com/N64Recomp/N64Recomp). It adds a free camera, a first-person mode, modern
aiming and controls, full widescreen support, an HD texture pack and optional graphics effects.

<p align="center"><img src="docs/images/hero.gif" width="800" alt="Mega Man running across a field toward a tank with the free camera"></p>

**[Download](https://github.com/FilipeZuca/MegaMan64Recompiled-Definitive/releases)** ·
**[Installation](#installation)** · **[Controls](#controls)** · **[FAQ](#faq)** · **[Known issues](#known-issues)** ·
**[Changelog](CHANGELOG.md)**

> [!IMPORTANT]
> This project does not include game assets. A dump of the North American version of Mega Man 64 is required.

> [!NOTE]
> This is beta software. It has not been tested in a complete playthrough. See [Known issues](#known-issues).

## Features

### Camera and aiming

The camera is controlled with the right stick or the mouse. Holding the aim button switches to an over-the-shoulder view in
which shots follow the crosshair. Lock-on targets the parts of an enemy that take damage.

| Free camera | Over-the-shoulder aim |
|---|---|
| <img src="docs/images/free-camera.gif" width="380" alt="Running through the city with the free camera"> | <img src="docs/images/aim.jpg" width="380" alt="Mega Man aiming the buster over the shoulder"> |

### First person

First person can be toggled at any time with L3 + R3 (LS + RS on Xbox, C on keyboard). Aiming, lock-on and strafing work in
both views.

<p align="center"><img src="docs/images/first-person.gif" width="640" alt="Shooting two Reaverbots in first person"></p>

### HD texture pack

An optional download with more than 26,000 textures upscaled to 4x, and some to 8x. It can be toggled during gameplay with
F8.

<p align="center"><img src="docs/images/hd-textures.jpg" alt="The same place with the original textures and with the HD texture pack"></p>

### Graphics effects

Available in **Options → Graphics** and disabled by default:

| Option | Values | Description |
|---|---|---|
| Ambient Occlusion | Off / Low / High | Darkens corners and contact points |
| Shadows | Off / Low / High | Characters, enemies and objects cast shadows with their actual shape |
| Cloud Shadows | Off / Low / High | Moving cloud shadows in outdoor areas |
| Water | Off / Low / High | Waves, reflections and foam on the lake and the sea |
| Global Illumination | Off / Low / High | Indirect light and surface relief |
| Bloom | Off / Low / High | Glow around bright areas |
| Depth of Field | Off / Cutscenes / Always | Blurs the distance |
| 3D Trees | Off / On | Replaces the flat trees with 3D models |

**See Game** (V, or Y / △) reduces the settings menu to a side panel to preview changes during gameplay.

<p align="center"><img src="docs/images/graphics-effects.jpg" alt="The lake and the city with the effects off and on"></p>

<p align="center"><img src="docs/images/3d-trees.jpg" alt="The same place with 3D Trees off and on"></p>

### Button icons

Button icons match the active input device (DualSense, DualShock, Xbox or keyboard) and update when it changes.

<p align="center"><img src="docs/images/button-icons.png" width="720" alt="Button icons for DualSense, DualShock, Xbox and keyboard"></p>

### Widescreen

Widescreen support covers gameplay as well as the title, Load Data and pause screens.

| Title | Load Data |
|---|---|
| <img src="docs/images/title-widescreen.jpg" width="380" alt="Title screen in widescreen"> | <img src="docs/images/load-data-widescreen.jpg" width="380" alt="Load Data screen in widescreen"> |

### Other features

- **Movement:** directional dodge, sprint, and a longer pickup range for zenny and energy.
- **Rendering:** 3x draw distance, high resolutions and frame rates, and no gaps between terrain tiles.
- **Mods:** support for code mods (`.nrm`) and texture packs (`.rtz`) through the Mods menu.
- **Stage select:** a debug menu that opens any cutscene, map, dungeon or boss without affecting the save file. To enable
  it, close the game, set `"debug_mode": true` in `general.json` and open **Options → Debug**.
- **Original gameplay:** the **Gameplay** option in **Options → General** restores the movement, camera, buttons and combat
  of the original game, or enables each addition separately. Graphics effects and mods remain active.

## Installation

**Requirements:** Windows 10 or 11 (64-bit), a CPU with SSE4.1, and a GPU with support for Direct3D 12 (Shader Model 6) or
Vulkan 1.2.

1. Download the `-windows.zip` file from the
   [latest release](https://github.com/FilipeZuca/MegaMan64Recompiled-Definitive/releases) and extract it to a new folder.
2. Run `MegaMan64Recompiled.exe`, click **Select ROM** and select the game dump (`.z64`, `.n64` or `.v64`).
3. Optional: download `mm64_hd_textures.rtz` and drag it onto the launcher window before starting the game. It can also be
   installed through **Mods → Install Mods** or copied to the `mods` folder.
4. Click **Start game**.

If the game crashes on startup, update the graphics driver.

To update, extract the new release over the existing folder. Saves and settings are not part of the archive and are
preserved. When updating from v0.1.0 or the original port, see
[Transferring saves](#how-do-i-transfer-saves-from-v010-or-the-original-port).

## Controls

| Action | DualSense | Xbox | Keyboard / mouse |
|---|---|---|---|
| Jump · Interact · Dodge | ✕ · ○ · □ | A · B · X | Space · E · Q |
| Fire · Special weapon | R2 · R1 | RT · RB | Left click · Middle click / R |
| Aim · Strafe (hold) | L2 · L1 | LT · LB | Right click · — |
| Lock-on | R3 | RS | F |
| Sprint | L3 (press once) | LS (press once) | Shift (hold) |
| First / third person | L3 + R3 | LS + RS | C |
| Camera distance · Map · Pause | Create · △ · Options | View · Y · Menu | V · M / Tab · Enter |
| Menus: confirm · back · page · reset | ○ · ✕ · L1/R1 · △ | B · A · LB/RB · Y | Space/E · Q · R · Tab |
| Dialogue: advance · skip ahead | ○ · □ (hold to keep skipping) | B · X (hold) | Space/E · Space/Backspace (hold) |
| HD texture pack on/off (compare) | — | — | F8 |

Shops and the dungeon map also use the menu buttons. On the dungeon map, the stick moves the view.
All of these except F8 can be remapped in **Options → Controls**. First / third person is listed there as **Swap View**;
L3 + R3 is a shortcut that presses **Sprint** and **Lock-On** together.

Additional options in **Options → General**:

| Option | Values | Description |
|---|---|---|
| Gameplay | Modern / Original / Custom | **Original** plays as the original game; **Custom** sets each of the options below separately, except Camera View |
| Movement | Modern / Original | **Modern** walks where the stick points; **Original** turns Mega Man in place and uses the original camera |
| Sprint, Dodge, Aim & Lock-On, Item Magnet | On / Off | Aim & Lock-On requires **Modern** movement; Sprint and Dodge require the **Modern** button layout |
| Button Layout | Modern / Classic | **Classic** is the fixed layout of the original game and ignores the remapped buttons |
| Camera View | Third Person / First Person | Requires **Modern** movement |

**Field of View**, **First Person Strafe** and **Fog** (Off / Subtle) are in the same menu. **Texture Filter** (Three-Point /
Bilinear / Sharp Ground) is in **Options → Graphics**.

## FAQ

#### How do I transfer saves from v0.1.0 or the original port?
Copy the `saves` folder from `%LOCALAPPDATA%\MegaMan64Recompiled` to the new game folder. Do not copy the configuration
files, as they would override the default button layout of this version.

#### Where are saves and settings stored?
In the game folder: saves in `saves`, mods in `mods` and settings in the `.json` files. This is enabled by the
`portable.txt` file included in the release. If the file is deleted, the game uses `%LOCALAPPDATA%\MegaMan64Recompiled`,
which is shared with the original port.

When the game is started from a shortcut, its "Start in" field must point to the game folder.

#### Which version of the game is supported?
Only the North American (US) Nintendo 64 version.

#### Why does the launcher display v0.9.1?
It is the version of the port this fork is based on. Mods use it to check compatibility.

#### Why does Windows display a SmartScreen warning?
The executable is not signed. If it was downloaded from this repository, select **More info → Run anyway**.

#### Is there a Linux or Steam Deck version?
Not at this time. Releases are available for Windows only.

#### How was the HD texture pack made?
The textures were upscaled with the AI model
[4x-Textures-GTAV-rgt-s-dither](https://openmodeldb.info/models/4x-Textures-GTAV-rgt-s-dither) by Phips (CC-BY-4.0). The
dialogue font and the title menu text were sharpened without AI, and the title background was extended to 16:9.

## Known issues

Fixed issues are listed in the [changelog](CHANGELOG.md).

<details>
<summary><b>Show the full list</b></summary>

**Controls and menus**

- Dodge always uses the side-hop animation, regardless of direction.
- Yes/No dialogue boxes: the button icon can be missing, and changing the selection has not been verified in every case.
- Some enemies cannot be locked on to.
- With the modern camera enabled, the first press of Esc releases the mouse and the second opens the settings menu. The
  first click after opening it is sometimes ignored.
- Button icons inside the text of the original game show the default layout instead of remapped buttons.
- The "Skip" hint of a cutscene is drawn over the settings menu.
- Free aim in third person has no aim assist unless the aim button is held.

**Camera**

- Third person: next to a large enemy, the camera can be placed behind it.
- First person: some walls and backgrounds in town can be missing, because the game culls them for a narrower view.
- After loading a save next to Roll's car, the camera can start inside the car until Mega Man moves.
- With **Fog** set to **Off**, fog differs between first person and third person.

**Graphics**

- Some ground textures are only sharp at close range.
- Automatic dungeon doors briefly show geometry behind them during the transition.
- A thin blue line crosses the sky in the intro.
- Some cutscene backgrounds were made for 4:3 and do not cover a widescreen view.
- The round shadow of one robot enemy is cut off when **Shadows** is off.
- **Water** applies only to the lake and the sea around the tower, and reflects only what is on screen.
- **3D Trees** does not apply to distant trees or to the landing flight cutscene. Bushes and hedges remain flat.
- Enabling all effects can be demanding at 4K. **Water** and **Global Illumination** have the highest cost.
- HD texture pack: the HUD (LIFE, ZENNY, TIME), weapon titles and some menu text remain blurry.

**Other**

- The dungeon map only reveals walls that Mega Man passes at close range.
- Audio can stutter occasionally.
- Stage select: the game can close after the `juno-fight` cutscene.
- A crash during an actor animation was observed once and has not been reproduced.

</details>

## Reporting issues

Use the [issue tracker](https://github.com/FilipeZuca/MegaMan64Recompiled-Definitive/issues) and include:

- the release version, input device and GPU;
- the location in the game and the steps to reproduce the issue;
- a screenshot or a short video;
- whether the issue also occurs with **Gameplay** set to **Original** or with the HD texture pack disabled (F8).

## Building

See [BUILDING.md](BUILDING.md) for build instructions, the project structure and the development tools.

## Credits

- [MegaMan64Recompiled](https://github.com/MegaMan64Recomp/MegaMan64Recompiled) by the MegaMan64Recomp team
  (RaieFox and contributors), on which this fork is based, and its
  [decompilation](https://github.com/MegaMan64Recomp/MegaMan64Decomp).
- [randygil](https://github.com/randygil): mouse camera and terrain seam fixes
  ([#20](https://github.com/MegaMan64Recomp/MegaMan64Recompiled/pull/20),
  [#21](https://github.com/MegaMan64Recomp/MegaMan64Recompiled/pull/21)).
- [Zelda64Recomp](https://github.com/Zelda64Recomp/Zelda64Recomp), whose runtime and menus the port derives from.
- [N64Recomp](https://github.com/N64Recomp/N64Recomp) and [N64ModernRuntime](https://github.com/N64Recomp/N64ModernRuntime)
  by Wiseguy, [RT64](https://github.com/rt64/rt64), [RmlUi](https://github.com/mikke89/RmlUi),
  [lunasvg](https://github.com/sammycage/lunasvg) and [FreeType](https://freetype.org/).
- The graphics effects are implemented in [a fork of RT64](https://github.com/FilipeZuca/rt64/tree/definitive).
- Ambient occlusion and bloom are based on [VibinToast's RT64 fork](https://github.com/VibinToast/rt64) (MIT), made for Jet
  Force Gemini.
- HD textures were upscaled with [4x-Textures-GTAV-rgt-s-dither](https://openmodeldb.info/models/4x-Textures-GTAV-rgt-s-dither)
  by Phips (CC-BY-4.0).
- Changes in this fork by akuz, developed with Claude (Anthropic).

## License

This project is licensed under the [GNU GPL v3](LICENSE). Mega Man is a trademark of Capcom. This project is not
affiliated with Capcom.
