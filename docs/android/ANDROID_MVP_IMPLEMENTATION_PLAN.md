# Android MVP implementation plan

## Milestone A — Reproducible app shell

- [x] Android Gradle application module exists.
- [x] Compose activity and native CMake/JNI bridge exist.
- [x] arm64-v8a is the current target ABI.
- [ ] Add/verify Gradle wrapper and CI build.
- [ ] Build debug APK and install on a physical ARM64 device.
- [ ] Verify JNI load, activity recreation and app lifecycle.

## Milestone B — Real viewport

- [ ] Select renderer only after an on-device Filament vs Blender GPU/Draw spike.
- [ ] Render a grid, axes, camera and one lit cube.
- [ ] Add touch orbit, pan, pinch zoom and view presets.
- [ ] Connect scene selection and transforms to the viewport.
- [ ] Measure sustained frame time and memory on phone and tablet classes.

## Milestone C — Editable scene core

- [x] Independent C++ scene core and typed status/error model exist.
- [x] Primitive creation, transforms, delete, undo and redo are exposed through JNI.
- [ ] Add stable object listing and selected-object state.
- [ ] Add typed command API for mesh edits.
- [ ] Add undo/redo coverage for every destructive operation.
- [ ] Add versioned serialization and recovery.
- [ ] Import/export a GLB fixture and verify geometry/material fidelity.

## Milestone D — Blender subsystem proof

For each candidate module, record source revision, transitive dependencies, Android patches, license obligations, build time, binary size, runtime tests and memory cost.

Recommended order:
1. Blenlib math and utility subset.
2. BMesh mesh data and topology operations.
3. A narrowly scoped BKE scene/object subset.
4. Geometry and modifiers selected by dependency audit.
5. Depsgraph and animation only after scene data is stable.

Do not add the complete Blender desktop executable or desktop window manager as a shortcut.

## Milestone E — First useful editor

- [ ] Primitive creation and transforms in a touch-first viewport.
- [ ] Vertex/edge/face selection.
- [ ] Extrude, inset and bevel.
- [ ] Materials and basic lights.
- [ ] Save/reopen project, undo/redo and GLB exchange.

## Milestone F — Advanced creation tools

- [ ] Sculpting, UV editing and texture painting.
- [ ] Modifiers and procedural geometry.
- [ ] Timeline, keyframes and animation clips.
- [ ] Armatures, skinning and IK/FK.
- [ ] Cameras, lighting and render settings.
- [ ] AI scene tools with approval, undo and verification.

## Performance gates

- Benchmark on at least one low/mid-range ARM64 phone and one tablet before increasing default scene complexity.
- Keep viewport responsive while importing or saving.
- Make texture resolution and viewport quality adaptive.
- Use background jobs for expensive operations; never block the UI thread on native mesh work.
- Keep all native buffers under explicit ownership and release them on scene close.
- Profile thermal throttling and memory pressure, not just short startup benchmarks.

## Release gates

No public beta until a physical-device APK passes launch, scene-edit, save/reopen, import/export, lifecycle and memory tests. Do not call the project a Blender Android port until the selected Blender subsystems have actually been integrated and tested.
