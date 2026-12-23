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


## 2026-12-23 — Native selection and transform gesture milestone

### Implemented
- Added CPU screen-space picking from the transformed scene mesh bounds, using the same orbit-camera projection as the wireframe viewport.
- Added selected-object state and a distinct selected-mesh highlight.
- Added a compact XYZ axis indicator at the selected object's origin.
- Wired the tablet inspector to the actual selected object name, location, Euler rotation and scale.
- Implemented touch-drag Move in the XY plane, Rotate around X/Z, and uniform Scale.
- Preview transforms are applied to the render snapshot while dragging, then committed to the engine once on pointer release. This keeps one user gesture to one undo step.
- The navigation tool remains separate and is the only tool that orbits the camera.
- Newly created cubes become the active selection; selection is cleared when its object is removed.

### Current limits
- Picking uses projected object bounds, not exact triangle/depth-buffer picking; overlapping meshes can select the wrong object.
- The transform gizmo is a visual axis indicator, not draggable per-axis handles.
- Move currently operates on the world XY plane; rotation uses X/Z and scale is uniform.
- Drawing, sculpting, erasing, layer editing, animation playback, saving and opening are not implemented by this milestone.
- The viewport is still wireframe-only and has not been tested on a physical Android device.

### Validation
- An Android ARM64 debug build was triggered for commit `e9ba935bc8a5af88513c5ce29e80c62bd54456ce`; its result is tracked separately from source edits.


## 2026-12-23 — Versioned native project storage

### Implemented
- Added a versioned binary project container (format version 1) that serializes complete mesh positions and triangle indices, object IDs, names and transforms.
- Added bounds for file size, object count, per-mesh and total geometry, plus validation for finite vertex coordinates, valid triangle indices, unique IDs, names and transforms.
- Added decode validation that rejects unsupported versions, truncated data, corrupt headers and unexpected trailing bytes before changing the active scene.
- Added an atomic scene-replacement API to the C++ engine. Loading clears the old undo/redo history and preserves object IDs without reusing them.
- Wired the native Save and Open toolbar actions to the app-private file `autocraft_project.acp`; saving writes a temporary file and renames it after a successful flush.
- Added host tests covering a cube/plane round trip, transforms, corrupt-header rejection, history reset and next-ID continuity.

### Current limits
- Save/Open currently use one project in app-private storage. Android's file picker, import/export to shared storage, autosave and crash recovery are not implemented.
- The project format is versioned but has no backward migration path yet.
- Physical-device tests for storage lifecycle and interrupted writes have not been run.

### Validation
- Android ARM64 build and host test results for the project-storage commit are being checked separately.


## 2026-12-23 — Depth-tested shaded mesh viewport

### Implemented
- Added a depth attribute to the native GLES vertex pipeline and enabled the EGL depth buffer for mesh rendering.
- Added a separate mesh-surface batch and a depth-tested overlay batch clipped to the viewport.
- The renderer now fills the scene's actual indexed triangles and computes per-face normals from transformed world-space geometry.
- Added simple ambient-plus-diffuse directional lighting and distinct selected-object coloring.
- Mesh edges and the selected XYZ indicator are depth-aware instead of drawing as unrestricted 2D overlays.
- UI backgrounds, icons and text remain separate batches from mesh geometry.

### Current limits
- This is a lightweight flat-shaded renderer, not EEVEE or Cycles.
- No PBR materials, texture mapping, shadow maps, environment lighting, transparency sorting, shader nodes or physically based color management yet.
- The current wire overlay still displays triangulation edges from the mesh index buffer.
- Device GPU performance, thermal behavior and visual quality have not been measured on physical Android hardware.

### Validation
- Android ARM64 build and C++ host tests for this renderer commit are in progress.


## 2026-12-23 — Triangle picking and pinch zoom

### Implemented
- Selection now projects the scene's actual indexed triangles and performs a barycentric point-in-triangle test.
- When projected triangles overlap, the nearest interpolated camera depth wins instead of a broad object-bounds score.
- Added a shared camera-distance value used by rendering and picking.
- Added two-finger pinch zoom, clamped to a safe camera-distance range and accepted only when the gesture begins inside the viewport.
- Single-finger orbit remains on the Navigate tool; Move/Rotate/Scale continue to act on the selected object.

### Current limits
- Picking is CPU-based and currently rejects triangles with a vertex behind the near plane rather than clipping the triangle.
- Depth interpolation is a lightweight screen-space approximation, not an ID-buffer GPU pick.
- Pinch zoom is implemented; two-finger pan, focus-selected, orthographic views and axis-specific gizmo handles are not yet implemented.

### Validation
- The renderer commit passed host tests and ARM64 Android build.
- Triangle picking, camera-distance sharing and pinch-zoom commits are being validated by a newer workflow run.


## 2026-12-23 — Extended primitive modeling set

### Implemented
- Added UV sphere, cylinder and cone mesh generators to the C++ core alongside the cube and plane.
- All new meshes are centered at the origin, use deterministic topology and outward-facing triangle winding.
- Added stable primitive codes 2–4 for sphere, cylinder and cone.
- Added geometry tests for finite vertex data, valid indices, non-degenerate faces and outward normals.
- Replaced the single-action add button with a five-option primitive picker (Cube, Plane, Sphere, Cylinder, Cone); creation selects the new object.

### Current limits
- Sphere uses a fixed 24-segment / 12-ring UV mesh.
- Cylinder and cone use fixed 32-segment radial tessellation.
- Primitive dimensions are fixed to 1 meter in the current quick-create menu; a numeric create dialog is not implemented.
- The primitive menu and new mesh generators are awaiting CI verification for the latest commits.

## 2026-12-23 — Shared 3D camera, world-space grid and touch navigation

### Implemented
- Added a shared C++ orbit camera with world-space target, perspective projection, bounded orbit, zoom and view-plane pan.
- Reused the same camera projection in mesh rendering, selected-axis indicator and CPU triangle picking, so the viewed mesh and hit testing follow one camera.
- Replaced the screen-aligned grid with a perspective grid projected from the XZ world plane (Y up), including world axes.
- Made Navigate the initial active tool; one-finger drag orbits the camera without requiring a hidden mode switch.
- Two-finger pinch now changes camera distance while movement of the two-finger midpoint pans the camera target.
- Touch-cancel restores the starting camera state for an interrupted pinch.
- Added host tests for center projection, directional projection, orbit, pitch bounds, zoom bounds and pan.

### Validation
- C++ host test job passed on commit `192cf99a1c41d45d4ca705f795a245eaf941b963`.
- Android ARM64 debug APK build and artifact upload steps passed in workflow run `51294044059`.
- This verifies compilation only. No physical-device runtime, frame-time, GPU, battery or thermal validation has been performed.

### Known limits — not Blender parity
- The APK still links the separate `android/core` prototype, not Blender BKE/BMesh/depsgraph/DNA/GPU or the real Blender editor stack.
- The material system is still hardcoded viewport tint plus flat diffuse lighting; there are no Principled/PBR materials, texture nodes, shadow maps, EEVEE or Cycles.
- The current tools are not yet a complete editable mesh workflow. Full axis gizmos, orthographic views, focus-selected, Edit Mode operators, sculpting, UV, animation, Grease Pencil 2D and render/compositor/VSE remain incomplete.
- CI does not substitute for installation and interaction tests on a physical Android device.
