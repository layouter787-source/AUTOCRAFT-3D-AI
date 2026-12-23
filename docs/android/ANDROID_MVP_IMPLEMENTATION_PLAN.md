# Android implementation plan — C++ native app

**Active branch:** `feature/android-full-blender-suite`  
**Product:** AUTOCRAFT 3D AI  
**Language rule:** application code is C++ only; no Kotlin/Java application source and no Compose.

## Milestone 0 — Native application baseline

- [x] Create an isolated full-suite feature branch.
- [x] Remove Kotlin Activities, ViewModel and JNI wrapper classes.
- [x] Remove Kotlin Gradle DSL and Compose dependencies.
- [x] Add Gradle Groovy scripts and pinned wrapper distribution.
- [x] Configure framework NativeActivity and NDK native_app_glue.
- [x] Keep the existing C++ scene core in the Android CMake build.
- [x] Add a C++ EGL/OpenGL ES 3 UI shell.
- [x] Bundle NanoSVG, stb_truetype and Lucide SVG assets with notices.
- [x] Batch solid UI, icons and text; rasterize icons into one GPU atlas.
- [x] Add GitHub Actions host tests and ARM64 APK build.
- [x] C++ core tests and Android ARM64 debug APK build passed for the native shell.
- [x] Re-ran CI after the latest camera/navigation changes (workflow run `51294044059`).
- [ ] Install and validate the latest APK on a physical ARM64 device.
- [ ] Install and validate APK on a physical ARM64 device.

## Milestone 1 — Real 3D viewport and scene binding

- [x] Add a mutex-protected scene snapshot API with actual triangle meshes and transforms.
- [x] Replace the fixed decorative cube with geometry-derived mesh wire edges.
- [x] Apply object scale, XYZ rotation, translation and orbit camera projection.
- [x] Cache scene snapshots after mutations rather than copying geometry every frame.
- [x] Add depth-tested triangle surfaces with per-face normals and basic diffuse lighting.
- [ ] Add physically based materials, shadows, environment lighting and shader/material nodes.
- [x] Add single-finger camera orbit and two-finger pan + pinch zoom with a shared camera used by render and picking.
- [ ] Add focus selected and orthographic presets.
- [x] Add touch selection using projected mesh bounds and selected-object highlighting.
- [x] Add basic native Move (XY plane), Rotate (X/Z) and uniform Scale gestures; commit each completed gesture as one undoable engine command.
- [x] Bind tablet transform inspector to the selected object's real transform values.
- [x] Replace projected-bounds selection with CPU projected-triangle picking and nearest-depth object selection.
- [x] Add two-finger pinch zoom on the viewport with bounded camera distance.
- [ ] Add GPU picking and full axis-constrained transform gizmos.
- [ ] Add world/local transform spaces, axis locks, numeric entry and non-uniform scale.
- [ ] Add stable outliner queries and object properties.
- [x] Add a bounded, versioned binary project container preserving mesh data, IDs, names and transforms.
- [x] Wire native Save/Open to app-private Android storage; validate the complete project before atomically replacing the scene and resetting history.
- [ ] Add Android Storage Access Framework import/export, autosave and crash recovery.
- [ ] Validate GLB import/export round trips.

## Milestone 2 — Blender foundation integration

1. BLI/math/containers subset and required allocators.
2. DNA/MakesDNA host generators and ARM64 data-layout validation.
3. BKE scene/object subset and stable data-block ownership.
4. BMesh with dependency closure and mesh operator tests.
5. Depsgraph, geometry and selected modifiers.
6. Animrig and animation data.
7. Grease Pencil stroke/frame/layer data.
8. Node system and procedural evaluation.

For each module, pin the Blender revision and record CMake dependency closure, generated code, external libraries, patches, NDK build logs, binary-size cost, runtime tests and memory.

## Milestone 3 — Core modeling and sculpting

- [x] Add cube, plane, UV sphere, cylinder and cone primitives with generated triangle meshes.
- [ ] Vertex/edge/face selection and editing.
- [ ] Extrude, inset, bevel, loop cut, knife, bridge, merge, dissolve and normals.
- [ ] Curves, surfaces, text and non-destructive modifiers.
- [ ] Sculpt brushes, masking, symmetry, remesh and multiresolution.
- [ ] UV editing, texture paint, vertex paint and weight paint.
- [ ] PBR material editing and shader graph.

## Milestone 4 — Animation and 2D

- [ ] Timeline, keyframes, interpolation, Dope Sheet and Graph Editor.
- [ ] Actions, F-curves, drivers, NLA and retiming.
- [ ] Armatures, skinning, constraints, IK/FK and shape keys.
- [ ] Grease Pencil drawing canvas, frames, onion skin and layers.
- [ ] Stroke editing, sculpting, material, brush and modifier parity.
- [ ] Mix 2D strokes and 3D scene/camera/render data.
- [ ] Storyboard and image-sequence export.

## Milestone 5 — Render and post-production

- [ ] EEVEE feature audit and Android GPU backend.
- [ ] Cycles CPU/GPU strategy by device tier.
- [ ] Lights, cameras, color management and render passes.
- [ ] Compositor nodes and masks.
- [ ] Video Sequencer, proxies, thumbnails, audio and export.
- [ ] Movie tracking, masks, stabilisation and VFX.
- [ ] Physics/simulation and cache/bake job system.

## Milestone 6 — Ecosystem and interchange

- [ ] Asset browser, catalogs, brushes, materials and node groups.
- [ ] GLB/glTF, OBJ, PLY, STL, FBX and USD/Alembic adapters after audits.
- [ ] Blender .blend data-block compatibility matrix.
- [ ] Python for Android ARM64 with sandbox and permission model.
- [ ] Extension and add-on compatibility strategy.

## Release gates

No beta until physical-device ARM64 builds pass launch, lifecycle, edit, undo/redo, save/reopen, import/export, memory and sustained viewport tests. Unsupported features must be reported. Heavy tools may use reduced preview, background baking or remote rendering, but must retain project semantics and user data.
