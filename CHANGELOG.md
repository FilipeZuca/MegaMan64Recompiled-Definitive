# Changelog

All notable player-facing changes to MegaMan64Recompiled — Definitive. Format based on
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/); versions follow [Semantic Versioning](https://semver.org/)
(`0.x` = beta). The HD texture pack has its own version (shown below as "HD pack").

Each change goes under **Unreleased** when it lands; a release moves that block under its version and date and its
release notes are written from it. Categories: Added, Changed, Fixed, Removed, Known issues.

## [Unreleased]

## [0.2.0-beta] - 2026-12-27

### Added
- **HD texture pack** (pack version 0.4.13), its own download in each release and on as soon as it is installed (drag
  it onto the game window in the launcher, use Mods → Install Mods or copy it into `mods`): the game's textures
  upscaled 4x with the RGT-S model by Phips (CC-BY-4.0), 8x inside the ship and in the old man's scene, the dialogue font and the title menu
  text sharpened without AI, and a full 16:9 title background. Turn it off in the Mods menu or with F8.
- F8 (keyboard) turns the HD texture pack on and off while playing. It flips the same switch as the Mods menu, so the
  choice is saved.
- Button prompts drawn like each controller: DualSense (white PS5 style), DualShock (classic colored symbols), Xbox and
  keyboard/mouse. They follow the device you are using and change as soon as you switch.
- The button legend, so far only in the pause and inventory menus, now also shows on the title and save screens, in
  shops, on maps and in dialogue boxes (continue and skip).
- Lock-on aims at the parts of an enemy that take damage (the chest of the tutorial boss instead of its feet) and can
  switch between those parts. It reaches further, but only locks on to enemies on screen.
- Dropped zenny and energy are pulled to Mega Man from further away.
- Title and menu screens fill widescreen: the title background reaches the screen edges, and so do the title menu bars
  and the scrolling backgrounds of the pause and Load Data screens.

### Changed
- The release zip comes in portable mode (`portable.txt`): saves, settings and mods stay in the game folder. Coming from
  v0.1.0, copy your `saves` folder from `%LOCALAPPDATA%\MegaMan64Recompiled` first.
- **Definitive Features: Off** also brings back the classic button mapping on controller and keyboard (your modern
  layout stays saved) and the game's original button icons.
- Shops and the dungeon map use the menu buttons (Circle confirms, Cross goes back). On the dungeon map the stick
  moves the view like a camera.
- Square skips dialogue again, in every text box (signs and scenes too). Holding it keeps skipping.
- Dodge goes in the direction you push from its first frame (before, it slid sideways for a moment), and the free
  camera no longer turns Mega Man during it.

### Fixed
- Signs and notices that let Mega Man keep walking no longer switch to the menu buttons: R2 still fires and Square
  still dodges.
- Yes/No and other selection boxes get the menu buttons instead of the gameplay ones.
- Terrain no longer disappears at the screen edges in some areas.
- Modern camera in dungeons: the game no longer cuts away the walls next to the camera, which showed the void behind
  them.
- Third person camera stops at dungeon walls and before large enemies instead of passing through them; Mega Man's
  head is hidden when the camera gets inside it.
- First person against a wall: the view no longer cuts the wall open or loses its sides, and doors in town no longer
  vanish when you stand right against them.
- First person: the arm no longer floats in the air when you punch in town or fire while jumping on the move.
- Thin lines on the ground where the sky showed through are gone: flat ground pieces now meet exactly at every height.

### Removed
- **Invert Y Axis** option (General): nothing in this game read it, so it did nothing.

### Known issues
- The full list is kept up to date in the README: [Known issues](README.md#known-issues).

## [0.1.0-beta] - 2026-11-17

First public beta: modern controls for DualSense, Xbox and keyboard/mouse; free third and first person camera;
over-the-shoulder aim, shots to the crosshair and lock-on; directional dodge and sprint; 3x draw distance, sky at
infinity, exact terrain at high resolution, texture filter option; working mod menu (`.nrm` mods and `.rtz` texture
packs); **Definitive Features** switch to play like the base port.

[Unreleased]: https://github.com/FilipeZuca/MegaMan64Recompiled-Definitive/compare/v0.2.0-beta...HEAD
[0.2.0-beta]: https://github.com/FilipeZuca/MegaMan64Recompiled-Definitive/compare/v0.1.0-beta...v0.2.0-beta
[0.1.0-beta]: https://github.com/FilipeZuca/MegaMan64Recompiled-Definitive/releases/tag/v0.1.0-beta
