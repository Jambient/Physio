# Physio

A multithreaded sphere physics simulation in C++, using a uniform grid broadphase
and an impulse-based solver with warm starting.

The full write-up with more details can be found on my portfolio:
**[Portfolio write-up](https://jamesdaygames.com/projects/multithreaded-sphere-physics/)**

![A column of spheres dropping into a box and splashing against the walls](images/demo.webp)

![Spheres coloured by solver slab](images/solver_slabs.webp)

*The solver splits the spheres into slabs. Contacts inside every slab are solved in parallel, then
contacts across the orange borders are solved in a second parallel pass.*

![Close-up of shaded spheres which using sphere imposters ](images/imposter_split.webp)

*Each sphere is a flat camera-facing square, with the sphere shape and shading worked out per pixel.
The right half shows the squares.*

## Building

Requires Windows, Visual Studio 2026 (MSVC) and CMake 3.28 or newer. GLAD is already built in `third_party/`.

```sh
cmake --preset msvc
cmake --build --preset release
```

Executables are written to `build/bin/Release/` (or `build/bin/Debug/`). Debug builds
enable the memory tracker.

## Running

`physio.exe` is the windowed app:

| Input              | Action                          |
| ------------------ | ------------------------------- |
| Hold right mouse   | Look around                     |
| W / A / S / D      | Move                            |
| Q / E              | Move down / up                  |
| Hold Shift         | Move slowly                     |
| Space              | Pause / resume                  |
| N                  | Step once while paused          |
| H                  | Hide / show the UI              |
| Drag wall handles  | Resize the box                  |

The Controls window also has the time scale, scene, physics, camera and rendering
settings.

`physio_bench.exe` runs the simulation headless and writes timings to a CSV.
