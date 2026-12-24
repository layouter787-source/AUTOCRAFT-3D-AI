# AUTOCRAFT Android-to-Blender integration bridge

**Integration base:** Blender Android source commit `2ca6aa7b2800179e5e80ceff261168b274265e7a`  
**Branch:** `integration/android-blender-native`

## What this branch is

This branch starts from the pinned Blender Android upstream tree. It preserves the AUTOCRAFT Android C++ prototype under `android/` so its viewport, input handling, icons, and host-tested scene code can be migrated deliberately without overwriting Blender's implementation.

## Two different engines — do not confuse them

### Blender engine (upstream)

- Blender's real source is under `source/`, with BKE, DNA, dependency graph, editors, GPU, GHOST and creator code.
- Android builds the actual Blender application as `libblender.so`; `source/creator/creator_android.cc` reaches `creator_main()`.
- `build_files/cmake/platform/platform_android_gradle.cmake` builds and installs Blender first, then stages its shared libraries and runtime assets into `release/android`. Gradle packages that staged output; it does not compile the Blender engine itself.
- The upstream launcher is `release/android/app/src/main/java/org/blender/blender/BlenderActivity.java`, an SDL Java Activity. It loads SDL3 and Blender, prepares the runtime directory, and sets environment variables used by the native creator.

### AUTOCRAFT prototype (ported as a separate module)

- `android/core/` is an independent C++ scene/model prototype.
- `android/app/src/main/cpp/native_main.cpp` owns its current native rendering and interaction path.
- It uses NativeActivity/native_app_glue and OpenGL ES; the custom scene file format is not Blender's `.blend` format.
- It is not linked to BKE, BMesh, DNA, depsgraph, Blender editors, EEVEE or Cycles. Its mesh/material implementation is not a Blender replacement.

The imported `android/` project is intentionally retained as a migration reference. It is not silently wired into Blender's Gradle launcher and does not yet produce a Blender-powered AUTOCRAFT application.

## Non-negotiable integration gates

1. Keep Blender's source and its build system authoritative. Do not replace its core build files with the prototype's CMake project.
2. Reuse the prototype's touch-navigation/UI ideas only after the viewport data and operations are driven by Blender's real scene/dependency graph.
3. Implement and test a supported native lifecycle/window/input bridge. Merely changing the manifest from SDLActivity to NativeActivity is not enough: SDL/GHOST lifecycle, window, input, pause/resume and surface recreation all need a compatible implementation.
4. Package Blender's staged runtime, shared libraries and required assets. Missing required LFS/submodule/dependency payloads must remain a hard build failure.
5. Acceptance requires an ARM64 APK that links the real `libblender.so`, opens and saves a genuine `.blend` fixture, and passes runtime checks on Android. Host C++ tests or a successful prototype APK do not satisfy this gate.

## Immediate next implementation order

- Verify the upstream source tree and dependency submodule can be provisioned reproducibly.
- Establish a real Blender Android configure/build job using the pinned SDK/NDK/CMake toolchain.
- Define the C++-only Android lifecycle adapter against the exact SDL3/GHOST APIs in this pinned revision.
- Extract reusable AUTOCRAFT viewport presentation and touch-navigation code from the prototype; replace its independent scene backend with Blender-owned data and operators.
- Add .blend open/save and Android instrumentation smoke tests before expanding tools or workspace features.

## Current truth

The upstream Android platform work is an initial port, not a finished phone-first Blender UX. The imported AUTOCRAFT prototype is useful source material, not a complete Blender port. Neither fact should be hidden in status reports or APK labels.

## Native GHOST backend investigation

A Blender contributor has an open Draft/WIP proposal, PR #166113, that adds a native Android GHOST backend and makes SDL optional. Its native event loop is based on AndroidX GameActivity's native app glue; GHOST handles Android window lifecycle and translates touch/pen events, while the small Android Activity is changed from SDLActivity to GameActivity. The PR also adds multi-finger tap events and stylus input support.

This is a much better technical base for native C++ window/input handling than swapping SDLActivity for a bare NativeActivity. It does **not** mean the whole Android package has no Java: GameActivity still supplies the Android platform Activity layer. The rendering, Blender engine, GHOST backend and application behavior remain native C++; the proposal does not use Kotlin for the app UI.

The proposal is still marked Draft/WIP and is not merged upstream. Its two native-backend commits have now been imported into the **isolated candidate branch** `integration/android-blender-native-ghost` after the compatibility workflow confirmed that they apply cleanly and pass `git diff --check`. The clean baseline branch `integration/android-blender-native` remains unchanged. The candidate still requires a successful real ARM64 Blender build, APK packaging, and Android runtime validation before it can be promoted.

The candidate build is tracked by `.github/workflows/blender-android-arm64.yml`; the source import is tracked by `.github/workflows/apply-native-ghost.yml`.

Reference: Blender PR [#166113 — WIP: Android ghost native](https://projects.blender.org/blender/blender/pulls/166113).

## Android build pipeline findings (2026-12-24)

The prototype verification on this branch passes both C++ host tests and an ARM64 NativeActivity prototype APK build. This artifact is still the independent prototype and does not link Blender's engine.

The Blender ARM64 build has progressed through source checkout, Android dependency submodules, the pinned `startup.blend` asset and NDK installation. Two host-side blockers have been found and addressed in the workflow:

- Blender's cross-compilation helper tools require GCC 14 on the Linux host. The workflow installs GCC 14 and invokes the release target explicitly, keeping the Android target compiler under the pinned NDK toolchain.
- The Linux host dependency submodule's `libtbbmalloc.so` was still an LFS pointer. The workflow now materializes the host dependency LFS objects and verifies that `libtbbmalloc.so` is an x86-64 ELF before compiling host tools.

The current ARM64 candidate build is tracked by workflow run [51616024274](https://github.com/layouter787-source/AUTOCRAFT-3D-AI/actions/runs/51616024274). The independent baseline build is run [51616016078](https://github.com/layouter787-source/AUTOCRAFT-3D-AI/actions/runs/51616016078).

**Promotion gate remains unchanged:** an APK must contain the actual ARM64 `libblender.so`, launch successfully, and open/save a genuine `.blend` fixture before it can be called a Blender-powered AUTOCRAFT build. Device testing remains a separate required gate.
## Android touch-navigation mapping

The native Android input path now separates 2-finger navigation from 3-finger pan. This avoids requiring a physical Shift key for moving the 3D view:

- One finger: normal Blender pointer interaction (select, click, drag the active tool).
- Two-finger drag: trackpad navigation/orbit in the 3D View.
- Pinch: zoom.
- Two-finger twist: view rotation event.
- Three-finger drag: dedicated pan event, mapped to Blender's existing Shift-trackpad pan binding.
- Two-finger tap: undo; three-finger tap: redo; four-finger tap: toggle the current area full-screen.

The three-finger pan subtype is emitted only by the Android GHOST backend. It is routed to the existing `MOUSEPAN` event with a synthetic Shift modifier for that event only; it does not alter the physical keyboard modifier state or desktop navigation behavior. Gesture mapping must still be verified on an actual Android touchscreen after a successful APK build.
## Android target dependency LFS finding (2026-12-24)

The ARM64 compile advanced beyond host-tool generation and failed when the linker reached `lib/android_arm64/zstd/lib/libzstd.a`. That file was a Git LFS pointer rather than an archive (`ld.lld: unknown directive: version`). This is a target dependency checkout problem, distinct from the already-fixed Linux host TBB pointer.

The Android build workflow now explicitly runs LFS pull/checkout inside the `lib/android_arm64` submodule, verifies the Zstandard file begins with the ar archive magic, and checks every LFS-tracked target dependency for leftover pointer text before starting the Android compile.

Latest candidate workflow after this correction: [51617974954](https://github.com/layouter787-source/AUTOCRAFT-3D-AI/actions/runs/51617974954). The earlier run [51616024274](https://github.com/layouter787-source/AUTOCRAFT-3D-AI/actions/runs/51616024274) failed at the Zstandard pointer and did not produce an APK.
## Android launcher security

The exported `GameActivity` launcher no longer accepts arbitrary command-line arguments from external apps. The previous debug-oriented `args` intent extra could have allowed another app to request scripting options such as `--python-expr`. That input path has been removed; Android `ACTION_VIEW` document opening for `.blend` files remains available. Developer diagnostics should be supplied only by an explicitly controlled debug build, not by an exported production intent.
