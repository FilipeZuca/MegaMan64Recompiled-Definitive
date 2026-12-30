<h1>MegaMan64<wbr>Recompiled — Definitive</h1>

<p align="center"><img src="docs/images/readme/hero.webp" width="635" alt="Short montage of exploration, cutscenes, characters and boss fights"></p>

<p align="center"><sub>
<a href="#about"><b>About</b></a>&nbsp;·
<a href="#latest-release"><b>Release</b></a>&nbsp;·
<a href="#features"><b>Features</b></a>&nbsp;·
<a href="#installation"><b>Install</b></a>&nbsp;·
<a href="#controls"><b>Controls</b></a>&nbsp;·
<a href="#faq"><b>FAQ</b></a>&nbsp;·
<a href="#known-issues"><b>Issues</b></a>&nbsp;·
<a href="#credits"><b>Credits</b></a>&nbsp;·
<a href="#building"><b>Building</b></a>&nbsp;·
<a href="#license"><b>License</b></a>&nbsp;·
<a href="CHANGELOG.md"><b>Changelog</b></a>
</sub></p>

<a name="about"></a>
<br>

<img src="docs/images/readme/divider-about.png" width="100%" alt="">

### About

**MegaMan64Recompiled — Definitive** is a fork of
[MegaMan64Recompiled](https://github.com/MegaMan64Recomp/MegaMan64Recompiled), the native PC port of Mega Man 64 made with
[N64: Recompiled](https://github.com/N64Recomp/N64Recomp). The game runs as a Windows program, without an emulator.

- **Goal:** modern controls, camera and graphics that keep the look of the original game.
- **Optional by design:** graphics effects are off by default, and the original controls and camera can be restored at any time.
- **Status:** beta, in active development.

<a name="latest-release"></a>
<img src="docs/images/readme/divider-release.png" width="100%" alt="">

### Latest release: v0.4.1-beta

- **Gameplay option:** the original movement, camera and buttons, or each addition enabled separately.
- **Controls:** more actions can be remapped, and Nintendo 64 controllers are supported in the Classic layout.
- **Graphics:** water in more areas, and fixes for flickering, stutter and a freeze near forest walls.
- **HD texture pack:** updated to 0.4.18.

<p align="center"><a href="https://github.com/FilipeZuca/MegaMan64Recompiled-Definitive/releases"><img src="docs/images/readme/download.png" width="310" alt="Download"></a></p>

<p align="center">
<a href="https://github.com/FilipeZuca/MegaMan64Recompiled-Definitive/releases"><img src="https://img.shields.io/github/v/release/FilipeZuca/MegaMan64Recompiled-Definitive?include_prereleases&amp;label=release" alt="Latest release"></a>
<a href="https://github.com/FilipeZuca/MegaMan64Recompiled-Definitive/releases"><img src="https://img.shields.io/github/downloads/FilipeZuca/MegaMan64Recompiled-Definitive/total" alt="Downloads"></a>
<a href="LICENSE"><img src="https://img.shields.io/badge/license-GPLv3-blue" alt="License: GPL v3"></a>
<img src="https://img.shields.io/badge/platform-Windows-lightgrey" alt="Platform: Windows">
</p>

<p align="center"><img src="docs/images/readme/servbots.webp" width="100%" alt="Servbots run across the page, as on the title screen"></p>

<p align="center"><img src="docs/images/readme/notice-rom.png" width="96" alt="Servbot with its eyes closed and one finger raised"><br>
<b>The game is not included</b><br>
The port requires a ROM of <b>Mega Man 64 (USA)</b> for Nintendo 64, in <code>.z64</code>, <code>.n64</code> or <code>.v64</code> format.<br>
This project does not provide ROMs. See <a href="https://dumping.guide/carts/nintendo/n64">how to dump a legally obtained cartridge</a>.</p>
<br>

<p align="center"><img src="docs/images/readme/notice-beta.png" width="96" alt="Servbot with a wrench, assembling a robot"><br>
<b>Work in progress</b><br>
This is beta software, in active development. It has not been tested in a complete playthrough.<br>
The problems found so far are listed in <a href="#known-issues">Known issues</a>.</p>
<br>

<p align="center"><img src="docs/images/readme/divider-notices.png" width="71" alt="A frightened Servbot hangs from the seal of the ruins"></p>
<br>
<br>

<a name="features"></a>

<br>

<img src="docs/images/readme/section-features.png" width="100%" alt="Features">

<a name="camera-and-aiming"></a>

<div>
<img src="docs/images/readme/feature-gameplay.webp" align="left" width="420" alt="Mega Man strafes around an enemy with lock-on and runs through the Apple Market">
<picture><source media="(max-width: 767px)" srcset="docs/images/readme/space-1x1.png"><img src="docs/images/readme/space-4x340.png" align="left" alt=""></picture>
<picture><source media="(max-width: 767px)" srcset="docs/images/readme/space-1x1.png"><img src="docs/images/readme/space-40x340.png" align="right" alt=""></picture>
<picture><source media="(max-width: 767px)" srcset="docs/images/readme/space-1x1.png"><img src="docs/images/readme/space-1x118.png" alt=""></picture><br>
<b>Modern or original gameplay</b><br>
Free camera, over-the-shoulder aim, lock-on, dodge and sprint, or the movement, camera and buttons of the original game. Each addition can also be enabled&nbsp;separately.
<br clear="all">
</div>

<a name="first-person"></a>

<div>
<img src="docs/images/readme/feature-first-person.webp" align="right" width="420" alt="Shooting a Reaverbot in first person">
<picture><source media="(max-width: 767px)" srcset="docs/images/readme/space-1x1.png"><img src="docs/images/readme/space-4x340.png" align="right" alt=""></picture>
<picture><source media="(max-width: 767px)" srcset="docs/images/readme/space-1x1.png"><img src="docs/images/readme/space-40x340.png" align="left" alt=""></picture>
<picture><source media="(max-width: 767px)" srcset="docs/images/readme/space-1x1.png"><img src="docs/images/readme/space-1x118.png" alt=""></picture><br>
<b>First-person view</b><br>
Available at any time, with the same aiming, lock-on and strafing as in third person. Field of view, strafing and fog have their own options in the General&nbsp;menu.
<br clear="all">
</div>

<a name="hd-texture-pack"></a>

<div>
<img src="docs/images/readme/feature-hd-textures.webp" align="left" width="420" alt="A line crosses six places of the game, from the original graphics to the HD texture pack with every graphics effect">
<picture><source media="(max-width: 767px)" srcset="docs/images/readme/space-1x1.png"><img src="docs/images/readme/space-4x340.png" align="left" alt=""></picture>
<picture><source media="(max-width: 767px)" srcset="docs/images/readme/space-1x1.png"><img src="docs/images/readme/space-40x340.png" align="right" alt=""></picture>
<picture><source media="(max-width: 767px)" srcset="docs/images/readme/space-1x1.png"><img src="docs/images/readme/space-1x106.png" alt=""></picture><br>
<b>HD texture pack</b><br>
More than 30,000 textures upscaled to 4x or 8x, in an optional download that <b>F8</b> turns on and off. The picture compares the original graphics in 240p with the pack and every&nbsp;effect.
<br clear="all">
</div>

<a name="graphics-effects"></a>

<div>
<img src="docs/images/readme/feature-graphics-effects.webp" align="right" width="420" alt="Mega Man walks on the lake with reflections and shadows">
<picture><source media="(max-width: 767px)" srcset="docs/images/readme/space-1x1.png"><img src="docs/images/readme/space-4x340.png" align="right" alt=""></picture>
<picture><source media="(max-width: 767px)" srcset="docs/images/readme/space-1x1.png"><img src="docs/images/readme/space-40x340.png" align="left" alt=""></picture>
<picture><source media="(max-width: 767px)" srcset="docs/images/readme/space-1x1.png"><img src="docs/images/readme/space-1x106.png" alt=""></picture><br>
<b>Graphics effects</b><br>
Optional effects, each with its own setting in the Graphics menu: Ambient Occlusion, Shadows, Cloud Shadows, Water, Global Illumination, Bloom, Depth of Field and 3D&nbsp;Trees.
<br clear="all">
</div>

<a name="button-icons"></a>

<div>
<img src="docs/images/readme/feature-controllers.webp" align="left" width="420" alt="Hands of the cast raise a DualSense, an Xbox controller, a Nintendo 64 controller, and a keyboard with its mouse">
<picture><source media="(max-width: 767px)" srcset="docs/images/readme/space-1x1.png"><img src="docs/images/readme/space-4x340.png" align="left" alt=""></picture>
<picture><source media="(max-width: 767px)" srcset="docs/images/readme/space-1x1.png"><img src="docs/images/readme/space-40x340.png" align="right" alt=""></picture>
<picture><source media="(max-width: 767px)" srcset="docs/images/readme/space-1x1.png"><img src="docs/images/readme/space-1x141.png" alt=""></picture><br>
<b>Controllers, keyboard and mouse</b><br>
DualSense, DualShock, Xbox, Nintendo 64, or keyboard and mouse. The icons on screen match the device in use, and buttons can be remapped. The <b>Classic</b> layout is the original&nbsp;one.
<br clear="all">
</div>

<a name="other-features"></a>

<details>
<summary><b>Show other features</b></summary>

- **Rendering:** widescreen gameplay and menus, 3x draw distance, high resolutions and frame rates, and no gaps between terrain tiles.
- **Mods:** support for code mods (`.nrm`) and texture packs (`.rtz`) through the Mods menu.
- **Stage select:** a debug menu that opens any cutscene, map, dungeon or boss without affecting the save file. To enable
  it, close the game, set `"debug_mode": true` in `general.json` and open **Options → Debug**.

</details>

<a name="installation"></a>

<img src="docs/images/readme/section-installation.png" width="100%" alt="Installation">

**Requirements:** Windows 10 or 11 (64-bit), a CPU with SSE4.1, and a GPU with support for Direct3D 12 (Shader Model 6) or
Vulkan 1.2.

1. Download the `-windows.zip` file from the
   [latest release](https://github.com/FilipeZuca/MegaMan64Recompiled-Definitive/releases) and extract it to a new folder.
2. Run `MegaMan64Recompiled.exe`, click **Select ROM** and select a ROM dumped from a legally obtained
   North American cartridge (`.z64`, `.n64` or `.v64`). See [how to dump a Nintendo 64 cartridge](https://dumping.guide/carts/nintendo/n64).
3. Optional: download `mm64_hd_textures.rtz` and drag it onto the launcher window before starting the game. It can also be
   installed through **Mods → Install Mods** or copied to the `mods` folder.
4. Click **Start game**.

If the game crashes on startup, update the graphics driver.

To update, extract the new release over the existing folder. Saves and settings are not part of the archive and are
preserved. When updating from v0.1.0 or the original port, see
[Transferring saves](#how-do-i-transfer-saves-from-v010-or-the-original-port).

<a name="controls"></a>

<img src="docs/images/readme/section-controls.png" width="100%" alt="Controls">

Default layout. Buttons and keys, except Esc, can be remapped in **Options → Controls**, where first / third person is listed
as **Swap View**.

<table>
<thead><tr><th width="246">Action</th><th width="200">DualSense</th><th width="200">Xbox</th><th width="200">Keyboard / mouse</th></tr></thead>
<tbody>
<tr><th colspan="4">Movement</th></tr>
<tr><td>Move</td><td align="center">Left stick</td><td align="center">Left stick</td><td align="center">W A S D</td></tr>
<tr><td>Jump</td><td align="center">✕</td><td align="center">A</td><td align="center">Space</td></tr>
<tr><td>Dodge</td><td align="center">□</td><td align="center">X</td><td align="center">Q</td></tr>
<tr><td>Sprint</td><td align="center">L3 (press once)</td><td align="center">LS (press once)</td><td align="center">Shift (hold)</td></tr>
<tr><td>Strafe (hold)</td><td align="center">L1</td><td align="center">LB</td><td align="center">—</td></tr>
<tr><td>Interact</td><td align="center">○</td><td align="center">B</td><td align="center">E</td></tr>
</tbody>
<tbody>
<tr><th colspan="4">Combat</th></tr>
<tr><td>Fire</td><td align="center">R2</td><td align="center">RT</td><td align="center">Left click</td></tr>
<tr><td>Special weapon</td><td align="center">R1</td><td align="center">RB</td><td align="center">Middle click or R</td></tr>
<tr><td>Aim (hold)</td><td align="center">L2</td><td align="center">LT</td><td align="center">Right click</td></tr>
<tr><td>Lock-on</td><td align="center">R3</td><td align="center">RS</td><td align="center">F</td></tr>
</tbody>
<tbody>
<tr><th colspan="4">Camera and menus</th></tr>
<tr><td>Camera</td><td align="center">Right stick</td><td align="center">Right stick</td><td align="center">Mouse</td></tr>
<tr><td>First / third person</td><td align="center">L3 + R3</td><td align="center">LS + RS</td><td align="center">C</td></tr>
<tr><td>Camera distance</td><td align="center">Create</td><td align="center">View</td><td align="center">V</td></tr>
<tr><td>Map</td><td align="center">△</td><td align="center">Y</td><td align="center">M or Tab</td></tr>
<tr><td>Pause</td><td align="center">Options</td><td align="center">Menu</td><td align="center">Enter</td></tr>
<tr><td>Settings menu</td><td align="center">Touchpad</td><td align="center">—</td><td align="center">Esc</td></tr>
<tr><td>HD texture pack on / off</td><td align="center">—</td><td align="center">—</td><td align="center">F8</td></tr>
</tbody>
</table>

<details>
<summary><b>Show menu and dialogue controls</b></summary>

Shops and the dungeon map use the same buttons. On the dungeon map, the stick moves the view.

<table>
<thead><tr><th width="246">Action</th><th width="200">DualSense</th><th width="200">Xbox</th><th width="200">Keyboard</th></tr></thead>
<tbody>
<tr><td>Confirm / advance dialogue</td><td align="center">○</td><td align="center">B</td><td align="center">Space or E</td></tr>
<tr><td>Back</td><td align="center">✕</td><td align="center">A</td><td align="center">Q</td></tr>
<tr><td>Change page</td><td align="center">L1 / R1</td><td align="center">LB / RB</td><td align="center">R</td></tr>
<tr><td>Reset</td><td align="center">△</td><td align="center">Y</td><td align="center">Tab</td></tr>
<tr><td>Skip dialogue (hold)</td><td align="center">□</td><td align="center">X</td><td align="center">Space or Backspace</td></tr>
</tbody>
</table>

</details>

<details>
<summary><b>Show gameplay options</b></summary>

Available in **Options → General**. **Gameplay** set to **Original** restores the original game; the other options adjust
each part separately.

| Option | Values | Description |
|---|---|---|
| Gameplay | Modern / Original / Custom | **Original** plays as the original game; **Custom** sets each of the options below separately, except Camera View |
| Movement | Modern / Original | **Modern** walks where the stick points; **Original** turns Mega Man in place and uses the original camera |
| Sprint, Dodge, Aim & Lock-On, Item Magnet | On / Off | Aim & Lock-On requires **Modern** movement; Sprint and Dodge require the **Modern** button layout |
| Button Layout | Modern / Classic | **Classic** is the fixed layout of the original game and ignores the remapped buttons |
| Camera View | Third Person / First Person | Requires **Modern** movement |

**Stick Sensitivity**, **Field of View**, **First Person Strafe** and **Fog** (Off / Subtle) are in the same menu. **Texture Filter** (Three-Point /
Bilinear / Sharp Ground) is in **Options → Graphics**.

</details>

<a name="faq"></a>

<img src="docs/images/readme/section-faq.png" width="100%" alt="FAQ">

### Getting started

<details>
<summary>Where can the ROM be obtained?</summary>

From a legally obtained North American cartridge, with a cartridge reader. The
[dumping.guide](https://dumping.guide/carts/nintendo/n64) page lists compatible devices. This project does not provide ROMs or links to them, and requests
for them are not answered. Laws on personal copies vary by country.

</details>

<details>
<summary>Which version of the game is supported?</summary>

Only the North American (US) Nintendo 64 version.

</details>

<details>
<summary>Why does Windows display a SmartScreen warning?</summary>

The executable is not signed. If it was downloaded from this repository, select **More info → Run anyway**.

</details>

<details>
<summary>Is there a Linux or Steam Deck version?</summary>

Not at this time. Releases are available for Windows only.

</details>

### Saves and settings

<details>
<summary>Where are saves and settings stored?</summary>

In the game folder: saves in `saves`, mods in `mods` and settings in the `.json` files. This is enabled by the
`portable.txt` file included in the release. If the file is deleted, the game uses `%LOCALAPPDATA%\MegaMan64Recompiled`,
which is shared with the original port.

When the game is started from a shortcut, its "Start in" field must point to the game folder.

</details>

<a name="how-do-i-transfer-saves-from-v010-or-the-original-port"></a>

<details>
<summary>How do I transfer saves from v0.1.0 or the original port?</summary>

Copy the `saves` folder from `%LOCALAPPDATA%\MegaMan64Recompiled` to the new game folder. Do not copy the configuration
files, as they would override the default button layout of this version.

</details>

<details>
<summary>Can the game be played as the original?</summary>

Yes. Set **Gameplay** to **Original** in **Options → General**. It restores the original movement, camera, buttons and
combat. Graphics effects and mods are separate and can also be disabled.

</details>

### Project and development

<details>
<summary>How is this different from an emulator?</summary>

An emulator reproduces the console while the game runs. Here, the game code is translated in advance into a program for the
PC, which makes it possible to change the camera, controls and rendering directly.

</details>

<details>
<summary>How is this different from the original port?</summary>

The original port provides the native version of the game. This fork adds the camera, controls, graphics effects, texture
pack and interface changes listed in [Features](#features). It is maintained separately.

</details>

<details>
<summary>Why does the launcher display v0.9.1?</summary>

It is the version of the port this fork is based on. Mods use it to check compatibility.

</details>

<details>
<summary>Is AI used in this project?</summary>

Yes, in development, in the HD texture pack and in the illustrations on this page. See [Credits](#credits).

</details>

<a name="known-issues"></a>

<img src="docs/images/readme/section-known-issues.png" width="100%" alt="Known Issues">

Fixed issues are listed in the [changelog](CHANGELOG.md).

<details>
<summary><b>Show the full list</b></summary>

**Controls and menus**

- Dodge always uses the side-hop animation, regardless of direction.
- Yes/No dialogue boxes: the button icon can be missing, and changing the selection has not been verified in every case.
- Some enemies cannot be locked on to.
- The first click after opening the settings menu is sometimes ignored.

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
- **Water** does not apply to the water walls in the Lake Jyun ruins, and reflects only what is on screen.
- **3D Trees** does not apply to distant trees or to the landing flight cutscene. Bushes and hedges remain flat.
- HD texture pack: the HUD (LIFE, ZENNY, TIME), weapon titles and some menu text remain blurry.

**Other**

- The dungeon map only reveals walls that Mega Man passes at close range.
- Audio can stutter occasionally.
- Stage select: the game closes at the end of the `juno-fight` cutscene, `spotter-car` does not advance until it is skipped,
  and Mega Man's face is missing in `cardon-subgate`.
- A crash during an actor animation was observed once and has not been reproduced.

</details>

### Reporting issues

Use the [issue tracker](https://github.com/FilipeZuca/MegaMan64Recompiled-Definitive/issues) and include:

- the release version, input device and GPU;
- the location in the game and the steps to reproduce the issue;
- a screenshot or a short video;
- whether the issue also occurs with **Gameplay** set to **Original** or with the HD texture pack disabled (F8).

Issues found in this fork should not be reported to the original port.

<a name="credits"></a>

<img src="docs/images/readme/section-credits.png" width="100%" alt="Credits">

This project exists because of the work of everyone at Capcom who created the original Mega Man Legends and Mega Man 64, with
thanks to the whole team.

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
- The illustrations on this page were made with generative AI, based on images of the game.

<a name="building"></a>

### Building

See [BUILDING.md](BUILDING.md) for build instructions, the project structure and the development tools.

<a name="license"></a>

### License

This project is licensed under the [GNU GPL v3](LICENSE). Mega Man is a trademark of Capcom. This project is not
affiliated with Capcom.

<img src="docs/images/readme/divider-end.png" width="100%" alt="">
