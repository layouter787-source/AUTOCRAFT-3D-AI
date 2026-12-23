// SPDX-License-Identifier: GPL-2.0-or-later
#include "autocraft/engine.hpp"

#include <exception>
#include <memory>
#include <new>
#include <utility>
#include <cmath>
#include <limits>
#include <unordered_set>

#include "autocraft/primitives.hpp"
#include "autocraft/validation.hpp"
#include "autocraft/limits.hpp"

namespace autocraft {

namespace {

/// Keeps messages printable ASCII so they are always valid when handed to JNI.
std::string sanitize_message(const std::string &message)
{
  std::string out;
  out.reserve(message.size());
  for (const char c : message) {
    const unsigned char u = static_cast<unsigned char>(c);
    out.push_back((u >= 0x20 && u < 0x7F) ? c : '?');
  }
  return out;
}

}  // namespace

void Engine::record(const Status &status) const
{
  if (status.ok()) {
    last_code_ = ErrorCode::Ok;
    last_message_.clear();
  }
  else {
    last_code_ = status.code();
    last_message_ = sanitize_message(status.message());
  }
}

template <typename F>
Status Engine::guarded(F &&fn) const
{
  std::lock_guard<std::mutex> lock(mutex_);
  Status status;
  try {
    status = fn();
  }
  catch (const std::bad_alloc &) {
    status = Status::Error(ErrorCode::Internal, "out of memory");
  }
  catch (const std::exception &) {
    status = Status::Error(ErrorCode::Internal, "unexpected internal error");
  }
  catch (...) {
    status = Status::Error(ErrorCode::Internal, "unknown internal error");
  }
  record(status);
  return status;
}

Status Engine::create_primitive(PrimitiveKind kind,
                                float size_m,
                                const std::string &name,
                                ObjectId *out_id)
{
  return guarded([&]() -> Status {
    if (out_id == nullptr) {
      return Status::Error(ErrorCode::InvalidArgument, "output pointer is null");
    }
    auto command = std::make_unique<CreatePrimitiveCommand>(kind, size_m, name);
    const CreatePrimitiveCommand *raw = command.get();
    const Status status = history_.execute(scene_, std::move(command));
    if (!status.ok()) {
      return status;
    }
    // The newest command is always retained by History, so raw is valid here.
    *out_id = raw->created_id();
    return Status::Ok();
  });
}

Status Engine::create_primitive_from_code(int kind_code,
                                          float size_m,
                                          const std::string &name,
                                          ObjectId *out_id)
{
  PrimitiveKind kind = PrimitiveKind::Cube;
  const Status mapped = primitive_kind_from_code(kind_code, &kind);
  if (!mapped.ok()) {
    return reject(mapped.code(), mapped.message());
  }
  return create_primitive(kind, size_m, name, out_id);
}

Status Engine::set_transform(ObjectId id, const Transform &transform)
{
  return guarded([&]() -> Status {
    return history_.execute(scene_, std::make_unique<SetTransformCommand>(id, transform));
  });
}

Status Engine::delete_object(ObjectId id)
{
  return guarded(
      [&]() -> Status { return history_.execute(scene_, std::make_unique<DeleteObjectCommand>(id)); });
}

Status Engine::replace_scene(std::vector<Object> objects)
{
  return guarded([&]() -> Status {
    if (objects.size() > Limits::kMaxObjects) {
      return Status::Error(ErrorCode::LimitExceeded, "project object limit exceeded");
    }
    std::unordered_set<ObjectId> ids;
    ids.reserve(objects.size());
    std::size_t totalVertices = 0;
    std::size_t totalIndices = 0;
    for (const Object &object : objects) {
      if (object.id == 0 || object.id == std::numeric_limits<ObjectId>::max() ||
          !ids.insert(object.id).second) {
        return Status::Error(ErrorCode::InvalidArgument, "invalid or duplicate project object id");
      }
      Status status = validate_name(object.name);
      if (!status.ok()) return status;
      status = validate_transform(object.transform);
      if (!status.ok()) return status;
      if (object.mesh.positions_m.size() > Limits::kMaxMeshVertices ||
          object.mesh.triangles.size() > Limits::kMaxMeshIndices ||
          object.mesh.triangles.size() % 3 != 0 ||
          totalVertices > Limits::kMaxProjectVertices - object.mesh.positions_m.size() ||
          totalIndices > Limits::kMaxProjectIndices - object.mesh.triangles.size()) {
        return Status::Error(ErrorCode::LimitExceeded, "project geometry budget exceeded");
      }
      totalVertices += object.mesh.positions_m.size();
      totalIndices += object.mesh.triangles.size();
      for (const Vec3 &point : object.mesh.positions_m) {
        if (!std::isfinite(point.x) || !std::isfinite(point.y) || !std::isfinite(point.z)) {
          return Status::Error(ErrorCode::NonFiniteValue, "project mesh contains non-finite vertices");
        }
      }
      for (const std::uint32_t index : object.mesh.triangles) {
        if (index >= object.mesh.positions_m.size()) {
          return Status::Error(ErrorCode::InvalidArgument, "project mesh index is out of range");
        }
      }
    }
    scene_.replace(std::move(objects));
    history_.clear();
    return Status::Ok();
  });
}

Status Engine::undo()
{
  return guarded([&]() -> Status { return history_.undo(scene_); });
}

Status Engine::redo()
{
  return guarded([&]() -> Status { return history_.redo(scene_); });
}

Status Engine::get_object_info(ObjectId id, ObjectInfo *out) const
{
  return guarded([&]() -> Status {
    if (out == nullptr) {
      return Status::Error(ErrorCode::InvalidArgument, "output pointer is null");
    }
    const Object *object = scene_.find(id);
    if (object == nullptr) {
      return Status::Error(ErrorCode::NotFound, "object not found");
    }
    out->vertex_count = object->mesh.positions_m.size();
    out->triangle_count = object->mesh.triangles.size() / 3;
    out->transform = object->transform;
    return Status::Ok();
  });
}

Status Engine::get_scene_objects(std::vector<Object> *out) const
{
  return guarded([&]() -> Status {
    if (out == nullptr) {
      return Status::Error(ErrorCode::InvalidArgument, "snapshot output is null");
    }
    out->clear();
    out->reserve(scene_.object_count());
    for (const auto &entry : scene_.objects()) {
      out->push_back(entry.second);
    }
    return Status::Ok();
  });
}

std::size_t Engine::object_count() const
{
  std::lock_guard<std::mutex> lock(mutex_);
  return scene_.object_count();
}

bool Engine::can_undo() const
{
  std::lock_guard<std::mutex> lock(mutex_);
  return history_.can_undo();
}

bool Engine::can_redo() const
{
  std::lock_guard<std::mutex> lock(mutex_);
  return history_.can_redo();
}

Status Engine::reject(ErrorCode code, std::string message)
{
  const Status status = Status::Error(code, std::move(message));
  std::lock_guard<std::mutex> lock(mutex_);
  record(status);
  return status;
}

ErrorCode Engine::last_error_code() const
{
  std::lock_guard<std::mutex> lock(mutex_);
  return last_code_;
}

std::string Engine::last_error_message() const
{
  std::lock_guard<std::mutex> lock(mutex_);
  return last_message_;
}

}  // namespace autocraft
