# MobileGlues RenderLab

MobileGlues RenderLab is an experimental rendering-core fork for exploring faster OpenGL ES execution paths on mobile GPUs, with Minecraft Java rendering as a primary workload.

The first experiment replaces MobileGlues' Compute MultiDraw index-fusion dispatch. The upstream path launches work across the fused index stream and searches for the source draw per output index. This branch assigns one 64-thread compute workgroup to each non-empty draw, so lanes cooperate over that draw's indices without a per-index binary search. It also compacts empty draws out of the command stream and removes the prefix-sum SSBO from this path.

This is a research fork, not a performance claim. The new path has passed host-side C++ syntax checks, GLSL compute-shader validation, focused mapping checks for 8-, 16-, and 32-bit indices, and the existing MobileGlues host test suite. It has not yet been built with the Android NDK or measured on a mobile GPU. Workgroup-per-draw may help when draws contain enough indices; workloads with many tiny draws may not benefit. Keep the upstream backend available for comparison until device benchmarks confirm the result.

## Repository contents

- `MobileGlues-cpp/`: renderer implementation and upstream project structure.
- `MobileGlues-cpp/gl/multidraw.cpp`: rewritten Compute MultiDraw shader and dispatch path.
- `MobileGlues-cpp/gl/multidraw.h`: expanded per-draw command record used by the compute shader.
- `MobileGlues-cpp/tests/`: upstream host-side tests.
- `MobileGlues-cpp/3rdparty/` and `MobileGlues-cpp/include/ska/`: pinned third-party source dependencies needed to build the core.

## Current experiment

The rewritten path preserves the existing guards and fallback behavior for unsupported primitive modes, primitive restart, invalid element-buffer ranges, and driver workgroup limits. It compacts non-empty draw commands, uploads one command record per active draw, dispatches one workgroup per active draw, and performs one fused indexed draw after the compute barrier.

No application integration or Android AAR is included yet. This repository is intended for iterative source experiments and repeatable renderer benchmarks before any launcher adopts a change.

## Checks run

Run the existing host checks with:

```
cd MobileGlues-cpp
sh tests/run.sh
```

The compute shader can be checked with a GLSL ES 3.1-capable validator. The native path should also be compiled with the Android NDK and tested on target devices before being used in a release build.

## License

MobileGlues RenderLab follows the upstream MobileGlues LGPL-2.1 license. Third-party components retain their own licenses; see `LICENSE`, `MobileGlues-cpp/3rdparty/`, and the vendored dependency notices.