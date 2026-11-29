// SPDX-License-Identifier: GPL-2.0-or-later
#include "autocraft/primitives.hpp"

namespace autocraft {

namespace {

Mesh make_cube(float size_m)
{
  const float h = size_m * 0.5f;
  Mesh mesh;
  mesh.positions_m = {
      {-h, -h, -h},
      {h, -h, -h},
      {h, h, -h},
      {-h, h, -h},
      {-h, -h, h},
      {h, -h, h},
      {h, h, h},
      {-h, h, h},
  };
  mesh.triangles = {
      0, 3, 2, 0, 2, 1,  // -Z
      4, 5, 6, 4, 6, 7,  // +Z
      0, 1, 5, 0, 5, 4,  // -Y
      3, 7, 6, 3, 6, 2,  // +Y
      0, 4, 7, 0, 7, 3,  // -X
      1, 2, 6, 1, 6, 5,  // +X
  };
  return mesh;
}

Mesh make_plane(float size_m)
{
  const float h = size_m * 0.5f;
  Mesh mesh;
  mesh.positions_m = {
      {-h, -h, 0.0f},
      {h, -h, 0.0f},
      {h, h, 0.0f},
      {-h, h, 0.0f},
  };
  mesh.triangles = {0, 1, 2, 0, 2, 3};
  return mesh;
}

}  // namespace

Mesh make_primitive_mesh(PrimitiveKind kind, float size_m)
{
  switch (kind) {
    case PrimitiveKind::Cube:
      return make_cube(size_m);
    case PrimitiveKind::Plane:
      return make_plane(size_m);
  }
  return Mesh();
}

Status primitive_kind_from_code(int code, PrimitiveKind *out)
{
  if (out == nullptr) {
    return Status::Error(ErrorCode::InvalidArgument, "output pointer is null");
  }
  switch (code) {
    case static_cast<int>(PrimitiveKind::Cube):
      *out = PrimitiveKind::Cube;
      return Status::Ok();
    case static_cast<int>(PrimitiveKind::Plane):
      *out = PrimitiveKind::Plane;
      return Status::Ok();
    default:
      return Status::Error(ErrorCode::InvalidArgument, "unknown primitive kind");
  }
}

}  // namespace autocraft
