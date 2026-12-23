# Implementation log — AUTOCRAFT Android

This log separates source changes from successful builds and device validation. Never infer a successful build from the existence of build files.

## 2026-12-23 — C++-only native Android shell and scene viewport binding

### Implemented in branch `feature/android-full-blender-suite`
- Application entrypoint changed to Android framework NativeActivity.
- Kotlin app-source classes and Compose setup removed.
- Gradle build converted to Groovy DSL; Gradle 8.9 wrapper added.
- CMake builds `libmain.so`, NDK native app glue and the platform-neutral C++ scene engine.
- C++ UI bootstrap uses EGL/OpenGL ES 3, with toolbar, viewport grid, timeline strip and native touch handling.
- C++ engine calls handle primitive creation, undo and redo.
- Scene engine now exposes a mutex-protected render snapshot containing object IDs, names, actual triangle geometry and transforms.
- The viewport renders wire edges from the mesh triangle indices and applies object scale, XYZ rotation, translation and orbit-camera projection.
- Scene snapshots are copied only after mutations, not every frame.
- Native UI batches solid geometry, Lucide icon quads and text glyphs into three GPU submissions.
- Lucide SVG assets are rasterized once at renderer initialization into a shared texture atlas.
- Native system font glyphs use stb_truetype.
- Added host test coverage for snapshot mesh contents, transforms, delete and undo consistency.
- Added Grease Pencil 2D and full Blender feature inventory, Android porting matrix, C++-only architecture and third-party notices.

### Build/test evidence
- GitHub Actions run `51266096605` succeeded on commit `73385cc4e5bb75717e2fd436acd8ef46afb078fa`.
- The host C++ core configure, build and ctest steps passed.
- The Android ARM64 debug APK build and artifact upload steps passed.
- After that successful run, scene snapshot API, snapshot tests and actual mesh-wireframe viewport binding were added in later commits. Those latest changes still require another CI build.
- No physical-device installation or runtime/performance test has been run.
- No Blender source subsystem is yet integrated into the Android core.

### Current limits
- The current viewport draws real mesh wire edges with perspective projection; it is not yet a complete shaded 3D renderer.
- The tool shelf contains several visual placeholders; move/rotate/scale, sculpt, draw, animation and project save/open are not all implemented yet.
- The native scene core is still an independent prototype, not Blender BKE/BMesh.
- Grease Pencil drawing, onion skin and 2D timeline are product scope only at this point, not implemented features.
- A successful CI build is not a physical-device or thermal benchmark.

### Next engineering sequence
1. Re-run CI after the scene snapshot/viewport update and correct all new build failures.
2. Add selection/picking and working move/rotate/scale commands tied to the rendered object.
3. Add project persistence and GLB import/export with round-trip tests.
4. Integrate the first Blender source dependency closure behind the C++ command API.
5. Continue Blender subsystem work in the order recorded in the porting matrix.
