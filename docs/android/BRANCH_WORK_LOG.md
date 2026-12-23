# Android full-suite branch work log

## 2026-12-23 — Native C++ Android direction

**Branch:** `feature/android-full-blender-suite`  
**Base:** `feature/android-prisma3d-blender-mobile`  
**Repository:** `layouter787-source/AUTOCRAFT-3D-AI`

### Decisions
- AUTOCRAFT 3D AI remains the product identity. Prisma 3D is only a reference for touch-friendly mobile interaction.
- The application is C++ only: no Kotlin application source, no Java Activity source, and no Compose UI.
- Use framework `android.app.NativeActivity`, NDK `native_app_glue`, C++17 and CMake; use Gradle Groovy scripts for packaging.
- The product scope includes all Blender creative domains, including Grease Pencil 2D and the 3D pipeline.

### Changes in this branch
- Removed the existing Kotlin Activity, ViewModel, bridge and wrapper sources.
- Removed Kotlin Gradle DSL, version catalog and Compose dependencies.
- Added Groovy settings/root/app Gradle scripts and pinned Gradle distribution properties.
- Reconfigured the manifest to launch framework NativeActivity and load `libmain.so`.
- Reconfigured CMake to link the existing `android/core` C++ engine and NDK native activity glue.
- Added `native_main.cpp`: C++ event loop, EGL/GLES3 UI shell, touch handling, grid/cube viewport placeholder, native font atlas, NanoSVG icon rasterization and scene-core calls for create/undo/redo.
- Bundled selected upstream Lucide SVG assets and the Lucide ISC license.
- Added NanoSVG and stb_truetype headers with third-party notices.
- Batched solid UI geometry, text glyphs and Lucide icon drawing; all icons share one GPU texture atlas.
- Added full Blender feature specification, Android porting matrix, C++-only architecture and third-party notices.
- Updated README and agent instructions to make the C++-only rule authoritative.

### Validation status
- GitHub branch and file mutations were verified.
- Source/configuration changes were inspected statically.
- No Android Gradle/NDK build was executed in this session.
- No APK was generated or installed.
- No Blender subsystem has yet been proven to build or run on Android.
- The current wireframe cube/grid is a viewport shell, not a connected Blender renderer or real scene renderer.

### Next engineering sequence
1. Add/verify Gradle wrapper scripts and run Android ARM64 CI.
2. Fix all compile/link/runtime errors from the first native APK build.
3. Connect C++ scene geometry to the viewport with GPU buffer streaming.
4. Implement persistent project storage and GLB import/export.
5. Port BLI/DNA/BKE/BMesh dependency closures behind the stable C++ command API.
6. Add 3D editing tools, then Grease Pencil frame/layer/stroke support.
7. Continue through animation/rigging, nodes, shading, render/compositor, VSE, VFX, simulation and extensions.
