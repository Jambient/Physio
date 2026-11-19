# Physio

A multithreaded sphere physics simulation using a uniform grid broadphase.

## Building

Requires Windows, Visual Studio 2026 (MSVC) and CMake 3.28 or newer. Dependencies
(freeglut and Dear ImGui) are downloaded and built automatically on the first configure.

```sh
cmake --preset msvc
cmake --build --preset release
```

The executable is written to `build/Release/physio.exe` (or `build/Debug/`). Debug builds
enable the memory tracker.
