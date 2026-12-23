# Blender-to-Android porting matrix

Static CMake reading is an audit lead only. A row can be marked DIRECT or ADAPT only after an ARM64 NDK build and Android runtime test. The matrix is a roadmap for the complete feature set in `BLENDER_FULL_MOBILE_PRODUCT_SPEC.md`.

| Blender area | Main source locations | Initial strategy | Android boundary / acceptance |
|---|---|---|---|
| BLI / utility and math | `source/blender/blenlib` | ADAPT | isolate BLI subset, bionic/threading/allocator dependencies, host generators and unit tests |
| DNA / file structures | `source/blender/makesdna`, `makesrna` | ADAPT | host-side code generators, target pointer layout, schema/data-block compatibility and round-trip tests |
| BKE / scene data | `source/blender/blenkernel` | ADAPT | exclude or replace desktop services; trace transitive dependencies before building |
| BMesh | `source/blender/bmesh` | ADAPT | CMake currently links BKE, depsgraph and DNA; not an isolated library; prove operators incrementally |
| Dependency graph | `source/blender/depsgraph` | ADAPT | bounded scheduling, cancellation, incremental evaluation and concurrency tests |
| Geometry / attributes | `source/blender/geometry`, `functions`, `nodes/geometry` | ADAPT | geometry algorithms, fields and node evaluation; memory budgets for mobile |
| Modifiers | `source/blender/modifiers` | ADAPT | preserve parameter stack and dependency graph; enable by dependency closure |
| Animation and rigging | `source/blender/animrig`, `editors/animation`, `armature` | ADAPT | action/fcurve/driver logic; replace desktop editor and input UX |
| Grease Pencil | `source/blender/grease_pencil`, `editors/grease_pencil`, `editors/gpencil_legacy` | ADAPT | 2D/3D stroke data, frame/layer/brush/undo; stylus, timeline, onion skin and 2D canvas |
| Sculpt and painting | `editors/sculpt_paint`, `blenkernel`, `imbuf` | ADAPT | input pressure, brush engine, texture/image and cache memory |
| UV | `editors/uvedit`, `imbuf` | ADAPT | preserve unwrap and packing algorithms; replace desktop editor UX |
| Nodes | `source/blender/nodes`, `editors/space_node` | ADAPT | node execution and graph data preserved; implement native touch graph UI |
| GPU / Draw | `source/blender/gpu`, `source/blender/draw` | REPLACE-PLATFORM / ADAPT | audit GPU API/backends/shaders; bridge Android surface; compare GLES/Vulkan/Filament only through benchmark |
| Render / EEVEE | `source/blender/draw/engines/eevee`, `source/blender/render` | ADAPT / DEFER-HARDWARE | preserve material/scene interface; GPU features by device tier |
| Cycles | `intern/cycles` | DEFER-HARDWARE then ADAPT | CPU baseline first, GPU backends later; queue/remote rendering for constrained hardware |
| Compositor | `source/blender/compositor` | ADAPT | tile, memory and GPU backend audit; node graph UI separate |
| Video Sequencer | `source/blender/sequencer`, `editors/space_sequencer` | ADAPT | media decoder/audio replacement, proxy/cache strategy and timeline UX |
| Movie tracking / masks | `source/blender/editors/space_clip`, `blenkernel` | ADAPT | camera tracking, clip I/O and mask animation; hardware codec integration |
| Physics / simulation | `source/blender/blenkernel`, `source/blender/modifiers`, `intern/mantaflow`, `intern/bullet` | ADAPT / DEFER-HARDWARE | dependency/license audit; background bake jobs and low-memory profiles |
| IO / import-export | `source/blender/io` | ADAPT | independent formats, media libs and external library audit; fixture-based round-trip tests |
| Python / extensions | `source/blender/python`, `scripts/addons` | REPLACE-PLATFORM / ADAPT | build Python for Android ARM64, package ABI, sandbox and permission model; desktop binary add-ons are not assumed portable |
| GHOST / window manager | `intern/ghost`, `source/blender/windowmanager` | REPLACE-PLATFORM | NativeActivity lifecycle, input, surface and platform-service adapters |
| Desktop editors | `source/blender/editors` | REPLACE-PLATFORM | reuse operator/data logic; replace all desktop UI with native C++ mobile workspaces |
| Asset browser / libraries | asset and file-browser subsystems | ADAPT | native catalogs, SAF URI access, import/append/link, streaming and missing asset handling |

## Required evidence per component

Record pinned source revision, CMake dependency closure, external libraries, platform macros, licence, NDK build logs, binary-size delta, runtime tests, device tier, memory, frame/task time and any source patch. Keep the original Blender source and copyright notices intact.

## Known source facts from the inspected revision

- The top-level Blender build is a desktop application build and is not the Android app build.
- The editor CMake aggregation conditionally includes Grease Pencil, animation, armature, sculpt/paint, UV, sequencer, clip, node, outliner and 3D View editors under `WITH_BLENDER`.
- Grease Pencil editor CMake declares dependencies including BKE, animrig, BLI, BMesh, depsgraph, DNA, geometry, GPU, imbuf and window manager. It cannot be assumed to compile as a standalone Android library.
- The Video Sequencer CMake links BKE, depsgraph, DNA, Draw, GPU, imbuf, nodes, render, windowmanager and optional audio/FFTW dependencies.
- The render target links compositor, Draw/GPU, sequencer, windowmanager and image/movie libraries.
- Existing dependency audits for BLI, DNA and BMesh are static inspections; no Android NDK build has yet been executed.
