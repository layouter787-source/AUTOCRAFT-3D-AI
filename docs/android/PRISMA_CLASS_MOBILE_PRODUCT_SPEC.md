# AUTOCRAFT 3D AI — Product specification for Android

**Branch:** `feature/android-prisma3d-blender-mobile`  
**Status:** product and engineering baseline; implementation remains incremental.

## Product goal

Build an Android-first 3D creation app with the approachability of a mobile 3D editor and a deeper toolset inspired by Blender. The goal is not to shrink Blender's desktop UI onto a phone. The app gets its own touch-first workspace while reusing Blender subsystems only where their Android build, runtime behaviour, licensing and memory cost are proven.

"Better than Prisma 3D" is a product ambition, not a claim of current feature parity. Every capability must be implemented and tested before being marked complete.

## Core workspace

- Large, responsive 3D viewport; panels collapse to preserve canvas space.
- Touch orbit, pan, pinch zoom, one-finger selection and optional stylus input.
- Contextual tool shelf for Select, Move, Rotate, Scale, Edit Mesh and Sculpt.
- Scene Outliner, object properties, materials and animation timeline.
- Undo/redo, autosave, recovery and versioned project files.
- Phone layout first; tablet layout may expose more panels simultaneously.
- No desktop-only menus or keyboard-only workflows as the sole way to reach essential tools.

## Capability roadmap

### Modeling
- Primitive creation and object transforms.
- Vertex, edge and face selection.
- Extrude, inset, bevel, loop cut, merge, bridge and proportional editing.
- Mesh cleanup, normals, symmetry and snapping.
- Curves, surfaces and non-destructive modifiers.
- Geometry Nodes-style procedural workflows after core stability.

### Sculpting and surfaces
- Brush-based sculpting, symmetry and masking.
- Subdivision and multiresolution workflows.
- PBR materials, UV editing, texture painting and material preview.

### Animation and rigging
- Timeline, playback, keyframes and interpolation.
- Dope Sheet and Graph Editor as progressive workspace tools.
- Armatures, skinning, inverse/forward kinematics and constraints.
- Animation clips, actions and export.

### Scene and rendering
- Cameras, lights, environment and physically based shading.
- Real-time rendering is a target; renderer choice must be benchmarked on Android.
- Path tracing and heavy simulation are later, device-tier-dependent work, not MVP assumptions.

### Interchange
- GLB/glTF is the first-class interchange format.
- OBJ, STL and PLY follow after test coverage.
- FBX support is conditional on importer/exporter portability and licensing review.

### AI assistance (later phase)
- Scene inspection and typed commands for create, transform, mesh, material and animation.
- Explicit approval for destructive or large operations.
- Undo/checkpoint for every agent write.
- Report only results verified by the native engine.

## Technical architecture

- Android shell: Kotlin, Jetpack Compose, Gradle.
- Native boundary: C++17 core, Android NDK, CMake and a small versioned JNI API.
- Current native prototype: independent scene/primitive engine with object creation, transforms, deletion, undo/redo and validation.
- Blender integration: BMesh/BKE/Blenlib/geometry candidates, integrated one subsystem at a time after dependency and license review.
- Viewport renderer: benchmark Filament against a scoped Blender GPU/Draw adaptation before committing.
- Project storage: versioned .ac3d container; SQLite for metadata and binary assets for meshes/textures.
- Primary ABI: arm64-v8a. Lower-memory device support is a separate measured target.

## Performance and reliability requirements

- No full-scene rebuild for a single object transform.
- Incremental mesh updates and dirty-region uploads.
- Background work for import, export, autosave and expensive geometry.
- Explicit memory budgets for meshes, textures, undo history and render targets.
- Adaptive viewport resolution and quality tiers based on measured frame time and memory pressure.
- Avoid duplicate CPU/GPU copies of large buffers where ownership can be shared safely.
- Graceful cancellation and recovery after out-of-memory or process recreation.
- Benchmarks must record device, Android version, scene complexity, frame time, memory and thermal state.

## Definition of done

A feature is complete only when:
1. It exists in the Android UI and has a real native implementation.
2. It works on a physical ARM64 Android device.
3. It has automated tests for core behaviour and regression cases.
4. Performance and memory have been measured on a stated device tier.
5. Save/reopen and undo/redo behaviour are verified where applicable.
6. Documentation describes limitations honestly.

## Current implementation boundary

The existing branch contains an Android Gradle/Compose shell, a JNI bridge and a small independent C++ scene core. This is not yet a Blender-powered editor: there is no verified Blender subsystem integration, full 3D viewport renderer, animation/rigging pipeline or installable APK evidence in this branch.
