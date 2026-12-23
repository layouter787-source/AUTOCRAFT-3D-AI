# Blender Android upstream integration audit

**Date:** 2026-12-23  
**AUTOCRAFT branch:** `feature/android-full-blender-suite`  
**Purpose:** choose a real Blender-engine integration path rather than expanding the standalone viewport prototype indefinitely.

## Finding

The current APK is not Blender on Android. The Android CMake target under `android/app/src/main/cpp/CMakeLists.txt` builds `libmain.so`, NDK `native_app_glue` and the independent `android/core` library. It does not link Blender's BKE, BMesh, DNA, dependency graph, Draw/GPU, editors, animation or render libraries. The `android/core` scene objects, file format and command history are AUTOCRAFT-specific prototypes.

The 2026-12-23 viewport commit improves perspective projection and touch navigation only. It does not change this engine boundary. There is still no Blender-compatible material system, edit mesh, sculpt, Grease Pencil, node editor, Blender file compatibility, EEVEE or Cycles in the APK.

## Upstream Blender Android work

The upstream Blender repository has an `android` branch at commit `2ca6aa7b2800179e5e80ceff261168b274265e7a` (2026-11-30). Its Android platform work is associated with WIP/Draft PR #164188.

The upstream work includes real Blender cross-compilation/build-system changes, Android-specific platform CMake files, dependency-builder changes, host code-generation tools, Android packaging/staging and a Blender shared-library entry point. It is the correct technical starting point for a real engine port.

Important upstream constraints:
- The PR is marked WIP/Draft and describes initial Android platform support, not finished mobile product parity.
- Its initial platform work deliberately separates tablet multi-touch and pen UX into additional work.
- Its documented Android launcher currently uses an SDL/Java Activity to load the native Blender shared library and extract runtime assets. This conflicts with AUTOCRAFT's current no-Java application rule. The upstream discussion identifies a native Android GHOST backend as the longer-term direction; AUTOCRAFT must audit that boundary before adopting the launcher.
- The dependency closure is substantial. It includes Android-specific prebuilt libraries and host-side code-generation tools; compiling only the top-level app with the small NDK wrapper does not build Blender.

## Why a blind merge is unsafe

The AUTOCRAFT feature branch and upstream Android branch have diverged substantially. The GitHub compare operation against the upstream Android commit reports 2,627 commits unique to the AUTOCRAFT branch and 227 unique to the upstream Android side, with a shared merge base. The upstream PR itself also reports conflicts against Blender main in several build/dependency files. A direct merge without rebasing and conflict review risks losing newer Blender source or applying Android-specific build logic to incompatible dependency revisions.

## Required integration strategy

1. Pin both the Blender source revision and the Android platform patch set. Rebase/port the Android platform changes onto the newer Blender source instead of replacing the complete source tree.
2. Port and validate the Android cross-compilation toolchain, dependency recipes, prebuilt dependency set and host-tools build before touching the AUTOCRAFT UI.
3. Build the actual Blender native shared library and package the real Blender runtime/startup assets. The acceptance gate is that Blender opens a known `.blend` fixture and can save it again on ARM64 Android.
4. Keep AUTOCRAFT's C++ mobile shell as the product UI only after a real Blender engine entry point is running. Preserve the C++-only requirement by auditing/implementing the native GHOST/NativeActivity route; do not silently introduce a Java/Kotlin app layer.
5. Integrate mobile navigation and tools against Blender's actual scene, operators, dependency graph and data-blocks. No button is complete until it changes actual Blender data and passes automated round-trip tests.
6. Bring up the product workspaces incrementally: 3D viewport and object/edit modes; materials and shader nodes; Grease Pencil 2D; animation/rigging; sculpt/UV; rendering/compositing; video/VFX; simulation; assets and interchange.

## Release gate

Do not describe AUTOCRAFT as a Blender port until the APK is demonstrably linked to the pinned Blender build, opens and saves a Blender fixture, and the Android runtime test verifies the native engine. A successful build of the standalone `android/core` prototype is not evidence of Blender integration.

## Upstream references

- Blender WIP PR #164188 — Android: Initial Platform Support: https://projects.blender.org/blender/blender/pulls/164188
- Blender Android Platform Support tracking issue #164191: https://projects.blender.org/blender/blender/issues/164191
- Blender Developers Blog — Blender on Tablet: Path to Release: https://code.blender.org/2026/11/tablet-path-to-release/

## 2026-12-23 — Reproducible patch-compatibility validation

A direct GitHub comparison between the upstream Android branch and its common merge base reports 227 upstream commits and 157 changed paths. This is the platform/dependency/runtime patch set; it is not safe to replace the current AUTOCRAFT Blender source with the older upstream branch wholesale.

Added `tools/android/apply_upstream_android_patch.sh`, pinned to upstream commit `2ca6aa7b2800179e5e80ceff261168b274265e7a` and expected merge base `3e3deb17b645c2fdbf89059a3fdd286efa52fd24`. The script:
- refuses a dirty checkout or an unexpected source ancestry;
- fetches the exact upstream commit;
- applies the complete upstream Android delta using Git's three-way patch application;
- checks that the Android toolchain, Gradle staging, runtime entry point and Android dependency submodule are present;
- leaves the result staged in the CI working tree only.

Added `.github/workflows/blender-android-upstream.yml` to test whether the platform patch set applies cleanly to the current source. This is a patch-compatibility gate, **not** a successful Blender Android build.

### Bootstrap constraint confirmed from upstream source

The upstream Android package currently launches through `BlenderActivity.java`, which extends SDL's Java `SDLActivity`, extracts the portable runtime asset directory and then loads `libblender.so`. This is a real Blender engine path, but it does not meet AUTOCRAFT's C++-only Android application requirement. A native C++/NativeActivity or native GHOST/SDL bootstrap must be designed and validated separately; the Java bootstrap must not be silently copied into the final AUTOCRAFT application.
