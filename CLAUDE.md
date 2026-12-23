# CLAUDE.md — AUTOCRAFT 3D AI

## Mission and binding architecture decision

Build AUTOCRAFT 3D AI as a complete Android-first creative suite covering Blender's 3D pipeline and 2D Grease Pencil animation.

**The application is C++ only.**
- No Kotlin source code.
- No Java application source code.
- No Jetpack Compose.
- No Kotlin Gradle DSL.
- Android app logic, UI, viewport, scene engine, tools, input, persistence adapters and background jobs are C++.
- Build files use Gradle Groovy DSL.
- Android uses the framework-provided `android.app.NativeActivity` with NDK `android_native_app_glue`; this avoids a custom Java/Kotlin Activity class.
- A narrow C++ JNI adapter may call Android framework APIs if the NDK has no equivalent. It does not permit Kotlin/Java app layers.

Prisma 3D is only a reference for convenient mobile 3D interaction. It is not the product name or design to clone.

## Read before changing code

1. `README.md`
2. `docs/android/CXX_ONLY_ANDROID_ARCHITECTURE.md`
3. `docs/android/BLENDER_FULL_MOBILE_PRODUCT_SPEC.md`
4. `docs/android/BLENDER_ANDROID_PORTING_MATRIX.md`
5. The exact CMake/source files and tests for the subsystem being modified.

Do not invent source files, APIs, versions, tests or build results.

## Technology and build boundaries

- Android shell and UI: C++17, Android NDK, NativeActivity, native_app_glue.
- Build: Gradle Groovy DSL, Android Gradle Plugin, CMake.
- Initial renderer: EGL + OpenGL ES 3; evaluate Vulkan with on-device benchmarks.
- Scene engine: current independent C++ core under `android/core`, then progressive integration of Blender source modules.
- Icons: selected Lucide SVG assets, NanoSVG rasterization and cached GPU atlas.
- Text: native glyph atlas; no Compose or WebView.
- ABI priority: arm64-v8a.
- Keep Blender desktop CMake build separate and unchanged.

## Blender coverage

The target is the complete Blender creative workflow, not just modeling:
- Scenes, objects, meshes, curves, surfaces, text, attributes, modifiers and Geometry Nodes.
- Sculpt, texture/vertex/weight paint, UV and baking.
- PBR materials, shader nodes, lighting, cameras and render.
- Timeline, Dope Sheet, Graph Editor, NLA, actions, armatures, IK/FK and rigging.
- 2D/3D Grease Pencil, frame-by-frame drawing, onion skin, layers, strokes and modifiers.
- EEVEE/Cycles capabilities by Android hardware tier.
- Compositor, Video Sequencer, audio, Movie Clip Editor, masks, tracking and VFX.
- Physics, particles, cloth, rigid/soft bodies, fluid/smoke and caches.
- Assets, project compatibility, import/export, extensions and Python API after Android sandbox/ABI review.

Use `docs/android/BLENDER_FULL_MOBILE_PRODUCT_SPEC.md` as the authoritative feature inventory.

## Blender porting rules

Classify every subsystem:
- DIRECT: compiled and runtime-tested unchanged on Android.
- ADAPT: Blender implementation retained with dependency/platform changes.
- REPLACE-PLATFORM: Android replaces desktop window, input, file, surface, audio or lifecycle code.
- REIMPLEMENT-COMPATIBLE: only when a dependency is unavailable; preserve file/data semantics and add parity tests.
- DEFER-HARDWARE: retain feature/data model; expose device-tier, background, reduced-quality or remote execution.

Never mark compatibility from CMake inspection alone. Record transitive dependencies, external libraries, platform macros, source revision, licenses, build evidence, device tests, binary size and memory/time cost.

Do not try to compile the complete Blender desktop application by changing a single CMake option. Do not delete upstream source to hide dependencies. Keep source patches small and isolated.

## Android performance rules

- Never run expensive geometry, import, bake, simulation or save on the render thread.
- Use bounded worker pools, cancellation, progress, checkpoints and lifecycle-safe completion.
- Batch UI geometry and minimize draw calls/state changes.
- Cache Lucide textures and font atlas; never parse SVG in a frame loop.
- Use incremental dependency evaluation, mesh dirty flags and partial GPU updates.
- Stream assets; avoid duplicate CPU/GPU copies.
- Set explicit budgets for meshes, textures, undo history, caches and render targets.
- Adapt viewport quality/LOD to frame time, memory and thermal pressure.
- Test surface loss, process recreation, backgrounding and OOM recovery.
- Benchmark real ARM64 devices and state the device tier.

## Project and data integrity

- Keep project data editable: scene hierarchy, objects, materials, modifiers, node graphs, animation, strokes and assets.
- Keep native project schema versioned and migratable.
- GLB/glTF is the first interchange target; other formats are individually tested.
- Blender `.blend` compatibility is measured by supported data-block coverage and round-trip tests. Never silently drop unsupported IDs.
- Every scene mutation goes through typed commands with validation and undo/checkpoint semantics.

## AI tools

AI calls the same typed C++ command layer as manual tools. Each tool documents schema, units, validation, risk, bounds, undo, cancellation and error results. No arbitrary shell/Python/code execution by default. Destructive or external operations require explicit approval/checkpoints. AI cannot bypass memory, object-count, geometry or file-size limits.

## Licences and provenance

Preserve all Blender copyright/SPDX headers. Check each dependency, icon, font, asset, extension, model and dataset separately. Retain bundled Lucide, NanoSVG and stb notices. Maintain a software bill of materials before distribution. This is not legal advice.

## Required workflow

For each increment:
1. Inspect the current branch and exact implementation.
2. Select one small vertical slice with acceptance criteria.
3. Implement C++ and tests; avoid unrelated edits.
4. Run host tests and Android NDK/Gradle build where available.
5. Validate on device when possible.
6. Review performance, license, warnings and desktop impact.
7. Update the porting matrix, product spec and work log.
8. Report exactly what was implemented, compiled, tested and still blocked.

## Git rules

- Active task branch: `feature/android-full-blender-suite`.
- Never write to `main`.
- Do not force-push, reset, delete upstream modules or overwrite user work.
- Keep commits incremental and clearly named.
- Do not claim an APK exists unless the exact build artifact was generated and verified.

## Communication

Distinguish implementation, build, tests, device validation and remaining work. Never call the project a full Blender Android port until the acceptance tests and subsystem coverage justify that statement.
