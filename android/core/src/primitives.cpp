// SPDX-License-Identifier: GPL-2.0-or-later
#include "autocraft/primitives.hpp"

#include <cmath>
#include <cstdint>
#include <vector>

namespace autocraft {

namespace {

constexpr float kPi = 3.14159265358979323846f;
constexpr std::uint32_t kRadialSegments = 32;
constexpr std::uint32_t kSphereSegments = 24;
constexpr std::uint32_t kSphereRings = 12;

Mesh make_cube(float size_m)
{
  const float h = size_m * 0.5f;
  Mesh mesh;
  mesh.positions_m = {
      {-h, -h, -h}, {h, -h, -h}, {h, h, -h}, {-h, h, -h},
      {-h, -h, h},  {h, -h, h},  {h, h, h},  {-h, h, h},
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
  mesh.positions_m = {{-h, -h, 0.0f}, {h, -h, 0.0f},
                      {h, h, 0.0f}, {-h, h, 0.0f}};
  mesh.triangles = {0, 1, 2, 0, 2, 3};
  return mesh;
}

/// UV sphere with a top pole, 11 latitude rings and a bottom pole.
Mesh make_sphere(float size_m)
{
  const float radius = size_m * 0.5f;
  Mesh mesh;
  mesh.positions_m.reserve(2 + (kSphereRings - 1) * kSphereSegments);
  mesh.triangles.reserve(6 * kSphereSegments * (kSphereRings - 1));
  mesh.positions_m.push_back({0.0f, 0.0f, radius});

  for (std::uint32_t ring = 1; ring < kSphereRings; ++ring) {
    const float theta = kPi * static_cast<float>(ring) /
                        static_cast<float>(kSphereRings);
    const float sinTheta = std::sin(theta);
    const float cosTheta = std::cos(theta);
    for (std::uint32_t segment = 0; segment < kSphereSegments; ++segment) {
      const float phi = 2.0f * kPi * static_cast<float>(segment) /
                        static_cast<float>(kSphereSegments);
      mesh.positions_m.push_back({radius * sinTheta * std::cos(phi),
                                   radius * sinTheta * std::sin(phi),
                                   radius * cosTheta});
    }
  }

  const std::uint32_t bottom = static_cast<std::uint32_t>(mesh.positions_m.size());
  mesh.positions_m.push_back({0.0f, 0.0f, -radius});

  const std::uint32_t firstRing = 1;
  for (std::uint32_t segment = 0; segment < kSphereSegments; ++segment) {
    const std::uint32_t next = (segment + 1) % kSphereSegments;
    mesh.triangles.insert(mesh.triangles.end(),
                          {0, firstRing + segment, firstRing + next});
  }

  const std::uint32_t ringCount = kSphereRings - 1;
  for (std::uint32_t ring = 0; ring + 1 < ringCount; ++ring) {
    const std::uint32_t upper = firstRing + ring * kSphereSegments;
    const std::uint32_t lower = upper + kSphereSegments;
    for (std::uint32_t segment = 0; segment < kSphereSegments; ++segment) {
      const std::uint32_t next = (segment + 1) % kSphereSegments;
      const std::uint32_t u0 = upper + segment;
      const std::uint32_t u1 = upper + next;
      const std::uint32_t l0 = lower + segment;
      const std::uint32_t l1 = lower + next;
      mesh.triangles.insert(mesh.triangles.end(), {u0, l0, u1, u1, l0, l1});
    }
  }

  const std::uint32_t lastRing = firstRing + (ringCount - 1) * kSphereSegments;
  for (std::uint32_t segment = 0; segment < kSphereSegments; ++segment) {
    const std::uint32_t next = (segment + 1) % kSphereSegments;
    mesh.triangles.insert(mesh.triangles.end(),
                          {bottom, lastRing + next, lastRing + segment});
  }
  return mesh;
}

/// Closed cylinder, with a side wall and independently indexed cap centers.
Mesh make_cylinder(float size_m)
{
  const float radius = size_m * 0.5f;
  const float halfHeight = size_m * 0.5f;
  Mesh mesh;
  mesh.positions_m.reserve(2 * kRadialSegments + 2);
  mesh.triangles.reserve(12 * kRadialSegments);
  for (int ring = 0; ring < 2; ++ring) {
    const float z = ring == 0 ? -halfHeight : halfHeight;
    for (std::uint32_t segment = 0; segment < kRadialSegments; ++segment) {
      const float angle = 2.0f * kPi * static_cast<float>(segment) /
                          static_cast<float>(kRadialSegments);
      mesh.positions_m.push_back({radius * std::cos(angle),
                                   radius * std::sin(angle), z});
    }
  }
  const std::uint32_t bottomCenter = static_cast<std::uint32_t>(mesh.positions_m.size());
  mesh.positions_m.push_back({0.0f, 0.0f, -halfHeight});
  const std::uint32_t topCenter = static_cast<std::uint32_t>(mesh.positions_m.size());
  mesh.positions_m.push_back({0.0f, 0.0f, halfHeight});

  for (std::uint32_t segment = 0; segment < kRadialSegments; ++segment) {
    const std::uint32_t next = (segment + 1) % kRadialSegments;
    const std::uint32_t b0 = segment, b1 = next;
    const std::uint32_t t0 = kRadialSegments + segment;
    const std::uint32_t t1 = kRadialSegments + next;
    mesh.triangles.insert(mesh.triangles.end(), {
        b0, b1, t0, b1, t1, t0,
        bottomCenter, b1, b0,
        topCenter, t0, t1});
  }
  return mesh;
}

/// Closed cone, with a flat base and a single apex vertex.
Mesh make_cone(float size_m)
{
  const float radius = size_m * 0.5f;
  const float halfHeight = size_m * 0.5f;
  Mesh mesh;
  mesh.positions_m.reserve(kRadialSegments + 2);
  mesh.triangles.reserve(6 * kRadialSegments);
  for (std::uint32_t segment = 0; segment < kRadialSegments; ++segment) {
    const float angle = 2.0f * kPi * static_cast<float>(segment) /
                        static_cast<float>(kRadialSegments);
    mesh.positions_m.push_back({radius * std::cos(angle),
                                 radius * std::sin(angle), -halfHeight});
  }
  const std::uint32_t bottomCenter = static_cast<std::uint32_t>(mesh.positions_m.size());
  mesh.positions_m.push_back({0.0f, 0.0f, -halfHeight});
  const std::uint32_t apex = static_cast<std::uint32_t>(mesh.positions_m.size());
  mesh.positions_m.push_back({0.0f, 0.0f, halfHeight});

  for (std::uint32_t segment = 0; segment < kRadialSegments; ++segment) {
    const std::uint32_t next = (segment + 1) % kRadialSegments;
    mesh.triangles.insert(mesh.triangles.end(), {
        segment, next, apex,
        bottomCenter, next, segment});
  }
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
    case PrimitiveKind::Sphere:
      return make_sphere(size_m);
    case PrimitiveKind::Cylinder:
      return make_cylinder(size_m);
    case PrimitiveKind::Cone:
      return make_cone(size_m);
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
    case static_cast<int>(PrimitiveKind::Sphere):
      *out = PrimitiveKind::Sphere;
      return Status::Ok();
    case static_cast<int>(PrimitiveKind::Cylinder):
      *out = PrimitiveKind::Cylinder;
      return Status::Ok();
    case static_cast<int>(PrimitiveKind::Cone):
      *out = PrimitiveKind::Cone;
      return Status::Ok();
    default:
      return Status::Error(ErrorCode::InvalidArgument, "unknown primitive kind");
  }
}

}  // namespace autocraft
