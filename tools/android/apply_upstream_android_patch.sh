#!/usr/bin/env bash
# Validate the pinned upstream Blender Android tree without force-merging it
# into AUTOCRAFT's diverged Blender source. A clean upstream worktree is used
# so incompatible core changes cannot be silently discarded.
set -euo pipefail

UPSTREAM_REPO="https://github.com/blender/blender.git"
UPSTREAM_COMMIT="2ca6aa7b2800179e5e80ceff261168b274265e7a"
EXPECTED_MERGE_BASE="3e3deb17b645c2fdbf89059a3fdd286efa52fd24"

if [[ ! -f CMakeLists.txt || ! -d source/blender || ! -f GNUmakefile ]]; then
  echo "ERROR: run from the root of the full Blender source checkout." >&2
  exit 2
fi
if ! git diff --quiet || ! git diff --cached --quiet; then
  echo "ERROR: checkout must be clean before upstream validation." >&2
  exit 2
fi

echo "Fetching pinned upstream Android revision..."
git fetch --no-tags "$UPSTREAM_REPO" "$UPSTREAM_COMMIT"
BASE="$(git merge-base HEAD FETCH_HEAD)"
if [[ "$BASE" != "$EXPECTED_MERGE_BASE" ]]; then
  echo "ERROR: source ancestry changed: $BASE (expected $EXPECTED_MERGE_BASE)." >&2
  exit 3
fi

tmp="$(mktemp -d)"
cleanup() {
  git worktree remove --force "$tmp/upstream" >/dev/null 2>&1 || true
  rm -rf "$tmp"
}
trap cleanup EXIT

echo "Creating isolated worktree at upstream Android commit..."
# Android source validation does not need large LFS assets. Some upstream LFS
# objects are unavailable on the mirror; skip their smudge downloads so a missing
# binary asset cannot prevent inspection of the tracked source tree.
GIT_LFS_SKIP_SMUDGE=1 git worktree add --detach "$tmp/upstream" FETCH_HEAD >/dev/null
cd "$tmp/upstream"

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
    echo "ERROR: pinned upstream revision is missing: $path" >&2
    exit 4
  fi
done

grep -q 'lib/android_arm64' .gitmodules || {
  echo "ERROR: Android ARM64 dependency submodule missing from upstream revision." >&2
  exit 5
}

echo "PASS: pinned upstream Android source tree is internally present."
echo "NOTE: this validates upstream files only; it does NOT merge or build Blender."
echo "AUTOCRAFT integration still requires a deliberate source-base migration and native C++ bootstrap."
