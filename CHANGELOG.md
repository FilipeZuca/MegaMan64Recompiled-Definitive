# Changelog

All notable changes to this project are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and this project adheres to
[Semantic Versioning](https://semver.org/spec/v2.0.0.html). The HD texture pack is versioned separately.

## [Unreleased]

## [0.4.1-beta] - 2026-12-30

### Added
- **Gameplay** option (Modern / Original / Custom), replacing **Definitive Features**. **Custom** sets **Movement**,
  **Sprint**, **Dodge**, **Aim & Lock-On**, **Item Magnet** and **Button Layout** separately.
- **Original** movement and **Classic** button layout, as in the original game.
- Sprint, Aim, Lock-On, Swap View and HD Textures (F8) can be remapped in the Controls menu.
- Nintendo 64 controllers: with the **Classic** layout, each button acts as itself.
- **Stick Sensitivity** option.
- L1 / R1 (LB / RB) switch tabs in the settings menu.
- Lock-on can move to an enemy above or below the current one.

### Changed
- Landing keeps the current speed, sprint continues through jumps, and sprinting jumps reach about 20% farther.
- Button hints follow the remapped buttons, including the icons inside the text of the original game.
- The continue button is shown inside the text box, and the talk icon above the head of the characters.
- Aiming in towns turns the camera more slowly and no longer raises the buster.
- Lock-on and the crosshair recognize the small flying enemies and the spiked balls in the ruins.
- Dungeon rooms are drawn whole instead of appearing piece by piece.
- **3D Trees** change detail farther away.
- **Water** also applies to the City Hall fountain, the Downtown sewers and the sea seen from Uptown. Shadows on it are
  softer and bend with the waves.
- **Fog** set to **Subtle** also applies to third person.
- **Depth of Field** has a lower cost at high resolutions.
- **Modern Camera** is now **Camera View**. Settings from earlier versions are converted.
- HD texture pack 0.4.18: more than 30,000 textures, including face animations, dungeon walls and colored text.

### Fixed
- Freeze near forest walls with **3D Trees** and the original camera.
- Stutter and thin light seams around City Hall and Downtown with MSAA.
- Support car: white scenery after leaving it, wrong button hints, marks on faces, and widescreen errors.
- Flickering on conveyor belts, on parts of the ground in Downtown and City Hall, and on the lake.
- Crosshair staying on screen during cutscenes.
- 3D trees inside the library, and a light outline between a tree and its shadow with MSAA.
- Mega Man walking forward during the kick minigame.
- "Skip" hint drawn over the settings menu.
- Actions remapped to F, C, L3 or R3 also triggering their default action.
- Stage select: the game closing in **Roll's Spotter Car** and **Teisel Reads the News**.

## [0.4.0-beta] - 2026-12-28

### Added
- **3D Trees** option in the Graphics menu (off by default). Replaces the flat pines, palms and forest walls with 3D models
  based on the original textures. The models cast shadows when **Shadows** is enabled.
- **Global Illumination**: surface relief derived from the textures.

### Changed
- **Depth of Field**: reduced blur strength and doubled the internal resolution. The effect is no longer applied to the
  title screen, is limited to distant scenery during gameplay, and fades out at the end of cutscenes.
- **Bloom**: reduced intensity.
- **Shadows**: increased sharpness at medium distance and improved the shape of thin parts such as arms and legs. Doors and
  gates no longer cast shadows.
- **Cloud Shadows**: replaced the noise pattern with cloud shapes.
- Mouse sensitivity now follows a curve with more precision at low values. Existing settings are converted automatically,
  up to the new maximum, which is equivalent to the previous 60%.
- HD texture pack updated to 0.4.16.

### Fixed

**Graphics**
- Depth of Field blurring the subject of some cutscenes.
- Lighting flicker during camera movement.
- Shadows shifting when moving between sections of the city.
- Jitter in the camera, the sky and the scenery during slow camera rotation.
- Cloud Shadows producing moving stripes on walls and trees.
- Ambient Occlusion producing lines on walls and floors seen at grazing angles.
- Shadows being cut off on parts of the grass.
- HD texture pack: colored outline around the title menu text and incorrect textures on the police station.

**Camera and controls**
- Lock-on not working on the Servbot that leaves a destroyed tank, and aiming at the wrong point of the rocket-shaped
  Reaverbot.
- Crosshair position changing when starting or stopping aiming.
- First person: arms partially missing while hanging from a ledge.
- First person: camera jumping when opening doors, and being pushed sideways in narrow passages.
- Interaction marker remaining visible after use.

## [0.3.0-beta] - 2026-12-28

### Added
- Graphics effects in the Graphics menu, all off by default: **Ambient Occlusion**, **Shadows**, **Cloud Shadows**,
  **Water**, **Global Illumination**, **Bloom** and **Depth of Field**.
- **See Game** in the settings menu (V, or Y / △): reduces the menu to a side panel to preview changes during gameplay.
- **Stage select** in the Debug tab (debug mode only): 64 cutscenes, 64 maps, 40 dungeon areas and 20 boss fights, without
  affecting the save file. F5 restarts the stage, and `--stage <id>` opens a stage from the command line.
- HD texture pack 0.4.14: more than 10,000 new textures for cutscenes, maps and dungeons.

### Changed
- Lock-on switches to the next enemy when the target is defeated, and is released after one second without line of sight.
- Keyboard: Space also confirms and advances dialogue, Q goes back, and R changes the page of the pause menu.
- Smaller button hints and new keyboard and mouse icons.
- Increased the distance of the third-person camera in narrow passages.
- Debug mode: the interface debugger is now opened with F12 instead of F8.

### Fixed

**Graphics**
- Characters and objects switching to lower-detail models at short distances.
- Incorrect size and position of the life and energy gauges in widescreen after starting a new game.
- Uncovered screen edges in widescreen in cutscenes after starting a new game, the dungeon map, MISSION START and the
  tower door scenes.
- Jagged edge of the sea in the ocean tower cutscene.
- Sky visible through the trees in the landing cutscene.
- Flickering in the night scene with the Servbots at the gate.
- Black strip at the bottom of the mayor's office scene.
- Intermittent band next to the minimap arrow.
- Red dots on the title screen and pink outlines on the clouds of the opening without the HD texture pack.

**Controls and menus**
- Missing "continue" button in dialogue boxes.
- Camera remaining tilted after releasing lock-on.
- Lock-on targeting Servbots that cannot take damage.
- Options in the General, Graphics and Sound tabs that could not be reached with a keyboard or controller.
- Button hints: missing icon in the in-game options, incorrect hints after a reset, and hints displayed on the Game Over
  screen.
- Scroll arrow of the item lists overlapping the button hints.

## [0.2.0-beta] - 2026-12-27

### Added
- **HD texture pack** (version 0.4.13), available as a separate download. Textures are upscaled 4x with the RGT-S model by
  Phips (CC-BY-4.0), and 8x inside the ship and in the old man's scene. The dialogue font and the title menu text are
  sharpened without AI, and the title background is extended to 16:9.
- F8 toggles the HD texture pack during gameplay. The setting is shared with the Mods menu and is saved.
- Button icons for DualSense, DualShock, Xbox and keyboard/mouse, updated when the input device changes.
- Button hints on the title and save screens, in shops, on maps and in dialogue boxes.
- Lock-on targets the parts of an enemy that take damage and can switch between them. Increased its range and limited it to
  enemies on screen.
- Increased the pickup range of zenny and energy.
- Widescreen backgrounds for the title, pause and Load Data screens.

### Changed
- The release archive is now portable (`portable.txt`): saves, settings and mods are stored in the game folder. When
  updating from v0.1.0, copy the `saves` folder from `%LOCALAPPDATA%\MegaMan64Recompiled`.
- **Definitive Features: Off** also restores the original button mapping and button icons. The modern layout is preserved.
- Shops and the dungeon map use the menu buttons (Circle confirms, Cross goes back). On the dungeon map, the stick moves
  the view.
- Square skips dialogue in every text box, and skips continuously while held.
- Dodge follows the input direction from its first frame, and the free camera no longer rotates Mega Man during it.

### Fixed
- Signs and notices switching to the menu buttons while Mega Man can still move.
- Yes/No and other selection boxes using the gameplay buttons.
- Terrain disappearing at the edges of the screen in some areas.
- Dungeon walls next to the camera being culled with the modern camera.
- Third-person camera passing through dungeon walls and large enemies. Mega Man's head is hidden when the camera is inside
  it.
- First person: walls being clipped at close range, and doors in town disappearing.
- First person: arm detached from the body when punching in town or firing while jumping.
- Thin gaps between flat terrain tiles.

### Removed
- **Invert Y Axis** option in the General menu, which had no effect.

## [0.1.0-beta] - 2026-11-17

Initial beta release.

### Added
- Modern controls for DualSense, Xbox and keyboard/mouse.
- Free camera in third and first person.
- Over-the-shoulder aiming, shots directed at the crosshair, and lock-on.
- Directional dodge and sprint.
- 3x draw distance, sky rendered at infinity, terrain without gaps at high resolutions, and a texture filter option.
- Mods menu with support for `.nrm` mods and `.rtz` texture packs.
- **Definitive Features** option to restore the behavior of the original port.

[Unreleased]: https://github.com/FilipeZuca/MegaMan64Recompiled-Definitive/compare/v0.4.1-beta...HEAD
[0.4.1-beta]: https://github.com/FilipeZuca/MegaMan64Recompiled-Definitive/compare/v0.4.0-beta...v0.4.1-beta
[0.4.0-beta]: https://github.com/FilipeZuca/MegaMan64Recompiled-Definitive/compare/v0.3.0-beta...v0.4.0-beta
[0.3.0-beta]: https://github.com/FilipeZuca/MegaMan64Recompiled-Definitive/compare/v0.2.0-beta...v0.3.0-beta
[0.2.0-beta]: https://github.com/FilipeZuca/MegaMan64Recompiled-Definitive/compare/v0.1.0-beta...v0.2.0-beta
[0.1.0-beta]: https://github.com/FilipeZuca/MegaMan64Recompiled-Definitive/releases/tag/v0.1.0-beta
