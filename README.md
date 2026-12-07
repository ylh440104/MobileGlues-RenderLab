# MobileGlues RenderLab

MobileGlues RenderLab is an experimental rendering-core fork for exploring faster OpenGL ES execution paths on mobile GPUs, with Minecraft Java rendering as a primary workload.

The first experiment rewrites the Compute MultiDraw index-fusion path. The current upstream algorithm starts one invocation per output index and searches the draw-prefix table to find the source draw. This branch assigns one 64-thread workgroup to each non-empty draw. Each lane processes indices from that draw in a strided loop, so the hot path no longer does a per-index binary search; the command stream is compacted and the prefix-sum SSBO is removed.

This is a research fork, not a performance claim. Host-side C++ syntax checks, GLSL compute-shader validation, 63 focused index-mapping checks, and the existing host test suite pass. No Android NDK library or mobile GPU result is available yet. The new path may be faster for larger draws and slower when a frame contains many tiny draws. Keep the existing selectable backends for A/B measurement until device benchmarks confirm its value.

## Repository layout

- `MobileGlues-cpp/`: rendering core, shader conversion, EGL/GLES compatibility and tests.
- `MobileGlues-cpp/gl/multidraw.cpp`: Compute MultiDraw shader and dispatch experiment.
- `MobileGlues-cpp/gl/multidraw.h`: packed command record shared by CPU and compute shader.
- `MobileGlues-cpp/tests/`: upstream host checks and the added rewrite-contract check.
- `MobileGlues-cpp/3rdparty/`: upstream-pinned glslang, SPIRV-Cross, xxhash and Perfetto sources.

## Build and test

Run the host checks from the native core directory:

```
cd MobileGlues-cpp
sh tests/run.sh
```

The Android library build uses the root Gradle Android library project and its CMake configuration. Match the Android NDK version in `build.gradle.kts`, initialize the Git submodules, then build the `assembleRelease` variant. The native library has not yet been built or packaged for Android in this experiment.

Validate the shader independently with a GLSL ES 3.1 compute-shader validator. Before using it in a launcher build, compare the original and rewritten MultiDraw backends on the same device, game version, world, render distance, resolution, mods and thermal state. Record frame-time percentiles and GPU/CPU utilization, not only a short peak-FPS sample.

## Scope and limits

This fork changes only the Compute MultiDraw index-rebasing path. It does not rewrite the entire renderer, bypass shader translation, or claim a universal speedup. The host checks establish compilation and command-to-output mapping; they do not replace Android NDK builds, driver validation, correctness testing with Minecraft and mods, or on-device performance measurements.

## License

MobileGlues RenderLab follows LGPL-2.1. Third-party components retain their respective licenses; see `LICENSE` and the notices shipped with their source trees.
