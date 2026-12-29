# BaseOpenGL CCC

C++17 / OpenGL 4.1 base project for Visual Studio 2022.

## Setup

Double-click `setup.bat`. It checks Git, CMake and Visual Studio, lists what will be
downloaded, asks you before starting, then builds and opens the solution.

By hand:

```
cmake --preset vs2022
cmake --build --preset debug
```

After that, use `build.bat`: it only builds what changed, then starts the app. It also finds the files that were added or
removed. `build.bat norun` does not start the app, `build.bat release` makes the fast version. If the app is still open, it
asks you to close it, because Windows cannot replace a running program.

If you move or rename the folder, run `setup.bat` again: it recreates `build` for you.

The solution is `build/BaseOpenGL CCC.sln`. Press F5 to run.

## Exporting a game

**Export this level as a game...** in the **Scene** panel makes `exports/<name>/<name>.exe` (for a Mac, see **Windows and Mac**). This single file is the whole
game: the program, the scene, and the textures, models and shaders it uses. Send it alone. It needs Windows 64-bit and a
graphics card with OpenGL 4.1, and nothing to install.

- With **With my paintings, textures, books and blocks**, what you added while playing the level in the editor is the start
  of the game. Without it, the player starts with an empty museum.
- The first change made by the player creates one folder next to the .exe, `resources`, with only what is theirs: their
  images, `showroom.json` and `input.json`. Delete it to start again as in a new game.
- The first export builds the Release version, which takes several minutes. The next ones are fast. The bar shows the files
  compiled, then added to the .exe.
- The icon is asked before each export: an image (256 x 256 is best), or **No icon**. It is put in the .exe and used by the window.
- Models must be in `resources`. A model dropped from another folder stops the export, with a message.
- Each change of the player is saved at once. **Save my configuration**, in the pause menu, writes everything, even what was
  never changed: all the controls (`input.json`) and the room (`showroom.json`). A later version of the game with other
  defaults then keeps them. Only a picture that is no longer in the game would be missing.
- Exporting again with the same name replaces the .exe, but not the `resources` folder of the player.
- The menus and panels of the game have their own look, `UI::GameStyle`: colors, sizes and fonts are at the top of
  `GameStyle.cpp`. They are the same when you play in the editor.
- The crosshair belongs to the level: **Crosshair**, in the Scene panel.
- The licenses of the free libraries are in the pause menu: it is their condition.
- The messages of the game go to a `.log` file in the temporary folder (`%TEMP%`).

It is the same program as the editor. The files are added at the end of the .exe by `Core::Pack`, and read with
`Core::ReadFile`. The program finds them at its end: `Core::IsStandalone()` is true. The files are not visible, but they
are not encrypted.

## Controls

Change them in the **Controls** panel, or in `settings/input.json`. These are the defaults:

| Input | Editor | Game |
|---|---|---|
| Mouse | Look (hold the right button) | Look |
| W A S D | Fly | Move |
| E / Q | Up / down | Use (E) |
| Space or scroll | Zoom (scroll) | Jump |
| Ctrl or C | | Crouch |
| Shift | | Sprint |
| Left Alt | | Walk |
| R | | Respawn at the last checkpoint |
| Tab | | Free / capture the mouse, to use the panels while playing |
| Ctrl+S | Save the scene | |
| Esc | Quit | Pause |

Everywhere: F1 wireframe, F2 show / hide the panels, F3 play / edit, F4 PS2 look, F5 reload shaders, F11 full screen / window (also in an exported game).

In `input.json`, letters are positions on a US keyboard: `W` is the Z key of an AZERTY keyboard. The app shows
the letters of the real keyboard. Combinations are written `Ctrl+S`, the mouse `MouseLeft`, `Mouse4`, `ScrollUp`.
Delete the file to get the default controls back.

In the code, ask for actions and never for keys: `input.WasPressed(Action::JUMP)`. To add an action: one line in
`Input/Action.h` and one in `Input/Action.cpp`; it then appears in the panel and in the file.

## States

`States/` has one class for each mode of the app: `EditorState`, `PlayingState`, `PausedState`, `PanelState`
(a window of the game, for example the images of the museum), `LevelCompleteState`.
A state asks for a change with `m_context.m_states.Request(...)`, applied between two frames. `Core/StateMachine.h`
is generic: a player with abilities (ladder, dash) can use its own.

## Scenes

Each level is one file in `resources/scenes`. Choose, save and create them at the top of the **Scene**
panel. The movement, camera and PS2
settings of the **Player** and **Retro** panels are saved in the scene, so each level has its own feel.
The first scene opened is `m_firstScene` in `App.h`.

Playing (F3) never changes the level: coins, doors and checkpoints of the current attempt are in
`Gameplay/GameSession`, and go back to their place at each restart.

An object is a shape with optional gameplay parts, which can be combined:

| Part | Fields | Effect |
|---|---|---|
| `collectible` | `kind`, `value` | taken on contact, counted by kind |
| `door` | `openOffset`, `speed`, `startsOpen` | slides when a button targets its `id` |
| `interactable` | `prompt`, `distance`, `targets`, `requires` | look at it and press E; `requires` asks for collectibles |
| `trigger` | `type`: `checkpoint`, `kill`, `exit` | invisible zone, outlined in the editor |
| `repeat` | `role`: `copy`, `move`; `step`, `every` | what happens to the object when the room is expanded |
| `expandZone` | `prompt`, `maximum` | zone where the player can expand the room |
| `customImage` | `slot`, `label`, `prompt`, `isPicture`, `proportions`, `choices` | shows an image chosen by the player |
| `bookshelf` | `label`, `editable`, `prompt` | books with titles written by the player |
| `nameplate` | `label`, `editable`, `prompt` | plate with a name written by the player |
| `infoPanel` | `title`, `text`, `editable`, `prompt`, `range`, `height`, `side` | text next to the object when the player comes close |
| `adjustableHeight` | `slot`, `label`, `minimum`, `maximum` | slider in the P panel, moves the objects with the same slot |
| `blessing` | `prompt`, `text`, `cooldown`, `effect` (pillar, concave, cup, spiral, rings), `duration`, `range`, `color`, `speedBonus`, `speedDuration`, `sound`, `soundVolume`, `soundMode` (once, loopHalo, loopSpeed) | E near the object: big text, halo and more speed, then a wait shown by a circle around the crosshair |
| `fitPicture` | `distance`, `isMargin` | takes the shape of the picture next to it: frame, board behind the painting. `isMargin`: the player chooses its color |
| `hover` | `height`, `duration` | goes up and down around its place |
| `sound` | `file`, `when` (start, use, signal), `mode` (once, loop), `volume`, `pitch`, `distance`, `prompt` | music, a fire, an object the player uses |
| `lamp` | `color`, `intensity`, `range`, `direction`, `angle`, `flicker`, `glow` | spotlight. The 48 closest ones are used, without shadows |

```json
{
  "name": "Gate button",
  "model": "cube",
  "position": [-2.1, 2.7, -33.62],
  "scale": [0.4, 0.4, 0.2],
  "interactable": {
    "prompt": "Open the gate",
    "targets": ["gate"],
    "requires": { "kind": "key", "count": 1 }
  }
}
```

`model` is `cube`, `sphere`, `plane`, or a file relative to `resources`. Missing values use the default.
`texture` is an image relative to `resources`. `tiling` is its size in the world in meters, or 0 to stretch it on the shape.
In the panels, an orange arrow appears next to each value that is not saved: it puts back the saved one, and only this one.

After editing a file by hand, press **Reload** in the panel. Comments are accepted, but lost when the app saves.

### Adding a behaviour

Each gameplay part is a class in `Gameplay/Behaviours`. For a new one:

1. Write the class, for example `JumpPad`. `Describe` lists its settings, and the `On...` functions say what it does:

```cpp
class JumpPad : public Behaviour
{
public:
	void Describe(FieldVisitor& fields) override { fields.Add({ "strength", "Strength", "", 1.f, 30.f }, m_strength); }
	void OnTouch(GameSession& game, const Resources::SceneObject& object) const override;

	float m_strength = 12.f;
};
```

2. Add its line in `RegisterBehaviours`, in `BehaviourRegistry.cpp`: `registry.Add<JumpPad>("jumpPad", "Jump pad");`

Saving, loading, the editor and the export then work without any other change. All the events are in `Gameplay/Behaviour.h`,
and what a behaviour can do to the game is in the "For the behaviours" part of `GameSession.h`.
The events are `const`, because playing must not change the level: see `Door` for a value that changes during the game.

## Prefabs

The ready-made objects of **Add object...** are files in `resources/prefabs`: one object each, written like in a scene,
without its position. To make one, select an object and use **Save as prefab...**. To remove one, delete its file.

The objects stay linked to their prefab. The scene only contains what is different on each one:

```json
{ "prefab": "coin", "position": [0, 1.3, -8.5], "collectible": { "value": 5 } }
```

- **Edit the prefab** in the **Prefabs** panel, or with **Edit prefab** on a selected object. All its objects change at
  the same time, in the other levels too when they are opened. The file is saved at each change.
- **Edit an object** as usual. The values changed on it are listed under its prefab, and stay when the prefab changes.
- **Apply** puts the changes of the object in the prefab. **Revert** forgets them. **Unlink** makes it independent.
- The position, the id and the targets of a button always belong to the object.

If the file of a prefab is deleted, the levels use the last version they were saved with.

## Museum

`museum.json` is a corridor made of blocks of 6 m: a floor, a roof, two walls and two paintings. Two columns with a torch end
every third block. In the game (F3):

- look at a painting and press **E** to choose its image, and those of the walls, the floor, the frames and the columns;
- look at the golden plate under a painting to read its name. Press **E** to write it;
- press **P** to change the textures of the room while walking. The mouse is free: hold the right button to look around, and
  drag the title of the panel to move it. **Frame height** moves the frames, the paintings and the plates together;
- look at the books of a column: a transparent list shows their titles. Press **E** to write them, up to 20 for each column;
- go to the wall at the end and press **E** to add a block.

Images are png, jpg, jpeg or bmp, chosen in a window or dropped on the game while the panel is open. They are copied to
`saves/museum`, so the original files can be moved. The biggest ones are reduced to 2048 pixels.

```
saves/museum/showroom.json   number of added blocks, the image of each place, the titles of the books and the names of the paintings, and the height of the frames
saves/museum/images/         the imported files
```

To start again from zero, use **Clear pictures and titles** in the **Scene** panel, or delete `saves/museum`. For an exported game, see **Exporting a game**.

The panel shows the best size for each image:

| Image | Best size | How it is placed |
|---|---|---|
| Painting | 1170 x 1024 (8:7) | whole, and the frame takes its shape |
| Wall, floor | 1024 x 1024, seamless | one image covers 3 x 3 m, so each block has a whole number of them |
| Frame | 2048 x 256 | along each side, the top of the image is outside |
| Column | 512 x 1536 | once around the 3 sides, from the floor to the roof |

An image of another shape is cut for the frames and columns, and stretched into a square for the walls and the floor.

### Entrance

The first two blocks have no paintings. The player starts in the first one, with the altar and the wolf
behind, between two columns. Two others mark the start of the gallery (`museum_altar`, `museum_wolf`, `museum_candle` prefabs).

### Columns

A column is a base, two rows of books, then the column. There are three models: `column.obj` (on a wide bookcase),
`column_niche.obj` (books inside the column, under an arch) and `column_round.obj` (round column on a bookcase). Choose
another **Model** in the `museum_column` prefab.

The titles are drawn on the books by `Gameplay/BookSpines`, on a copy of `models/books.png`. Any object can have books:
give it the **Bookshelf** behaviour, and a model with a material named `KeepBooks`. A material whose name starts with `Keep`
keeps its texture when the object has its own.

### Nameplates

The plate is a part of `models/frame.obj`, with a material named `KeepPlate`. `Gameplay/PlateText` engraves the name on a copy of
`models/nameplate.png`. Any object can have one: give it the **Nameplate** behaviour, and a model with this material.

### Texts to read

Each behaviour can give a text with `Behaviour::Read`: the shelves and the plates while the player looks at them, an
**Information panel** when he is close, as on the altar. `UI::DrawReadingPanel` draws them all. Uncheck **Editable** to let
the player read only.

### Looks

**Look** at the top of the **Retro** panel changes the PS2 effects, the light, the fog and the background at once. They are
ordinary values of the panels: adjust them, then save the level. They are listed in `ScenePresets.cpp`. See also **Presets**.

### Wood textures

`resources/textures/wood` has at least eight textures for each part: `wall_1` to `wall_8`, `floor`, `frame`, `column` and `roof`.
1 to 3 are low-res wood. 4 to 8 are pixel art, 64 x 64: stone keep, sandstone hall, frost manor, royal salon and forest
library. They are made for the looks **Lantern inn**, **Moonlit ruins**, **Golden hour** and **Pixel diorama**, which show their pixels as squares.
9 is for the walls, the columns and the roof only: the wood of 1 covered with old vines (style **Old vines**).
The player chooses them in the **Room** tab of the image panel, one by one or with a **Style**. The styles are in
`styles.json`, in the same folder. A new file named like the others, for example `wall_4_name.png`, is added to the list.

To change the texture a new game starts with, open its prefab (for example `museum_wall`) in the **Prefabs** panel and choose another **Texture**.
An image chosen by the player in the game replaces it.

Any level can use this. The objects with `repeat` and the role `copy` are the block to add, moved by `step` each time, and
those with the role `move` go back to make room (the last wall, the zone). A `customImage` without `slot` uses the id of the object: one
image for each. With the same `slot`, objects share one image, like the walls.

## Player movement

`Physics/CharacterController` simulates the player at 64 or 128 ticks per second, with the
CS:GO values by default. Everything can be tuned in the **Player** panel; the values are
saved with the scene. The defaults of new scenes are in `MovementSettings` in `CharacterController.h`.

- **CS:GO strict** on: speed is capped at each jump, and landing costs some speed and jump height.
- **CS:GO strict** off: air strafing gains speed without limit.
- **Sprint** (Shift): hold it while going forward. **Sprint factor** multiplies the run speed, **Sprint FOV** is added to the FOV.
- To gain speed in the air, release W, hold A or D, and turn the view smoothly to the same side.

Collisions use one axis-aligned box per object with **Solid** checked. A rotated object gets
the box around it, and an object with a hole (the torus) is a full box.

## PS2 look

`LowRenderer/RetroRenderer` draws the scene in a small image, then processes it. Each effect has
its checkbox and sliders in the **Retro** panel; the values are saved with the scene, and the defaults are in `RetroSettings.h`.

| Shader | Effects |
|---|---|
| `VertexShader` | vertex lighting, PS1 wobble |
| `FragmentShader` | texture loss, fog, PS1 texture warp |
| `RetroBloom` | bloom. **Lamp glow** is only for the flames |
| `RetroColor` | 15-bit color, dithering |
| `RetroScreen` | upscale, TV blur, interlacing |

Edit a shader while the app runs, then press F5.

## Presets

To use the same values in several levels:

- **Look**, at the top of the **Retro** panel: PS2 effects, light, fog and background;
- **Controller**, at the top of the **Player** panel: movement, camera (bob, roll, dip), FOV, tick rate and mouse sensitivity.

**Save as...** keeps the values of now under a name. When you then move a slider, the list shows "(changed)": **Save** puts the
new values in the same preset, and choosing it again in the list forgets them. The presets of the program cannot be replaced.
Choosing a preset only changes the panels, so save the level to keep it there.

**Copy** and **Paste** do the same without a file: copy in a level, paste in another. Each behaviour of an object also has
these two buttons, and **Paste behaviour** adds a copied one to an object that does not have it.

Each preset is a file in `presets/looks` or `presets/controllers`. **Folder** opens it: copy a file from there to give it to
someone, or put one there to use it.

## Sounds

Put wav, mp3, flac or ogg files in `resources/sounds`: they are then in the lists of the editor.

- **Footsteps**: in the Player panel, saved with the level. A file with several steps is cut by itself at its silences, and
  each step is heard when the head is at its lowest point: change **Bob stride** to change the rhythm.
- **Blessing**: in its behaviour. Any other object: give it the **Sound** behaviour.
- **Volume**: in the pause menu and the Player panel, kept in `settings/audio.json`. The export window
  asks for the volume of a new player.

From the code, a behaviour calls `game.PlaySound(object, request)`. `GameAudio` plays it with `AudioManager`, which is made
with miniaudio. An exported game only contains the sounds that its level uses.

## Windows and Mac

macOS stops at OpenGL 4.1, so the whole project only uses that version, on Windows too: what you test is what a Mac runs.

- `LowRenderer/Gpu` creates and reads everything on the graphics card. Add new needs there, with functions of OpenGL 4.1.
- The shaders start with `#version 410 core`.
- `src/Core/Platform` has one file for each system: windows to choose a file, folders, full screen... Only the one of the
  computer is compiled.
- The files of an exported game are at the end of the .exe on Windows, and in `Contents/Resources/game.pack` on a Mac.

### Making a game for a Mac

In the export window, check **Mac**: it makes `exports/<name>/<name>-mac.zip` with `<name>.app` inside, in a few seconds
and without a Mac. It holds the level only, like the .exe: no editor.

It needs the program compiled for a Mac, in `mac/Game`. Only a Mac can compile it, so GitHub does it when code is pushed:
**Actions** tab of the repository, **Mac**, last run, **Game-mac** at the bottom. Extract the file `Game` in the folder `mac`.
Take a new one when the C++ code changed. A change of a level, a shader, a picture or a sound does not need it.

On the Mac: open the .zip, then the app. The first time macOS refuses, because the game has no paid certificate of Apple:
**System Settings > Privacy & Security > Open Anyway**. What the player makes is in `~/Library/Application Support/<name>`.

## Loading a model

Drop a file on the window, or put it in `resources/models` and use **Add object...** in the panel.
Formats: obj, fbx, gltf, glb, dae, stl, ply. Keep the .mtl and textures next to the model.

## Layout

```
CMakeLists.txt            the application target
cmake/Dependencies.cmake  library versions and downloads
configuration/            template for the generated resources path
dependencies/GLAD/        generated OpenGL 4.5 core loader
include/ and src/         same folders on both sides:
    App                   window, input, main loop
    Core/                 paths, Platform (Windows), JSON files, StateMachine, OpenGL debug messages
    Export/               GameExporter
    Audio/                AudioManager: loads and plays the sounds
    Gameplay/             Behaviours/, BehaviourRegistry, GameSession (game in progress), GameSimulation (player),
                          Showroom (images and blocks of the player)
    Input/                Action, Binding, InputManager
    LowRenderer/          Camera, CameraEffects, Light, Lamp, Mesh, Primitives, Framebuffer, RetroRenderer
    Physics/              AABB, CollisionWorld, CharacterController, Transform
    Resources/            Shader, Texture, Model, ResourcesManager, Scene, GameSettings, SceneManager, SceneSerializer,
                          ObjectSerializer, PrefabLibrary, ImageImport
    States/               editor, playing, paused, panel, level complete
    UI/                   ImGui panels of the editor. Menus, panels and HUD of the game: see GameStyle
resources/                scenes, prefabs, shaders, models, textures
presets/                  looks and controllers saved from the panels
settings/                 preferences of the person at this computer (input.json)
saves/                    what the player made (museum)
```

New `.h` and `.cpp` files placed in `include/` and `src/` are added at the next build.

## Libraries

| Library | Version | License |
|---|---|---|
| GLFW | 3.5.1 | zlib |
| GLM | 1.0.3 | MIT |
| Assimp | 6.0.6 | BSD 3-Clause |
| Dear ImGui | 1.93.1 | MIT |
| nlohmann/json | 3.12.0 | MIT |
| stb_image | commit 2186693 | MIT / public domain |
| GLAD | 0.1.36 (generated) | MIT / public domain |
