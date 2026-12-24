#!/usr/bin/env python3
"""Static integration checks for AUTOCRAFT's Android touch-navigation path."""

from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]

FILES = {
    "types": ROOT / "intern/ghost/GHOST_Types.hh",
    "android_input": ROOT / "intern/ghost/intern/GHOST_InputAndroid.cc",
    "window_manager": ROOT / "source/blender/windowmanager/intern/wm_event_system.cc",
    "keymap": ROOT / "scripts/presets/keyconfig/keymap_data/blender_default.py",
}


def require(text: str, needle: str, label: str) -> None:
    if needle not in text:
        raise SystemExit(f"FAIL: missing {label}: {needle}")
    print(f"PASS: {label}")


def main() -> int:
    contents = {}
    for name, path in FILES.items():
        if not path.is_file():
            raise SystemExit(f"FAIL: required source file is missing: {path}")
        contents[name] = path.read_text(encoding="utf-8")

    require(contents["types"], "GHOST_kTrackpadEventPan", "GHOST pan event subtype")
    require(contents["android_input"], "touch_centroid", "multi-pointer centroid calculation")
    require(contents["android_input"], "event.pointerCount >= 3", "three-or-more-finger gesture path")
    require(contents["android_input"], "GHOST_kTrackpadEventPan, center, pan_x, pan_y", "three-finger pan emission")

    require(contents["window_manager"], "case GHOST_kTrackpadEventPan:", "Window Manager pan event handler")
    require(contents["window_manager"], "event.modifier |= KM_SHIFT;", "Android-only Shift mapping for the event")
    require(contents["window_manager"], "event.type = MOUSEPAN;", "mapping to Blender's pan event")

    keymap = contents["keymap"]
    require(keymap, '"view3d.move"', "3D View move operator binding")
    require(keymap, '"type": \'TRACKPADPAN\'', "3D View trackpad binding")
    require(keymap, '"shift": True', "3D View modifier binding")

    print("Android touch-navigation wiring checks passed.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
