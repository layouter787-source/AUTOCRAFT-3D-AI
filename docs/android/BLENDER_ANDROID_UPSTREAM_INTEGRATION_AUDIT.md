# Blender Android upstream integration audit

**Date:** 2026-12-23  
**AUTOCRAFT branch:** `feature/android-full-blender-suite`  
**Purpose:** integrate the real Blender engine, not just a standalone viewport prototype.

## Current engine boundary

The current experimental APK is not Blender on Android. Its NDK target builds `libmain.so`, `native_app_glue` and the independent `android/core` library. It does not link Blender BKE, BMesh, DNA, dependency graph, Draw/GPU, editors, animation or render libraries. Its scene objects and file format are AUTOCRAFT-specific prototypes.

The viewport work adds perspective projection, orbit, pan and zoom. It does not add Blender-compatible materials, mesh edit mode, sculpt, Grease Pencil, nodes, .blend compatibility, EEVEE or Cycles.

## Upstream Android source

- Upstream repository: `blender/blender`
- Android branch pin: `2ca6aa7b2800179e5e80ceff261168b274265e7a`
- Expected common merge base: `3e3deb17b645c2fdbf89059a3fdd286efa52fd24`
- WIP/Draft PR: [#164188](https://projects.blender.org/blender/blender/pulls/164188)
- Tracking issue: [#164191](https://projects.blender.org/blender/blender/issues/164191)

The upstream work contains Android CMake toolchain/build/staging, dependency changes, runtime packaging and a real Blender shared-library entry point. It is an initial platform port, not a finished mobile product. Its current launcher uses a Java SDL Activity, which conflicts with AUTOCRAFT's C++-only app requirement. A native C++/GHOST bootstrap remains a separate engineering task.

## Failure found in the first patch-validation attempt

The original script attempted to apply the entire upstream delta from the common merge base directly to AUTOCRAFT's divergent source tree. Git reported conflicts in core build/dependency files including `CMakeLists.txt`, `build_files/build_environment/CMakeLists.txt`, multiple dependency recipes, `GHOST_ContextVK.cc`, Blender versioning files and Vulkan shader compiler code. It also reported an upstream path absent from the current index. The command exited with status 1.

This was not a whitespace-only failure and must not be hidden by ignoring the exit code or accepting partial application. A blind merge could combine incompatible Blender revisions.

## Correction committed

The script `tools/android/apply_upstream_android_patch.sh` now fetches the pinned upstream commit and creates a temporary detached Git worktree at that exact revision. It verifies the required Android toolchain, Gradle staging, runtime entry-point files and ARM64 dependency submodule in the upstream tree. It then removes the temporary worktree.

The script **does not apply or merge the upstream patch into AUTOCRAFT's current Blender source**. This change removes the unsafe partial-merge behavior and makes the CI check accurately describe what it validates. The workflow was renamed to `Blender Android upstream source validation` to avoid claiming patch compatibility or a successful Blender build.

## Next real integration work

1. Establish a clean integration branch based on the pinned upstream Android commit (or a newer compatible Blender revision).
2. Port AUTOCRAFT-specific Android C++ shell, UI, assets and input handling onto that base without overwriting Blender source.
3. Build the Android dependency closure and host code-generation tools using the upstream Android toolchain.
4. Build the actual Blender shared library for ARM64.
5. Resolve the Java launcher conflict with a native C++/NativeActivity or native GHOST bootstrap.
6. Package runtime/startup assets and verify opening and saving a known `.blend` fixture on Android.
7. Only then integrate touch-first mobile workspaces against Blender's real data, operators and dependency graph.

## Acceptance gate

Do not describe AUTOCRAFT as a Blender port until the APK links to the pinned Blender build, opens and saves a Blender fixture, and an Android runtime test verifies the native engine. A successful build of `android/core` alone is not evidence of Blender integration.

## References

- [Blender Android WIP PR #164188](https://projects.blender.org/blender/blender/pulls/164188)
- [Blender Android tracking issue #164191](https://projects.blender.org/blender/blender/issues/164191)
- [Blender Developers Blog — Blender on Tablet](https://code.blender.org/2026/11/tablet-path-to-release/)

## CI validation failure and correction (2026-12-23)

The first isolated-worktree validation run did not reach the required-file checks. Git LFS attempted to smudge the upstream asset `assets/brushes/essentials_brushes-curve_sculpt.blend`, but the pinned mirror object returned HTTP 404. This is an unavailable optional LFS payload, not a missing Android source file and not evidence that the Android build itself failed.

The worktree checkout now sets `GIT_LFS_SKIP_SMUDGE=1`. This is appropriate for this validation job because it checks tracked source/configuration paths and the Android dependency declaration, not Blender's binary brush assets. A real Blender build/package job must separately provision all required runtime assets and must fail if required payloads are unavailable.
