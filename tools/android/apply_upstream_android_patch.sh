#!/usr/bin/env bash
# Apply the pinned upstream Blender Android platform patch set to this checkout.
# This is a CI/dev preparation step; it never changes the committed branch by itself.
set -euo pipefail

UPSTREAM_REPO="https://github.com/blender/blender.git"
UPSTREAM_COMMIT="2ca6aa7b2800179e5e80ceff261168b274265e7a"
EXPECTED_MERGE_BASE="3e3deb17b645c2fdbf89059a3fdd286efa52fd24"

if [[ ! -f CMakeLists.txt || ! -d source/blender || ! -f GNUmakefile ]]; then
  echo "ERROR: run this script from the root of the full Blender source checkout." >&2
  exit 2
fi
if ! git diff --quiet || ! git diff --cached --quiet; then
  echo "ERROR: checkout must be clean before applying upstream Android patches." >&2
  exit 2
fi

echo "Fetching pinned Blender Android platform revision..."
git fetch --no-tags "$UPSTREAM_REPO" "$UPSTREAM_COMMIT"
BASE="$(git merge-base HEAD FETCH_HEAD)"
if [[ "$BASE" != "$EXPECTED_MERGE_BASE" ]]; then
  echo "ERROR: unexpected merge base: $BASE (expected $EXPECTED_MERGE_BASE)." >&2
  echo "The local Blender source revision changed; re-audit before applying the patch set." >&2
  exit 3
fi

echo "Applying upstream Android platform/dependency/runtime changes with a three-way merge..."
git diff --binary --find-renames "$BASE" FETCH_HEAD -- | git apply --3way --index -
git diff --check

required=(
  build_files/cmake/platform/platform_android_toolchain.cmake
  build_files/cmake/platform/platform_android_gradle.cmake
  build_files/cmake/platform/platform_android_stage.cmake
  release/android/app/build.gradle
  release/android/app/src/main/java/org/blender/blender/BlenderActivity.java
  source/creator/creator_android.cc
)
for path in "${required[@]}"; do
  if [[ ! -s "$path" ]]; then
    echo "ERROR: upstream Android integration file missing after patch: $path" >&2
    exit 4
  fi
done

if ! grep -q 'lib/android_arm64' .gitmodules; then
  echo "ERROR: Android ARM64 dependency submodule was not added." >&2
  exit 5
fi

echo "Upstream Android patch set applied cleanly."
echo "Changed paths: $(git diff --cached --name-only | wc -l)"
echo "Next required stage: initialize lib/android_arm64, install NDK/SDK, then configure/build Blender."
