# Implementation log — AUTOCRAFT Android

This log separates source changes from successful builds and device validation. Never infer a successful build from the existence of build files.

## 2026-12-23 — C++-only native Android shell

### Implemented in branch `feature/android-full-blender-suite`
- Application entrypoint changed to Android framework NativeActivity.
- Kotlin app-source classes and Compose setup removed.
- Gradle build converted to Groovy DSL.
- CMake now builds `libmain.so`, NDK native app glue and the existing platform-neutral C++ scene engine.
- C++ UI bootstrap added using EGL/OpenGL ES 3, with toolbar, grid, wire-cube placeholder, native touch actions and timeline strip.
- C++ engine calls wired for primitive creation, object count, undo and redo.
- NanoSVG and stb_truetype integrated into the native target.
- Selected Lucide SVG assets bundled, with ISC license preserved.
- NanoSVG rasterizes icons during renderer initialization into a single texture atlas.
- UI solid shapes, icon quads and text glyphs are batched into three GPU submissions per frame.
- Full Blender feature inventory includes 3D and Grease Pencil 2D; platform porting matrix and all-native architecture documentation added.

### Inspected implementation facts
- Existing `android/core` is a standalone C++ scene prototype with primitive creation, transforms, deletion, undo/redo and validation.
- Existing BMesh CMake declares BKE, BLI, depsgraph, DNA, translation, allocator and optional external dependencies; it is not an isolated drop-in Android target.
- Grease Pencil editor CMake depends on BKE, animrig, BLI, BMesh, depsgraph, DNA, geometry, GPU, imbuf, window manager and curve-fit code.
- Video Sequencer and render CMake targets also depend on desktop window manager and other large subsystems; they require explicit Android platform adaptation.

### Build/test evidence
- GitHub source reads and branch updates succeeded.
- No Android SDK/NDK build was executed by this session.
- No debug/release APK artifact exists from this work.
- No physical-device runtime or performance test has been run.
- No Blender source subsystem is marked integrated.

### Known remaining work
- Verify wrapper scripts/JAR and Gradle 8.9 availability.
- Compile on CI with Android SDK 35, NDK r27 and CMake 3.22.1.
- Fix any compiler/linker/API incompatibilities reported by CI.
- Test NativeActivity lifecycle, surface recreation, touch input, icon/font rendering and app termination on ARM64.
- Replace the placeholder wireframe viewport with a renderer driven by actual scene mesh buffers.
- Add serialization, project recovery and GLB interchange.
- Begin Blender source integration only after dependency-closure builds and tests.
