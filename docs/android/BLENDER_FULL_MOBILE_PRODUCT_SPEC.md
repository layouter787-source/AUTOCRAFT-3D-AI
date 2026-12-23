# AUTOCRAFT 3D AI — Full Blender feature scope on Android

**Product name:** AUTOCRAFT 3D AI  
**Active implementation branch:** `feature/android-full-blender-suite`  
**Reference boundary:** Prisma 3D is only an example of a touch-friendly 3D mobile workflow. It is not the product name, identity, implementation model or feature limit.

## Product objective

Build a native Android creative studio whose long-term feature coverage spans the complete Blender creation pipeline. The app must support professional 3D creation and 2D Grease Pencil animation, plus the related scene, rendering, compositing, editing, simulation, asset and extension workflows.

The goal is not to reproduce Blender's desktop interface pixel for pixel. We are porting the creative capabilities and data workflows, with an Android-first interface for touch, stylus, keyboard, mouse and large screens. The user should not need to know Blender's desktop shortcuts to reach essential tools.

"Everything from Blender" is a coverage target. It does not mean every subsystem can be copied unchanged, every desktop add-on will run on ARM64, or every phone can perform a heavy simulation in real time. Every subsystem must be classified, ported, tested and exposed with a device-appropriate execution mode. No feature is marked complete merely because its button exists.

## Workspace model

- 3D workspace: viewport, object/edit/sculpt modes, outliner, properties and contextual tools.
- 2D animation workspace: drawing canvas, Grease Pencil layers, frame strip, onion skin, keyframes and playback.
- Animation workspace: timeline, Dope Sheet, Action Editor, Graph Editor, NLA and rigging panels.
- Shading workspace: material, shader and geometry node graphs.
- UV and texture workspace: UV editor, texture paint, image editor and baking.
- Lighting/render workspace: cameras, lights, render settings, render queue and previews.
- Compositing workspace: node graph, masks, passes and image preview.
- Video/VFX workspace: sequencer, audio, clips, tracking and masks.
- Simulation workspace: physics, caches, baking and simulation controls.
- Asset workspace: brushes, materials, node groups, collections, poses and project assets.

Phone screens use one primary editor with collapsible side panels, contextual bottom sheets and tool shelves. Tablets can show multiple editors, outliner and properties simultaneously. Layouts adapt to orientation, screen size, stylus and external input.

## 1. 3D scenes and object system

- Scenes, view layers, collections, object parenting, linked data, instances and visibility.
- Mesh, curves, surfaces, text, metaballs, volumes, point clouds, armatures, cameras, lights, speakers and Grease Pencil objects.
- Object/edit/pose/sculpt/paint modes as supported by each data type.
- Transform tools, origins, pivots, local/global transforms, snapping, proportional editing, constraints, parenting and measurement.
- Outliner, collections, object/data properties, visibility, render flags and hierarchy management.
- Viewport navigation, perspective/orthographic views, camera view, local view, overlays, gizmos, clipping, grid, axes and view presets.

## 2. Modeling and geometry

- Primitive creation; vertex, edge and face selection; box, circle, lasso and linked selection.
- Extrude, inset, bevel, loop cut, knife, bridge, merge, split, dissolve, fill, poke, spin, screw, subdivide, triangulate and delete.
- Normals, topology cleanup, weld, symmetry, bisect, remesh, decimate, mesh validation and custom data layers.
- Bézier and NURBS curves, splines, profiles, bevel, taper, sweep, loft and surface workflows.
- Text objects, font assets, text editing and conversion to geometry.
- Shape keys, vertex groups, attributes, custom normals, lattice and deformation workflows.
- Non-destructive modifier stack: Mirror, Subdivision, Bevel, Solidify, Array, Boolean, Remesh, Shrinkwrap, deform and the other modifiers in the pinned Blender source revision.
- Geometry Nodes and procedural workflows: fields, node groups, instances, attributes, simulation zones and baking.

## 3. Sculpting, painting and UV

- Sculpt brushes, brush assets, symmetry, radial symmetry, masking, face sets, dynamic topology, voxel remesh and multiresolution.
- Texture paint, image paint, projection paint, clone, smear, image slots, brush dynamics and stroke stabilisation.
- Vertex paint, weight paint, color attributes, gradients, masks and symmetry.
- Stylus pressure/tilt when exposed by hardware, brush size/strength dynamics and custom mappings.
- UV unwrap, seams, pins, islands, packing, transforms, snapping, alignment, UDIM/tile workflows and UV inspection.
- Texture image editing, generated images, baking, normal/AO/roughness and texture asset management.

## 4. Materials, shading and nodes

- PBR/Principled material workflow, material slots and node-based materials.
- Base color, roughness, metallic, normal, alpha, emission, transmission, coat, subsurface and supported shader inputs.
- Image and procedural textures, UV coordinates, ramps, math, vector and color nodes.
- Shader graphs, Geometry Nodes and compositor node graphs, node groups, sockets, links, reroutes, frames, search, previews and validation.
- HDRI/world setup, physically based lighting, color management and material preview.
- Touch-first node editor: pan/zoom, connect/disconnect sockets, multi-select, group, frame, search, edit values and navigate large graphs.

## 5. Animation and rigging — 3D

- Timeline, keyframes, interpolation, keying sets, channels, markers and playback.
- Dope Sheet, Action Editor, Graph Editor, NLA Editor, actions, animation layers and strips.
- F-curves, drivers and animation modifiers for object, material, camera, light and node properties.
- Armatures, edit/pose modes, bones, bone collections, constraints, envelopes, vertex groups and skinning.
- Forward/inverse kinematics, pole targets, motion paths, pose tools and retargeting adapters.
- Shape keys, corrective shapes, lattice/deformation and character-animation workflows.
- Non-linear animation, blending, retiming, loops, clips and action organisation.

## 6. 2D drawing and animation — Grease Pencil

- 2D drawing canvas and drawing in 3D space.
- Frame-by-frame animation, drawing keyframes, automatic key insertion, frame holds and exposure control.
- Cut-out animation, object motion, point deformation and parented/inherited motion.
- Pressure-sensitive stylus drawing, radius/strength, stabilisation and brush settings.
- Stroke and fill materials, material slots, opacity, color and layer assignment.
- Layer trees, groups, ordering, visibility, lock, masks, opacity and per-layer settings.
- Onion skinning, previous/next frame overlays, keyframe navigation and timeline.
- Draw, edit, sculpt, weight-paint and vertex-paint tools available in the selected Blender source revision.
- Stroke selection, move, rotate, scale, transform, sculpt, smoothing, thickness, trim, merge, split, interpolate and simplify.
- Grease Pencil modifiers, lighting, shadows and interaction with 3D objects, cameras and rendered scenes.
- Storyboard, shot organisation, image-sequence export and video handoff.
- A dedicated 2D canvas must remain available; drawing cannot require working in a 3D perspective view.

## 7. Rendering, lighting and compositing

- Workbench-style preview, EEVEE real-time rendering capabilities and Cycles path-tracing capabilities where each engine can be ported and validated.
- Camera, lens, focal length, depth of field, clipping and multiview features where supported.
- Point, sun, spot and area lights; shadows, environment lighting, probes and light linking.
- Render settings, frame ranges, samples, denoising, output formats, baking and render passes.
- Compositor graphs, image operations, masks, color adjustments, glare, blur, distortion, cryptomatte and render-layer compositing.
- Color management, view transforms, exposure, gamma and HDR workflows where supported.

## 8. Video editing, audio and VFX

- Video Sequencer with tracks/channels, image/movie/audio strips, transitions, transforms, speed, retiming, text, color and adjustment strips.
- Cut, trim, slip, slide, split, snapping, grouping, linking and synchronisation.
- Audio playback, waveform display, volume, fades, mixing and audio/video sync.
- Proxies, thumbnails, caches, background decoding, frame prefetch and export/render queue.
- Movie Clip Editor workflows: footage import, tracking markers, camera/object tracking and solving where portable.
- Masking, roto shapes, mask animation, tracking and stabilisation.
- Compositor integration for footage and project-level media relinking.

## 9. Physics and simulation

- Rigid bodies, soft bodies, cloth, collision, dynamic paint, particles, hair/curves, fluid, smoke/fire and other simulation systems present in the pinned Blender source.
- Simulation zones, point/volume caches, baking, invalidation, pause/cancel and deterministic replay where possible.
- Preview, reduced-resolution and final-quality modes, with CPU/GPU budgets.
- Long tasks run as cancellable background jobs. The editor must remain responsive and preserve recoverable checkpoints.

## 10. Asset, project, interchange and extensions

- Asset Browser concepts: catalogs, previews, tags, reusable brushes, materials, node groups, poses, objects and collections.
- Append/link workflows, packed assets, external libraries, linked media and missing-media relinking.
- Versioned projects, autosave, recovery, backups, migration and data integrity.
- Blender `.blend` compatibility is a target, validated by data-block coverage and round-trip tests. Unsupported data blocks must be reported rather than silently discarded.
- GLB/glTF, OBJ, PLY, STL, FBX, USD/Alembic and image/video/audio adapters are assessed separately against the selected source revision, dependencies, licensing and Android support.
- Python API and extension/add-on compatibility are long-term goals. Embedded Python needs an Android build, ARM64 package review and sandbox; desktop binary add-ons cannot be assumed to work.
- Android-native equivalents are required for file browsing, preferences, keymaps, themes, workspace presets, extensions and help.
- Desktop shell, window manager and desktop-only file UI are replaced by Android lifecycle, surface, input, storage and background-task adapters.

## Android performance and capability tiers

- Keep scene data and edit operations separate from rendering.
- Incremental dependency evaluation, mesh dirty flags and partial GPU-buffer uploads.
- Adaptive viewport resolution, level-of-detail and texture streaming.
- Compressed texture formats when supported; avoid duplicate CPU/GPU copies.
- Background import/export, autosave, baking, simulations and render jobs.
- Explicit memory budgets for geometry, textures, undo, caches and render targets.
- Bounded undo/checkpoint history and recovery after process or surface loss.
- Thermal and memory-pressure feedback; lower preview quality rather than freezing or crashing.
- High-cost Cycles, simulations and huge renders may use queued, reduced-quality or remote execution on devices that cannot sustain them locally. The project must remain editable and the capability must remain represented.
- Benchmarks record device, Android version, scene size, frame time, memory, battery and thermal state.

## Acceptance rule

A feature is complete only when its real implementation exists, its scene data persists, undo/redo and error paths are validated, automated tests pass, and runtime/performance measurements have been recorded on stated Android device tiers. A UI stub does not count as an implemented Blender tool.

## Current implementation boundary

The C++ NativeActivity shell, NDK build conversion and Lucide SVG resources are being established. The existing platform-neutral C++ scene core currently supports primitive creation, transforms, deletion, undo/redo and validation. This does not yet constitute a full Blender port, a rendered editable 3D scene, 2D animation, full Blender file compatibility or a validated APK.
