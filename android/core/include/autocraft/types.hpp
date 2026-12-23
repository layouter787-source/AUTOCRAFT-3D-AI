// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace autocraft {

/// Units: meters for lengths, radians for angles. The coordinate-system
/// convention (handedness, up axis) is an open product decision.
using ObjectId = std::uint64_t;

struct Vec3 {
  float x = 0.0f;
  float y = 0.0f;
  float z = 0.0f;
};

struct Transform {
  Vec3 translation_m{0.0f, 0.0f, 0.0f};
  Vec3 rotation_euler_rad{0.0f, 0.0f, 0.0f};
  Vec3 scale{1.0f, 1.0f, 1.0f};
};

/// Triangle mesh. `triangles` holds 3 indices per triangle, counter-clockwise
/// when seen from outside.
struct Mesh {
  std::vector<Vec3> positions_m;
  std::vector<std::uint32_t> triangles;
};

enum class PrimitiveKind : int {
  Cube = 0,
  Plane = 1,
  Sphere = 2,
  Cylinder = 3,
  Cone = 4,
};

struct Object {
  ObjectId id = 0;
  std::string name;
  Mesh mesh;
  Transform transform;
};

struct ObjectInfo {
  std::size_t vertex_count = 0;
  std::size_t triangle_count = 0;
  Transform transform;
};

}  // namespace autocraft
