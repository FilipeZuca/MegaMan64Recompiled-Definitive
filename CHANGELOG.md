# Changelog

All notable player-facing changes to MegaMan64Recompiled — Definitive. Format based on
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/); versions follow [Semantic Versioning](https://semver.org/)
(`0.x` = beta). The HD texture pack has its own version (shown below as "HD pack").

Each change goes under **Unreleased** when it lands; a release moves that block under its version and date and its
release notes are written from it. Categories: Added, Changed, Fixed, Removed, Known issues.

## [Unreleased]

### Added
- Stage select, in the Debug tab (only with debug mode on): 64 cutscenes, 64 maps, 40 dungeon areas and 20 boss fights in
  story order, one click to jump to any of them. Mega Man arrives with the life, weapons and items of your save, on a
  copy of it, so your save never changes. F5 repeats the stage, a switch keeps him from dying, and each stage can be
  marked OK or Bug (kept in `stage_marks.json`). `--stage <id>` on the command line opens the game right in a stage; the
  ids are in `assets/stages.json`. Two cutscenes that don't work yet are listed but disabled.
- Graphics menu: seven optional effects, all Off by default. **Ambient Occlusion** darkens corners and the places
  where things meet the ground. **Shadows** gives characters, enemies and objects a shadow with their real shape on
  the ground and the walls, sharp where it starts and softer farther away. It replaces the round shadow of the
  original game, which only Mega Man keeps, in the air, so you can see where you will land. **Cloud Shadows** makes
  the shadows of the clouds drift slowly over everything outdoors. **Water** gives the lake and the sea waves,
  reflections of the sky and the scene, sunlight on the waves and foam around what touches them. **Global
  Illumination** lets the ground, the walls and the characters tint what is around them with their color. **Bloom**
  makes the bright parts of the scene glow. **Depth of Field** (Off / Cutscenes / Always) keeps the characters sharp
  and blurs what is far behind them; with Always, it also focuses on your target while you aim, and only softens the
  far distance the rest of the time. They only touch the 3D scene, never the HUD, dialogue or menus, and change right
  away without Apply.
- Settings menu: **See Game** (V on the keyboard, Y / △ on a controller, or a click on the hint) shrinks the menu to a
  narrow column with only the options, so the game shows what each one changes. The same button brings the full menu back.

### Changed
- Debug mode: the interface debugger opens with F12 instead of F8, which is the HD pack key.
- Keyboard: Space also advances and skips dialogue and confirms answers, the same as E, so the hand stays on the keys.
  Holding it stops at a question instead of answering it. Backspace still works.
- Keyboard: Q goes back in every menu, next to E, which confirms. R turns the pages of the pause menu (it wraps around,
  so one key is enough) and its hint only shows on the screens that have pages. Backspace still works.
- Lock-on: when the target dies, the lock moves on to the next enemy near you, also one just past the edge of the
  screen, and pressing the button at that moment no longer drops it. A distant enemy in line with the camera no longer
  wins over one close by.
- Lock-on: the lock lets go after about a second when a wall, a cliff or the ground hides the target, for example after
  falling from a high place. A shorter cover, such as a tree you walk past, keeps it.
- Button legends are smaller and cleaner: no dark box behind them, a rounded font that matches the keys, a soft outline
  that keeps them readable on light backgrounds, and clear room between one action and the next.
- New keyboard and mouse icons: white rounded keys with clear letters, the same family as the controller icons.
- Third person camera in narrow passages and doorways: it keeps more distance, tilts down and widens the view, so Mega
  Man stays visible instead of the camera ending up inside his head.

### Fixed
- Characters and objects always use their detailed model. The game swapped them for simpler ones a few steps away, which
  showed as a sudden change of shape.
- The cutscene on top of the ocean tower: the sea fades into a haze at the horizon. It ended in a jagged edge, with the
  clouds of the sky showing through the water.
- Settings menu: with the keyboard or a controller the General tab stopped at Background Input and skipped Field of View,
  and the voice and sound effects volumes couldn't be reached.
- Settings: going down from the Graphics tab with a controller or the keyboard skipped straight to the last options. It
  now starts at the first one, and the list scrolls.
- Options: the "Turn" and "Slide" lines had an empty space where the strafe button goes. They now show L1, LB or A/D,
  following the device in use.
- Life and weapon energy gauges drawn too big and out of place in widescreen after starting with NEW GAME: the frame
  was stretched like a menu background and left its bars behind.
- After Reset in the pause menu, the title, Options and Load Data screens show the button legend and use the menu
  buttons again.
- Cutscenes with nothing drawn at the sides in widescreen after starting with NEW GAME (among them the ones after the
  first boss and inside the ship).
- A band next to the minimap arrow that came and went with the direction of the camera.
- Sky showing through holes in the wall of trees in the ship landing cutscene.
- The full screen dungeon map fills the width in widescreen instead of leaving black bars.
- MISSION START with gray bars at the sides in widescreen.
- The close-up of the door mechanism in the two tower cutscenes (forest and lake) showed the sky at the sides in
  widescreen.
- The night scene with the three servbots at the gate no longer flickers. The original game swaps two tints every
  frame, which a CRT blends into one; the scene now uses that blend.
- The Game Over screen no longer shows a button legend.
- Lock-on stayed on the little Servbots that jump out of a destroyed tank, which can't be hit. The lock now ignores
  them and anything else that shots go through.
- The green arrow of the item lists in the pause menu sits on its box again in widescreen, instead of over the button
  legend.
- Red dots on the title screen and pink outlines on the opening's clouds without the HD texture pack.
- The "continue" button is back in the corner of dialogue and tutorial boxes while they wait for you.
- Letting go of the lock-on left the camera tilted. It now eases back to the tilt it had before, unless you move it.
- A black strip at the bottom of the screen when the mayor thanks Mega Man in the office.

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
