# C// (cee-slash-slash) game

## Building

### Prerequisites

Install: `cmake`, `gcc` (12.2), `make`, `libsdl2-dev`, `libsdl2-image-dev`, `libsdl2-ttf-dev`
(tested on Debian 12 and 13)

### Build

`CMake SDL2_App`

## Structure

`/src/` is a pre-provided framework I have built abstractions on top of, so ignore the code quality there.

All my additional code is kept in `/engine/` and `/game/` respectively.
The code is split between specific usages of features to form my game (in `/game/`),
and more general implementations of algorithms and control structures (in `/engine/`).
My goal was to detach "general engine logic" from "implementations specific to my game idea".

## Engine Features

- `vec2f` and `vec2i` cartesian co-ordinates in `engine/vec2.h`
- ECS-inspired physics engine using SAT (Separating Axis Theorem) to simulate rigidbodies performantly in `engine/phys.h`
- Advanced template abstractions over legacy codebase:
  - User-defined smart pointer in `engine/entity.h`
  - User-defined iterator in `engine/events.h`
  - Probably 
- OAML markup language parser `engine/oaml.h` with static polymorphism for nice object loading
- CMakeLists has instrumentation to run ASan LSan etc

## Tooling

The lines to link asan are commented for final submission, you might also want to use `-Og` instead of `-O3`

## How To Play

- `WASD` to move
- `F` to attack
- `M1/M2` to throw a steel chair
- `P` to pause
- `U` to unpause
- `M` to quick-return to the main menu

## Credits

- [Rougelike Dungeon Asset Bundle](https://trevor-pupkin.itch.io/roguelike-dungeon-asset-bundle)
- [Tiles](https://natancosta.itch.io/modicus-dungeon)
- [Pause Menu](https://pixel-salvaje.itch.io/free-falling-star-animation)
- [Icons](https://shikashipx.itch.io/shikashis-fantasy-icons-pack)
- [Items](https://sethbb.itch.io/32rogues)
- [Font](https://fonts.google.com/specimen/Pixelify+Sans)
The worse background art is done by me. The pause menu art has been altered to have "paused" as text on it.

All Licenced Under CC0 or equivalent free licencing terms.
