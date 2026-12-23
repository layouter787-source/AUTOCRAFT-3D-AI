# Third-party notices

## Lucide icons

- Source: https://github.com/lucide-icons/lucide
- Licence: ISC; the bundled `android/app/src/main/assets/lucide/LICENSE` is retained.
- Only SVG icon assets used by the Android UI are bundled. The Lucide JavaScript packages are not part of the application.
- Some individual icons in Lucide are derived from Feather and are identified in the upstream license notice.

## NanoSVG

- Source: https://github.com/memononen/nanosvg
- Files: `android/app/src/main/cpp/third_party/nanosvg.h` and `nanosvgrast.h`.
- Licence: permissive zlib-style notice included at the top of the upstream header. The copyright and conditions must remain with the source.
- Purpose: parse and rasterize bundled Lucide SVG assets for the native C++ renderer.

## stb_truetype

- Source: https://github.com/nothings/stb
- File: `android/app/src/main/cpp/third_party/stb_truetype.h`.
- Licence: public domain (or MIT where public-domain dedication is not recognised); the upstream notice remains in the header.
- Purpose: create a native glyph atlas from the Android system font.

## Blender

Blender source files retain their original SPDX/copyright notices. The inspected Blender source is marked GPL-2.0-or-later; review the top-level `COPYING`, individual files and every bundled dependency before redistributing a build. This document is not legal advice.
