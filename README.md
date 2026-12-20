# Canopy Snap

**Canopy Snap** is a momentum-based 2D jungle platformer built in **C++17** and **Raylib** using clean Object-Oriented Programming principles.

Swing from pendulum vines, tail-snap onto glowing anchors, smash through brittle barriers with kinetic pounces, collect gems, and outrun the rising spore rot across 7 handcrafted canopy levels.

## Levels

1. **High Roost Run** — Learn vine swinging, momentum transfer, and kinetic pounces.
2. **Bramble Sprint** — Tighter gaps, sharper turns, and faster pursuing rot.
3. **Sanctum Gauntlet** — A longer obstacle run to the canopy sanctuary.
4. **Misdirection Mire** — Watch out for fragile fake anchors and slick, oiled bark.
5. **Panic Pendulum** — Moving thorn logs paired with risky tail-snap pivot points.
6. **Sunk Cost Spire** — Vertical climb past falling debris to unlock a hidden golden tail-snap.
7. **Phantom Branch** — Mist-shrouded platforms reveal on approach and fade after a short timer.

## Controls

| Action | Input |
| :--- | :--- |
| Move / Pump swing | `A` / `D` or `Left` / `Right` |
| Jump / Wall jump | `Space`, `W`, or `Up` |
| Grab & swing on vine | Hold `Space` or `Left Mouse Button` |
| Tail-snap to anchor | `E`, `Shift`, or `Right Mouse Button` |
| Kinetic pounce (uses meter) | `Q`, `F`, or `Middle Mouse Button` |
| Restart level | `R` |
| Next level (victory screen) | `Enter` or `N` |
| Return to menu / Quit | `Esc` or `M` |
| Toggle hitbox debug overlay | `F1` or `Tab` |

## Architecture

The project is organized around polymorphic entities and a state-stack architecture:

- `GameState` / `GameStateManager` — Manages transitions between `MenuState` and `PlayState`.
- `Entity` — Abstract base class for all world objects (`Player`, `Platform`, `Vine`, `AnchorNode`, `BreakableBarrier`, `Hazard`, `Collectable`).
- `PhysicsEngine` — Axis-separated AABB collision resolution with one-way platforms, moving-platform carry, and gravity.
- `RotWave` — Rising and pursuing bio-engineered spore tide hazard.
- `ResourceManager` — Singleton texture cache with bilinear filtering for sprites and point filtering for pixel-art parallax layers.
- `ParticleSystem` — Singleton particle engine for speed trails, splinters, tail-snap sparks, and spore fog.
- `Animation` — Frame-accurate spritesheet animation controller.

## Project Structure

```text
.
├── CMakeLists.txt
├── README.md
├── assets/
│   ├── README.md
│   ├── stringstar fields/   # Parallax background layers
│   └── textures/            # Character sheet, props, thorns, trees, hanging vines
├── include/                 # Game class headers
└── src/                     # Game implementation and entry point
```

## Building & Running

### Prerequisites

- CMake 3.20+
- Ninja (or Make)
- A C++17 compiler (Clang / GCC / MSVC)
- [Raylib](https://www.raylib.com/) (on macOS: `brew install cmake ninja raylib`)

### Compile & Run

```bash
cmake -B build -G Ninja
cmake --build build
./build/CanopySnap
```

On Windows, run `.\build\CanopySnap.exe`.

## Asset Credits

- Parallax jungle layers from the *Stringstar Fields* asset pack (see `assets/stringstar fields/!readme!.txt`).
