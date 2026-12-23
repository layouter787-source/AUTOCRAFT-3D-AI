# AUTOCRAFT — C++-only Android architecture

## Binding implementation decision

- All application logic, UI, scene operations, viewport, tools, input processing and platform adapters are implemented in C++.
- No Kotlin source files, Kotlin plugin, Jetpack Compose or Kotlin Gradle DSL are part of the app.
- Android build configuration uses Gradle Groovy scripts only. Groovy is build configuration, not application logic.
- The Android framework's built-in `android.app.NativeActivity` hosts the C++ process. No custom Java/Kotlin Activity class is authored.
- NDK `android_native_app_glue` supplies lifecycle and input events to the native C++ event loop.
- C++17 is the current baseline to match the platform-neutral scene core. The Blender integration can raise or isolate compiler requirements only after auditing the pinned Blender revision.

This is a deliberate all-native design. NativeActivity is a framework-provided Android Activity; it is not an application Kotlin implementation. Where Android framework APIs are not exposed by the NDK, a small C++ JNI platform adapter may call the framework directly without adding Kotlin source.

## Runtime structure

```text
Android framework
  android.app.NativeActivity
        |
        v
libmain.so — C++ entrypoint / event loop
  android_main + native_app_glue
        |
        +-- C++ mobile UI
        |     touch / stylus / pointer / keyboard
        |     workspace / panels / tool shelves / Lucide icons
        |
        +-- viewport backend
        |     EGL + OpenGL ES 3 initial backend
        |     Vulkan backend evaluated separately
        |
        +-- command and scene API
        |     validation / undo / checkpoints / cancellation
        |
        +-- AutoCraft C++ core
        |     current independent prototype
        |
        +-- Blender adapters (progressive integration)
              BLI / DNA / BKE / BMesh / depsgraph
              geometry / modifiers / animrig
              Grease Pencil / nodes / render / compositor
              sequencer / IO / simulation
```

## Android platform boundary

- Lifecycle and Surface: NativeActivity callbacks and NDK native window interfaces.
- Input: NDK motion/key events; add stylus, mouse and multi-touch mappings.
- Rendering: EGL/GLES3 is the initial viewport bootstrap. A Vulkan backend is a measured option, not a blind rewrite.
- Storage: C++ storage abstraction around Android's supported file APIs. Use a scoped-storage/Storage Access Framework adapter where document picker and persisted URI permissions are needed.
- Media: Android NDK media APIs or dedicated native codec adapters where appropriate.
- Jobs: bounded C++ worker pools, cancellation, progress and lifecycle-safe completion.
- Memory: explicit asset ownership, streaming, texture/mesh budgets and native memory-pressure recovery.
- Framework-only operations: C++ JNI bridge, never Kotlin glue, with a narrow documented contract.

## C++ UI and icon pipeline

- The current editor shell is custom C++ rendered to the native surface.
- It must remain independent of the 3D scene engine; UI controls send typed commands.
- Lucide source SVGs are bundled as Android assets. NanoSVG parses/rasterizes SVGs into OpenGL textures at renderer initialization; icons are cached and reused.
- The app includes only selected icons actually used by the mobile UI, not the JavaScript Lucide package.
- Text uses a native glyph atlas; no WebView or Compose text rendering.
- Tool icons follow Lucide's simple stroke language, consistent stroke weights and scalable vector source.

## Build

- `android/settings.gradle`, `android/build.gradle` and `android/app/build.gradle` use Groovy DSL.
- Android Gradle Plugin, Gradle, NDK and CMake versions remain pinned.
- `android/app/src/main/cpp/CMakeLists.txt` builds the existing C++ core, native activity glue and `libmain.so`.
- Priority ABI is `arm64-v8a`. Add other ABIs only after they compile and pass tests.
- Desktop Blender's root CMake build remains untouched. Android targets are isolated from it.

## Performance rules

- No expensive geometry or file operation on the render/UI thread.
- Cache icon/font textures; do not parse SVGs in the frame loop.
- Batch UI geometry and minimise draw calls/state changes.
- Reuse GPU buffers and upload only dirty ranges.
- Use frame pacing and vsync; avoid an unbounded busy loop when the surface is unavailable.
- Pause or reduce work on lost focus, surface loss, thermal pressure and background state.
- Keep memory and cache budgets configurable by device tier.
- Instrument frame time, memory, scene complexity, thermal status and battery impact before claiming optimisation.

## Current implementation status

The branch now contains a native C++ entrypoint, NDK NativeActivity glue configuration, a C++ UI shell using EGL/OpenGL ES 3, the existing C++ scene core, NanoSVG/stb_truetype headers and Lucide SVG assets. The project has not yet been compiled in this session, so the app build and device compatibility still need validation. The shell is not yet a complete 3D viewport or full Blender feature port.
