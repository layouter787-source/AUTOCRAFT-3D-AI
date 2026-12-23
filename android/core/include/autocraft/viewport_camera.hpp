// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <algorithm>
#include <cmath>

#include "autocraft/types.hpp"

namespace autocraft {

struct CameraPoint {
  float x = 0.0f;
  float y = 0.0f;
  float depth = 0.0f;
  bool visible = false;
};

/// Orbit camera shared by the Android renderer and CPU mesh picking.
/// World convention: Y is up; the ground plane is XZ.
struct OrbitCamera {
  Vec3 target{};
  float yaw = 0.65f;
  float pitch = 0.35f;
  float distance = 4.5f;

  void orbit(float deltaX, float deltaY)
  {
    yaw += deltaX * 0.008f;
    pitch = std::clamp(pitch + deltaY * 0.006f, -1.25f, 1.25f);
  }

  void zoom(float multiplier)
  {
    if (!std::isfinite(multiplier) || multiplier <= 0.0f) return;
    distance = std::clamp(distance * multiplier, 1.8f, 30.0f);
  }

  /// Move the camera target parallel to the view plane. Positive pointer X/Y
  /// makes the world follow the finger, matching touch-editor expectations.
  void pan(float deltaX, float deltaY, float focalPixels)
  {
    if (!std::isfinite(deltaX) || !std::isfinite(deltaY) ||
        !std::isfinite(focalPixels) || focalPixels <= 1.0f) return;
    const float scale = distance / focalPixels;
    const float cy = std::cos(yaw), sy = std::sin(yaw);
    const float cp = std::cos(pitch), sp = std::sin(pitch);
    const Vec3 right{cy, 0.0f, -sy};
    const Vec3 up{-sy * sp, cp, -cy * sp};
    target.x += (-right.x * deltaX + up.x * deltaY) * scale;
    target.y += (-right.y * deltaX + up.y * deltaY) * scale;
    target.z += (-right.z * deltaX + up.z * deltaY) * scale;
  }

  CameraPoint project(const Vec3 &world, float centerX, float centerY,
                      float focalPixels) const
  {
    const float cy = std::cos(yaw), sy = std::sin(yaw);
    const float cp = std::cos(pitch), sp = std::sin(pitch);
    const float dx = world.x - target.x;
    const float dy = world.y - target.y;
    const float dz = world.z - target.z;
    const float viewX = dx * cy - dz * sy;
    const float viewZ = dx * sy + dz * cy;
    const float viewY = dy * cp - viewZ * sp;
    const float depth = distance + dy * sp + viewZ * cp;
    CameraPoint result;
    result.depth = depth;
    if (depth <= 0.1f || !std::isfinite(depth) ||
        !std::isfinite(focalPixels) || focalPixels <= 0.0f) return result;
    result.x = centerX + viewX * focalPixels / depth;
    result.y = centerY - viewY * focalPixels / depth;
    result.visible = std::isfinite(result.x) && std::isfinite(result.y);
    return result;
  }
};

}  // namespace autocraft
