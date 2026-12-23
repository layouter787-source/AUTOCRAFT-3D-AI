// SPDX-License-Identifier: GPL-2.0-or-later
// Minimal dependency-free test runner for the host build of the core.
#include <cmath>
#include <cstdio>
#include <limits>
#include <set>
#include <string>
#include <thread>
#include <vector>

#include "autocraft/engine.hpp"
#include "autocraft/limits.hpp"
#include "autocraft/primitives.hpp"
#include "autocraft/project_io.hpp"
#include "autocraft/viewport_camera.hpp"

using namespace autocraft;

static int g_failures = 0;

#define CHECK(cond) \
  do { \
    if (!(cond)) { \
      std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #cond, __FILE__, __LINE__); \
      ++g_failures; \
    } \
  } while (0)

#define CHECK_CODE(status, expected) \
  do { \
    const Status s_ = (status); \
    if (s_.code() != (expected)) { \
      std::fprintf(stderr, \
                   "CHECK_CODE failed: %s -> %d, expected %d (%s:%d)\n", \
                   #status, \
                   static_cast<int>(s_.code()), \
                   static_cast<int>(expected), \
                   __FILE__, \
                   __LINE__); \
      ++g_failures; \
    } \
  } while (0)

namespace {

const float kNaN = std::numeric_limits<float>::quiet_NaN();
const float kInf = std::numeric_limits<float>::infinity();

ObjectId make_plane(Engine &engine, const char *name = "Plane")
{
  ObjectId id = 0;
  CHECK(engine.create_primitive(PrimitiveKind::Plane, 1.0f, name, &id).ok());
  return id;
}


void test_viewport_camera_navigation()
{
  OrbitCamera camera;
  const CameraPoint center = camera.project(camera.target, 180.0f, 240.0f, 320.0f);
  CHECK(center.visible);
  CHECK(std::fabs(center.x - 180.0f) < 0.001f);
  CHECK(std::fabs(center.y - 240.0f) < 0.001f);
  CHECK(std::fabs(center.depth - camera.distance) < 0.001f);

  const CameraPoint right = camera.project({1.0f, 0.0f, 0.0f}, 180.0f, 240.0f, 320.0f);
  CHECK(right.visible);
  CHECK(right.x > center.x);

  const float oldYaw = camera.yaw;
  const float oldPitch = camera.pitch;
  camera.orbit(40.0f, 20.0f);
  CHECK(camera.yaw != oldYaw);
  CHECK(camera.pitch != oldPitch);
  camera.pitch = 1.24f;
  camera.orbit(0.0f, 1000.0f);
  CHECK(camera.pitch <= 1.25f);
  camera.zoom(0.01f);
  CHECK(camera.distance >= 1.8f);
  camera.zoom(100.0f);
  CHECK(camera.distance <= 30.0f);

  const Vec3 oldTarget = camera.target;
  camera.pan(20.0f, -12.0f, 400.0f);
  CHECK(camera.target.x != oldTarget.x ||
        camera.target.y != oldTarget.y ||
        camera.target.z != oldTarget.z);
  CHECK(std::isfinite(camera.target.x));
  CHECK(std::isfinite(camera.target.y));
  CHECK(std::isfinite(camera.target.z));
}

void test_cube_geometry()
{
  Engine engine;
  ObjectId id = 0;
  CHECK(engine.create_primitive(PrimitiveKind::Cube, 2.0f, "Cube", &id).ok());
  CHECK(id == 1);
  CHECK(engine.object_count() == 1);
  ObjectInfo info;
  CHECK(engine.get_object_info(id, &info).ok());
  CHECK(info.vertex_count == 8);
  CHECK(info.triangle_count == 12);

  const Mesh mesh = make_primitive_mesh(PrimitiveKind::Cube, 2.0f);
  CHECK(mesh.triangles.size() == 36);
  for (std::size_t i = 0; i < mesh.triangles.size(); i += 3) {
    const Vec3 &a = mesh.positions_m[mesh.triangles[i]];
    const Vec3 &b = mesh.positions_m[mesh.triangles[i + 1]];
    const Vec3 &c = mesh.positions_m[mesh.triangles[i + 2]];
    const Vec3 e1{b.x - a.x, b.y - a.y, b.z - a.z};
    const Vec3 e2{c.x - a.x, c.y - a.y, c.z - a.z};
    const Vec3 n{e1.y * e2.z - e1.z * e2.y, e1.z * e2.x - e1.x * e2.z, e1.x * e2.y - e1.y * e2.x};
    const Vec3 centroid{(a.x + b.x + c.x) / 3.0f, (a.y + b.y + c.y) / 3.0f, (a.z + b.z + c.z) / 3.0f};
    // Outward-facing: the normal points away from the cube center (origin).
    CHECK(n.x * centroid.x + n.y * centroid.y + n.z * centroid.z > 0.0f);
    for (int k = 0; k < 3; ++k) {
      CHECK(mesh.triangles[i + k] < mesh.positions_m.size());
    }
  }
}

void test_plane_orientation()
{
  const Mesh mesh = make_primitive_mesh(PrimitiveKind::Plane, 1.0f);
  CHECK(mesh.positions_m.size() == 4);
  CHECK(mesh.triangles.size() == 6);
  for (std::size_t i = 0; i < mesh.triangles.size(); i += 3) {
    const Vec3 &a = mesh.positions_m[mesh.triangles[i]];
    const Vec3 &b = mesh.positions_m[mesh.triangles[i + 1]];
    const Vec3 &c = mesh.positions_m[mesh.triangles[i + 2]];
    const float nz = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
    CHECK(nz > 0.0f);
  }
}

void test_extended_primitive_geometry()
{
  const PrimitiveKind kinds[] = {
      PrimitiveKind::Sphere, PrimitiveKind::Cylinder, PrimitiveKind::Cone};
  const std::size_t minimumVertices[] = {200, 60, 30};
  for (std::size_t kindIndex = 0; kindIndex < 3; ++kindIndex) {
    const Mesh mesh = make_primitive_mesh(kinds[kindIndex], 2.0f);
    CHECK(mesh.positions_m.size() >= minimumVertices[kindIndex]);
    CHECK(!mesh.triangles.empty());
    CHECK(mesh.triangles.size() % 3 == 0);
    for (const Vec3 &point : mesh.positions_m) {
      CHECK(std::isfinite(point.x));
      CHECK(std::isfinite(point.y));
      CHECK(std::isfinite(point.z));
    }
    for (std::size_t i = 0; i + 2 < mesh.triangles.size(); i += 3) {
      const std::uint32_t ia = mesh.triangles[i];
      const std::uint32_t ib = mesh.triangles[i + 1];
      const std::uint32_t ic = mesh.triangles[i + 2];
      CHECK(ia < mesh.positions_m.size());
      CHECK(ib < mesh.positions_m.size());
      CHECK(ic < mesh.positions_m.size());
      if (ia >= mesh.positions_m.size() || ib >= mesh.positions_m.size() ||
          ic >= mesh.positions_m.size()) continue;
      const Vec3 &a = mesh.positions_m[ia];
      const Vec3 &b = mesh.positions_m[ib];
      const Vec3 &c = mesh.positions_m[ic];
      const Vec3 u{b.x - a.x, b.y - a.y, b.z - a.z};
      const Vec3 v{c.x - a.x, c.y - a.y, c.z - a.z};
      const Vec3 n{u.y * v.z - u.z * v.y,
                   u.z * v.x - u.x * v.z,
                   u.x * v.y - u.y * v.x};
      const Vec3 center{(a.x + b.x + c.x) / 3.0f,
                        (a.y + b.y + c.y) / 3.0f,
                        (a.z + b.z + c.z) / 3.0f};
      CHECK(n.x * n.x + n.y * n.y + n.z * n.z > 1.0e-8f);
      CHECK(n.x * center.x + n.y * center.y + n.z * center.z > 0.0f);
    }
  }

  PrimitiveKind mapped = PrimitiveKind::Cube;
  CHECK(primitive_kind_from_code(2, &mapped).ok());
  CHECK(mapped == PrimitiveKind::Sphere);
  CHECK(primitive_kind_from_code(3, &mapped).ok());
  CHECK(mapped == PrimitiveKind::Cylinder);
  CHECK(primitive_kind_from_code(4, &mapped).ok());
  CHECK(mapped == PrimitiveKind::Cone);

  Engine engine;
  ObjectId sphereId = 0, cylinderId = 0, coneId = 0;
  CHECK(engine.create_primitive(PrimitiveKind::Sphere, 1.0f, "Sphere", &sphereId).ok());
  CHECK(engine.create_primitive(PrimitiveKind::Cylinder, 1.0f, "Cylinder", &cylinderId).ok());
  CHECK(engine.create_primitive(PrimitiveKind::Cone, 1.0f, "Cone", &coneId).ok());
  CHECK(engine.object_count() == 3);
}

void test_primitive_validation()
{
  Engine engine;
  ObjectId id = 0;
  CHECK_CODE(engine.create_primitive(PrimitiveKind::Cube, kNaN, "A", &id), ErrorCode::NonFiniteValue);
  CHECK_CODE(engine.create_primitive(PrimitiveKind::Cube, kInf, "A", &id), ErrorCode::NonFiniteValue);
  CHECK_CODE(engine.create_primitive(PrimitiveKind::Cube, 0.0f, "A", &id), ErrorCode::InvalidArgument);
  CHECK_CODE(engine.create_primitive(PrimitiveKind::Cube, -1.0f, "A", &id), ErrorCode::InvalidArgument);
  CHECK_CODE(engine.create_primitive(PrimitiveKind::Cube, Limits::kMaxPrimitiveSizeM * 2.0f, "A", &id),
             ErrorCode::LimitExceeded);
  CHECK_CODE(engine.create_primitive(PrimitiveKind::Cube, 1.0f, "", &id), ErrorCode::InvalidArgument);
  CHECK_CODE(engine.create_primitive(PrimitiveKind::Cube, 1.0f, "bad\nname", &id),
             ErrorCode::InvalidArgument);
  CHECK_CODE(engine.create_primitive(PrimitiveKind::Cube, 1.0f, std::string(Limits::kMaxNameBytes + 1, 'x'), &id),
             ErrorCode::LimitExceeded);
  CHECK_CODE(engine.create_primitive(PrimitiveKind::Cube, 1.0f, "ok", nullptr), ErrorCode::InvalidArgument);
  CHECK_CODE(engine.create_primitive_from_code(99, 1.0f, "ok", &id), ErrorCode::InvalidArgument);
  CHECK(!engine.last_error_message().empty());
  // Nothing was created and nothing is undoable.
  CHECK(engine.object_count() == 0);
  CHECK(!engine.can_undo());
  // A failed call must not consume object ids.
  CHECK(engine.create_primitive(PrimitiveKind::Cube, 1.0f, "ok", &id).ok());
  CHECK(id == 1);
  // A successful call clears the last error.
  CHECK(engine.last_error_message().empty());
}

void test_transform_validation()
{
  Engine engine;
  const ObjectId id = make_plane(engine);
  Transform t;
  t.translation_m = {kNaN, 0.0f, 0.0f};
  CHECK_CODE(engine.set_transform(id, t), ErrorCode::NonFiniteValue);
  t = Transform();
  t.rotation_euler_rad = {0.0f, kInf, 0.0f};
  CHECK_CODE(engine.set_transform(id, t), ErrorCode::NonFiniteValue);
  t = Transform();
  t.scale = {1.0f, 0.0f, 1.0f};
  CHECK_CODE(engine.set_transform(id, t), ErrorCode::InvalidArgument);
  t.scale = {1.0f, 1.0f, -2.0f};
  CHECK_CODE(engine.set_transform(id, t), ErrorCode::InvalidArgument);
  t = Transform();
  t.translation_m = {Limits::kMaxAbsTranslationM * 2.0f, 0.0f, 0.0f};
  CHECK_CODE(engine.set_transform(id, t), ErrorCode::LimitExceeded);
  t = Transform();
  CHECK_CODE(engine.set_transform(id + 100, t), ErrorCode::NotFound);

  // Rejected transforms must leave the object untouched.
  ObjectInfo info;
  CHECK(engine.get_object_info(id, &info).ok());
  CHECK(info.transform.translation_m.x == 0.0f);
  CHECK(info.transform.scale.y == 1.0f);
}

void test_undo_redo_create_transform_delete()
{
  Engine engine;
  CHECK_CODE(engine.undo(), ErrorCode::NothingToUndo);
  CHECK_CODE(engine.redo(), ErrorCode::NothingToRedo);

  const ObjectId id = make_plane(engine);
  Transform t;
  t.translation_m = {1.0f, 2.0f, 3.0f};
  CHECK(engine.set_transform(id, t).ok());
  ObjectInfo info;
  CHECK(engine.get_object_info(id, &info).ok());
  CHECK(info.transform.translation_m.y == 2.0f);

  // Undo the transform.
  CHECK(engine.undo().ok());
  CHECK(engine.get_object_info(id, &info).ok());
  CHECK(info.transform.translation_m.y == 0.0f);
  // Redo the transform.
  CHECK(engine.redo().ok());
  CHECK(engine.get_object_info(id, &info).ok());
  CHECK(info.transform.translation_m.y == 2.0f);

  // Delete, undo (same id comes back), redo.
  CHECK(engine.delete_object(id).ok());
  CHECK(engine.object_count() == 0);
  CHECK_CODE(engine.get_object_info(id, &info), ErrorCode::NotFound);
  CHECK_CODE(engine.delete_object(id), ErrorCode::NotFound);
  CHECK(engine.undo().ok());
  CHECK(engine.object_count() == 1);
  CHECK(engine.get_object_info(id, &info).ok());
  CHECK(info.transform.translation_m.z == 3.0f);
  CHECK(engine.redo().ok());
  CHECK(engine.object_count() == 0);

  // Undo everything back to an empty scene, then redo the creation.
  CHECK(engine.undo().ok());  // undo delete
  CHECK(engine.undo().ok());  // undo transform
  CHECK(engine.undo().ok());  // undo create
  CHECK(engine.object_count() == 0);
  CHECK(!engine.can_undo());
  CHECK(engine.redo().ok());
  CHECK(engine.object_count() == 1);
  CHECK(engine.get_object_info(id, &info).ok());
}

void test_new_command_clears_redo_and_ids_not_reused()
{
  Engine engine;
  const ObjectId a = make_plane(engine, "A");
  CHECK(a == 1);
  CHECK(engine.undo().ok());
  CHECK(engine.can_redo());
  const ObjectId b = make_plane(engine, "B");
  CHECK(b == 2);
  CHECK(!engine.can_redo());
  CHECK_CODE(engine.redo(), ErrorCode::NothingToRedo);
}

void test_history_is_bounded()
{
  Engine engine;
  const ObjectId id = make_plane(engine);
  for (int i = 0; i < 300; ++i) {
    Transform t;
    t.translation_m = {static_cast<float>(i), 0.0f, 0.0f};
    CHECK(engine.set_transform(id, t).ok());
  }
  std::size_t undos = 0;
  while (engine.undo().ok()) {
    ++undos;
  }
  CHECK(undos == Limits::kMaxHistoryDepth);
  CHECK(engine.object_count() == 1);
}

void test_object_limit()
{
  Engine engine;
  for (std::size_t i = 0; i < Limits::kMaxObjects; ++i) {
    ObjectId id = 0;
    if (!engine.create_primitive(PrimitiveKind::Plane, 1.0f, "P", &id).ok()) {
      CHECK(false);
      return;
    }
  }
  ObjectId id = 0;
  CHECK_CODE(engine.create_primitive(PrimitiveKind::Plane, 1.0f, "P", &id), ErrorCode::LimitExceeded);
  CHECK(engine.object_count() == Limits::kMaxObjects);
}

void test_concurrent_creation()
{
  Engine engine;
  constexpr int kThreads = 4;
  constexpr int kPerThread = 100;
  std::vector<std::vector<ObjectId>> ids(kThreads);
  std::vector<std::thread> threads;
  for (int t = 0; t < kThreads; ++t) {
    threads.emplace_back([&, t]() {
      for (int i = 0; i < kPerThread; ++i) {
        ObjectId id = 0;
        if (engine.create_primitive(PrimitiveKind::Plane, 1.0f, "P", &id).ok()) {
          ids[t].push_back(id);
        }
      }
    });
  }
  for (auto &thread : threads) {
    thread.join();
  }
  std::set<ObjectId> unique;
  for (const auto &v : ids) {
    unique.insert(v.begin(), v.end());
  }
  CHECK(unique.size() == static_cast<std::size_t>(kThreads * kPerThread));
  CHECK(engine.object_count() == static_cast<std::size_t>(kThreads * kPerThread));
}


void test_project_roundtrip_and_scene_replacement()
{
  Engine source;
  ObjectId cubeId = 0;
  ObjectId planeId = 0;
  CHECK(source.create_primitive(PrimitiveKind::Cube, 2.0f, "Saved Cube", &cubeId).ok());
  CHECK(source.create_primitive(PrimitiveKind::Plane, 3.0f, "Saved Plane", &planeId).ok());
  Transform transform;
  transform.translation_m = {1.25f, -2.5f, 3.75f};
  transform.rotation_euler_rad = {0.2f, 0.4f, 0.6f};
  transform.scale = {1.5f, 0.75f, 2.0f};
  CHECK(source.set_transform(cubeId, transform).ok());

  std::vector<Object> scene;
  CHECK(source.get_scene_objects(&scene).ok());
  std::vector<std::uint8_t> bytes;
  CHECK(serialize_project(scene, &bytes).ok());
  CHECK(bytes.size() > 16);

  std::vector<Object> decoded;
  CHECK(deserialize_project(bytes, &decoded).ok());
  CHECK(decoded.size() == 2);
  CHECK(decoded[0].id == cubeId);
  CHECK(decoded[0].name == "Saved Cube");
  CHECK(decoded[0].mesh.positions_m.size() == 8);
  CHECK(decoded[0].mesh.triangles.size() == 36);
  CHECK(decoded[0].transform.translation_m.y == -2.5f);
  CHECK(decoded[0].transform.rotation_euler_rad.z == 0.6f);
  CHECK(decoded[0].transform.scale.y == 0.75f);
  CHECK(decoded[1].id == planeId);
  CHECK(decoded[1].mesh.positions_m.size() == 4);
  CHECK(decoded[1].mesh.triangles.size() == 6);

  std::vector<std::uint8_t> corrupted = bytes;
  corrupted[0] ^= 0xff;
  std::vector<Object> rejectedOutput;
  CHECK_CODE(deserialize_project(corrupted, &rejectedOutput), ErrorCode::InvalidArgument);
  CHECK(rejectedOutput.empty());

  Engine restored;
  ObjectId oldId = 0;
  CHECK(restored.create_primitive(PrimitiveKind::Plane, 1.0f, "Temporary", &oldId).ok());
  CHECK(restored.can_undo());
  CHECK(restored.replace_scene(decoded).ok());
  CHECK(restored.object_count() == 2);
  CHECK(!restored.can_undo());
  CHECK(!restored.can_redo());
  CHECK_CODE(restored.undo(), ErrorCode::NothingToUndo);

  ObjectInfo info;
  CHECK(restored.get_object_info(cubeId, &info).ok());
  CHECK(info.transform.translation_m.x == 1.25f);
  CHECK(info.transform.scale.z == 2.0f);

  ObjectId nextId = 0;
  CHECK(restored.create_primitive(PrimitiveKind::Cube, 1.0f, "After Load", &nextId).ok());
  CHECK(nextId > planeId);

  std::vector<Object> invalid = decoded;
  invalid.push_back(decoded.front());
  CHECK_CODE(restored.replace_scene(invalid), ErrorCode::InvalidArgument);
  CHECK(restored.object_count() == 3);
}

void test_scene_snapshot_tracks_geometry_and_history()
{
  Engine engine;
  std::vector<Object> objects;
  CHECK(engine.get_scene_objects(&objects).ok());
  CHECK(objects.empty());

  ObjectId id = 0;
  CHECK(engine.create_primitive(PrimitiveKind::Cube, 2.0f, "Viewport Cube", &id).ok());
  CHECK(engine.get_scene_objects(&objects).ok());
  CHECK(objects.size() == 1);
  CHECK(objects[0].id == id);
  CHECK(objects[0].name == "Viewport Cube");
  CHECK(objects[0].mesh.positions_m.size() == 8);
  CHECK(objects[0].mesh.triangles.size() == 36);

  Transform transform;
  transform.translation_m = {1.0f, 2.0f, 3.0f};
  CHECK(engine.set_transform(id, transform).ok());
  CHECK(engine.get_scene_objects(&objects).ok());
  CHECK(objects.size() == 1);
  CHECK(objects[0].transform.translation_m.x == 1.0f);
  CHECK(objects[0].transform.translation_m.y == 2.0f);
  CHECK(objects[0].transform.translation_m.z == 3.0f);

  CHECK(engine.undo().ok());
  CHECK(engine.get_scene_objects(&objects).ok());
  CHECK(objects.size() == 1);
  CHECK(objects[0].transform.translation_m.x == 0.0f);

  CHECK(engine.delete_object(id).ok());
  CHECK(engine.get_scene_objects(&objects).ok());
  CHECK(objects.empty());
  CHECK(engine.undo().ok());
  CHECK(engine.get_scene_objects(&objects).ok());
  CHECK(objects.size() == 1);
  CHECK(objects[0].id == id);
}

}  // namespace

int main()
{
  test_viewport_camera_navigation();
  test_cube_geometry();
  test_plane_orientation();
  test_extended_primitive_geometry();
  test_primitive_validation();
  test_transform_validation();
  test_undo_redo_create_transform_delete();
  test_new_command_clears_redo_and_ids_not_reused();
  test_history_is_bounded();
  test_object_limit();
  test_concurrent_creation();
  test_scene_snapshot_tracks_geometry_and_history();
  test_project_roundtrip_and_scene_replacement();

  if (g_failures != 0) {
    std::fprintf(stderr, "%d check(s) failed\n", g_failures);
    return 1;
  }
  std::printf("all core tests passed\n");
  return 0;
}
