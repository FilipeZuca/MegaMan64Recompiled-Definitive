# MegaMan64Recompiled — Definitive

[![Latest release](https://img.shields.io/github/v/release/FilipeZuca/MegaMan64Recompiled-Definitive?include_prereleases&label=release)](https://github.com/FilipeZuca/MegaMan64Recompiled-Definitive/releases)
[![Downloads](https://img.shields.io/github/downloads/FilipeZuca/MegaMan64Recompiled-Definitive/total)](https://github.com/FilipeZuca/MegaMan64Recompiled-Definitive/releases)
[![License: GPL v3](https://img.shields.io/badge/license-GPLv3-blue)](LICENSE)
![Platform: Windows](https://img.shields.io/badge/platform-Windows-lightgrey)

**Mega Man 64 on PC, played like a modern action game:** free camera, first person, aiming, lock-on, widescreen, HD
textures and mods. A fork of [MegaMan64Recompiled](https://github.com/MegaMan64Recomp/MegaMan64Recompiled), the native
PC port made with [N64: Recompiled](https://github.com/N64Recomp/N64Recomp).

<p align="center"><img src="docs/images/hero.gif" width="800" alt="Mega Man running across a field toward a tank with the free camera"></p>

### [Download the latest release](https://github.com/FilipeZuca/MegaMan64Recompiled-Definitive/releases) · [How to install](#how-to-install) · [Controls](#controls)

> **The game is not included.** You need a dump of your own Mega Man 64 cartridge (North American version).
>
> **Beta.** Not played from start to finish yet: see [Known issues](#known-issues) and
> [how to report one](#reporting-a-problem).

## Features

### Free camera and aiming

Move the camera with the right stick or the mouse. Hold aim for an over-the-shoulder view: shots go where the crosshair
points, and lock-on follows the parts of an enemy that take damage.

| Free camera | Over-the-shoulder aim |
|---|---|
| <img src="docs/images/free-camera.gif" width="380" alt="Running through the city with the free camera"> | <img src="docs/images/aim.jpg" width="380" alt="Mega Man aiming the buster over the shoulder"> |

### First person

Swap at any time with L3 + R3 (LS + RS on Xbox, C on keyboard). Mega Man's buster stays in view, and aiming, lock-on and
strafing all work.

<p align="center"><img src="docs/images/first-person.gif" width="640" alt="Shooting two Reaverbots in first person"></p>

### HD texture pack

More than 26,000 textures upscaled 4x, some 8x. It is an optional download, and **F8** turns it on and off while you
play.

<p align="center"><img src="docs/images/hd-textures.jpg" alt="The same place with the original textures and with the HD texture pack"></p>

### Optional graphics effects

Real shadows, water with waves and reflections, cloud shadows, ambient occlusion, global illumination, bloom and depth of
field. All off by default, in **Options → Graphics**. **See Game** (V, or Y / △) shrinks the menu so you can watch the
game while you try them.

<p align="center"><img src="docs/images/graphics-effects.jpg" alt="The lake and the city with the effects off and on"></p>

### Icons for your controller

Button icons match the device in your hands and change as soon as you switch.

<p align="center"><img src="docs/images/button-icons.png" width="720" alt="Button icons for DualSense, DualShock, Xbox and keyboard"></p>

### Widescreen, menus included

The title, Load Data and pause screens fill the sides instead of showing black bars.

| Title | Load Data |
|---|---|
| <img src="docs/images/title-widescreen.jpg" width="380" alt="Title screen in widescreen"> | <img src="docs/images/load-data-widescreen.jpg" width="380" alt="Load Data screen in widescreen"> |

### And more

- **Movement:** dodge in the direction you push, sprint, and pull in dropped zenny and energy from further away.
- **Graphics:** 3x draw distance, no cracks between ground pieces, high frame rates and resolutions.
- **Mods:** code mods (`.nrm`) and texture packs (`.rtz`), installed and switched in the Mods menu.
- **Stage select:** jump to any cutscene, map, dungeon or boss, without touching your save. Close the game, set
  `"debug_mode": true` in `general.json` and open **Options → Debug**.
- **Prefer the original feel?** Set **Options → General → Definitive Features** to **Off** for the game's own camera,
  controls and button icons. The graphics fixes and mods stay.

## How to install

1. Download the `-windows.zip` from the
   [latest release](https://github.com/FilipeZuca/MegaMan64Recompiled-Definitive/releases) and extract it to a folder of
   its own.
2. Run `MegaMan64Recompiled.exe`, press **Select ROM** and choose your game dump (`.z64`, `.n64` or `.v64`).
3. For HD textures, download `mm64_hd_textures.rtz` too and **drag it onto the launcher window** before you start the
   game. You can also use **Mods → Install Mods**, or copy it into the `mods` folder.
4. Press **Start game**.

**Coming from v0.1.0 or the original port?** [Copy your saves first](#how-do-i-bring-my-saves-from-v010-or-the-original-port).

**You need:** Windows 10 or 11 (64-bit), a CPU with SSE4.1 and a GPU with Direct3D 12 (Shader Model 6) or Vulkan 1.2.
If the game crashes on startup, update your graphics driver.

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

Shops and the dungeon map use the menu buttons too; on the dungeon map the stick moves the view like a camera.
The controls menu rebinds most buttons. Aim, lock-on, sprint, the view swap and F8 are fixed.

Options added by this edition: **Definitive Features** (on / off), **Modern Camera** (off / third / first person),
**Field of View**, **First Person Strafe**, **Fog** (off / subtle), **Texture Filter** (three-point / bilinear /
sharp ground), **Ambient Occlusion**, **Shadows**, **Cloud Shadows**, **Global Illumination**, **Water** and **Bloom**
(off / low / high) and **Depth of Field** (off / cutscenes / always).

## FAQ

#### How do I bring my saves from v0.1.0 or the original port?
Both keep them in `%LOCALAPPDATA%\MegaMan64Recompiled` (paste it in the Explorer address bar). Copy the `saves` folder
from there into the new game folder. Copy only `saves`, so you start with this edition's button layout.

#### Where are my saves and settings now?
In the game folder: saves in `saves`, mods in `mods`, settings in the `.json` files. The zip comes with a `portable.txt`
file that turns this on. Delete it to use `%LOCALAPPDATA%\MegaMan64Recompiled` instead, shared with the original port.

If you open the game from a shortcut, its "Start in" field must be the game folder, or the game won't find
`portable.txt`.

#### How do I update?
Extract the new release over the old folder. The zip has no saves or settings, so yours stay. Back up `saves` first to be
safe.

#### Which version of the game do I need?
The North American (US) Nintendo 64 version. The launcher won't accept any other.

#### Why does the launcher say v0.9.1?
That is the version of the port this edition is based on. Mods check it to know if they are compatible.

#### Windows says it protected my PC. Is that normal?
The program isn't signed, so SmartScreen can warn about it. Choose **More info → Run anyway** only if you downloaded it
from this page.

#### Is there a Linux or Steam Deck version?
Not in this release, which is for Windows only.

#### How were the HD textures made?
With the [4x-Textures-GTAV-rgt-s-dither](https://openmodeldb.info/models/4x-Textures-GTAV-rgt-s-dither) AI upscaling
model by Phips (CC-BY-4.0). The dialogue font and the title menu text were sharpened without AI, and the title background
was extended to 16:9.

## Known issues

This list is kept current. Fixed items move to the [CHANGELOG](CHANGELOG.md).

<details>
<summary><b>Show the full list</b></summary>

**Controls and menus**

- Dodge: the animation is always the side hop, and the start of the dodge may still feel off (being checked).
- Yes/No choices in dialogue: not yet confirmed that the choice can always be changed, in both views; the button icon
  can be missing in that box.
- Some enemies can't be locked on.
- Options menu with the modern camera on: the first Esc frees the mouse and the second opens the menu; the first click
  after opening it is sometimes ignored.
- The on-screen button hints show the default layout, not remapped buttons.
- The "Skip" hint of a cutscene shows over the settings menu opened during it.
- No aim assist on the third person free aim (only while holding aim).

**Camera and view**

- Third person: right next to a large enemy (like the tank) the camera can end up behind it.
- First person: walking along corridors the view can shift a little (the eye is smoothed against the steps of
  diagonal walls). In town some walls and backgrounds can go missing (the game's own culling was made for a narrower
  view).
- After loading a save next to Roll's car, the camera can start inside it until you move.
- Fog differs between first person (off or subtle) and third person (the game's own) in dungeons.

**Graphics**

- Some ground textures sharpen only up close.
- Automatic dungeon doors briefly show geometry during their transition, in both views.
- The sky moves in small steps at high frame rates (it is drawn as 2D rectangles that RT64 doesn't interpolate).
- A thin blue line crosses the sky in the intro.
- Some cutscenes have backgrounds made for 4:3 that don't cover a widescreen view (for example a red background).
- The round shadow of a robot enemy is cut off (with **Shadows** off).
- Water effect: only on the lake and on the sea around the tower, and it reflects only what is on the screen.
- All effects together can be heavy at 4K. **Water** and **Global Illumination** cost the most.
- HD pack: the HUD (LIFE, ZENNY, TIME), weapon titles and some menu text are still blurry.

**Other**

- The dungeon map only reveals walls Mega Man passes very close to.
- Occasional short audio stutters.
- A crash during an actor animation was seen once; please report it if it happens to you.

</details>

## Reporting a problem

Open an issue in the [Issues tab](https://github.com/FilipeZuca/MegaMan64Recompiled-Definitive/issues) and include:
- the release you downloaded, your controller (or keyboard/mouse) and your GPU;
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
- The graphics effects live in [this fork of RT64](https://github.com/FilipeZuca/rt64/tree/definitive).
- Ambient occlusion and bloom based on [VibinToast's RT64 fork](https://github.com/VibinToast/rt64) (MIT), made for Jet
  Force Gemini.
- HD textures upscaled with [4x-Textures-GTAV-rgt-s-dither](https://openmodeldb.info/models/4x-Textures-GTAV-rgt-s-dither)
  by Phips (CC-BY-4.0).
- Fork changes by akuz, developed with Claude (Anthropic).

Licensed under the [GNU GPL v3](LICENSE), like the original. Mega Man is a trademark of Capcom; this project is not
affiliated with Capcom.
