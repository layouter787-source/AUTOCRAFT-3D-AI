// SPDX-License-Identifier: GPL-2.0-or-later
#include "autocraft/project_io.hpp"

#include <cmath>
#include <cstring>
#include <limits>
#include <unordered_set>
#include <utility>

#include "autocraft/limits.hpp"
#include "autocraft/validation.hpp"

namespace autocraft {
namespace {

constexpr std::uint8_t kMagic[8] = {'A', 'C', 'R', 'A', 'F', 'T', 'P', 'J'};

class Writer {
 public:
  explicit Writer(std::vector<std::uint8_t> *bytes) : bytes_(bytes) {}

  bool raw(const void *data, std::size_t size)
  {
    if (!bytes_ || size > Limits::kMaxProjectBytes ||
        bytes_->size() > Limits::kMaxProjectBytes - size) {
      return false;
    }
    const auto *begin = static_cast<const std::uint8_t *>(data);
    bytes_->insert(bytes_->end(), begin, begin + size);
    return true;
  }

  bool u32(std::uint32_t value)
  {
    const std::uint8_t data[4] = {
        static_cast<std::uint8_t>(value),
        static_cast<std::uint8_t>(value >> 8),
        static_cast<std::uint8_t>(value >> 16),
        static_cast<std::uint8_t>(value >> 24)};
    return raw(data, sizeof(data));
  }

  bool u64(std::uint64_t value)
  {
    return u32(static_cast<std::uint32_t>(value)) &&
           u32(static_cast<std::uint32_t>(value >> 32));
  }

  bool f32(float value)
  {
    std::uint32_t bits = 0;
    static_assert(sizeof(bits) == sizeof(value), "float must be 32-bit");
    std::memcpy(&bits, &value, sizeof(bits));
    return u32(bits);
  }

 private:
  std::vector<std::uint8_t> *bytes_;
};

class Reader {
 public:
  explicit Reader(const std::vector<std::uint8_t> &bytes) : bytes_(bytes) {}

  bool raw(void *out, std::size_t size)
  {
    if (size > bytes_.size() - offset_) return false;
    if (size != 0) std::memcpy(out, bytes_.data() + offset_, size);
    offset_ += size;
    return true;
  }

  bool u32(std::uint32_t *out)
  {
    std::uint8_t data[4]{};
    if (!out || !raw(data, sizeof(data))) return false;
    *out = static_cast<std::uint32_t>(data[0]) |
           (static_cast<std::uint32_t>(data[1]) << 8) |
           (static_cast<std::uint32_t>(data[2]) << 16) |
           (static_cast<std::uint32_t>(data[3]) << 24);
    return true;
  }

  bool u64(std::uint64_t *out)
  {
    std::uint32_t low = 0, high = 0;
    if (!out || !u32(&low) || !u32(&high)) return false;
    *out = static_cast<std::uint64_t>(low) |
           (static_cast<std::uint64_t>(high) << 32);
    return true;
  }

  bool f32(float *out)
  {
    std::uint32_t bits = 0;
    if (!out || !u32(&bits)) return false;
    std::memcpy(out, &bits, sizeof(bits));
    return true;
  }

  std::size_t remaining() const { return bytes_.size() - offset_; }

 private:
  const std::vector<std::uint8_t> &bytes_;
  std::size_t offset_ = 0;
};

Status validate_project_objects(const std::vector<Object> &objects)
{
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
      return Status::Error(ErrorCode::InvalidArgument, "project contains an invalid or duplicate object id");
    }
    Status status = validate_name(object.name);
    if (!status.ok()) return status;
    status = validate_transform(object.transform);
    if (!status.ok()) return status;
    if (object.mesh.positions_m.size() > Limits::kMaxMeshVertices ||
        object.mesh.triangles.size() > Limits::kMaxMeshIndices ||
        object.mesh.triangles.size() % 3 != 0) {
      return Status::Error(ErrorCode::LimitExceeded, "project mesh limits or triangle layout are invalid");
    }
    if (totalVertices > Limits::kMaxProjectVertices - object.mesh.positions_m.size() ||
        totalIndices > Limits::kMaxProjectIndices - object.mesh.triangles.size()) {
      return Status::Error(ErrorCode::LimitExceeded, "project geometry budget exceeded");
    }
    totalVertices += object.mesh.positions_m.size();
    totalIndices += object.mesh.triangles.size();
    for (const Vec3 &p : object.mesh.positions_m) {
      if (!std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z)) {
        return Status::Error(ErrorCode::NonFiniteValue, "project mesh contains non-finite vertices");
      }
    }
    for (const std::uint32_t index : object.mesh.triangles) {
      if (index >= object.mesh.positions_m.size()) {
        return Status::Error(ErrorCode::InvalidArgument, "project mesh contains an out-of-range index");
      }
    }
  }
  return Status::Ok();
}

}  // namespace

Status serialize_project(const std::vector<Object> &objects,
                         std::vector<std::uint8_t> *out_bytes)
{
  if (!out_bytes) {
    return Status::Error(ErrorCode::InvalidArgument, "project output buffer is null");
  }
  const Status valid = validate_project_objects(objects);
  if (!valid.ok()) return valid;

  std::vector<std::uint8_t> encoded;
  encoded.reserve(16);
  Writer writer(&encoded);
  if (!writer.raw(kMagic, sizeof(kMagic)) ||
      !writer.u32(kProjectFormatVersion) ||
      !writer.u32(static_cast<std::uint32_t>(objects.size()))) {
    return Status::Error(ErrorCode::LimitExceeded, "project file exceeds the size limit");
  }

  for (const Object &object : objects) {
    if (!writer.u64(object.id) ||
        !writer.u32(static_cast<std::uint32_t>(object.name.size())) ||
        !writer.raw(object.name.data(), object.name.size())) {
      return Status::Error(ErrorCode::LimitExceeded, "project file exceeds the size limit");
    }
    const Transform &t = object.transform;
    const float values[9] = {
        t.translation_m.x, t.translation_m.y, t.translation_m.z,
        t.rotation_euler_rad.x, t.rotation_euler_rad.y, t.rotation_euler_rad.z,
        t.scale.x, t.scale.y, t.scale.z};
    for (const float value : values) {
      if (!writer.f32(value)) {
        return Status::Error(ErrorCode::LimitExceeded, "project file exceeds the size limit");
      }
    }
    if (!writer.u32(static_cast<std::uint32_t>(object.mesh.positions_m.size())) ||
        !writer.u32(static_cast<std::uint32_t>(object.mesh.triangles.size()))) {
      return Status::Error(ErrorCode::LimitExceeded, "project file exceeds the size limit");
    }
    for (const Vec3 &p : object.mesh.positions_m) {
      if (!writer.f32(p.x) || !writer.f32(p.y) || !writer.f32(p.z)) {
        return Status::Error(ErrorCode::LimitExceeded, "project file exceeds the size limit");
      }
    }
    for (const std::uint32_t index : object.mesh.triangles) {
      if (!writer.u32(index)) {
        return Status::Error(ErrorCode::LimitExceeded, "project file exceeds the size limit");
      }
    }
  }

  out_bytes->swap(encoded);
  return Status::Ok();
}

Status deserialize_project(const std::vector<std::uint8_t> &bytes,
                           std::vector<Object> *out_objects)
{
  if (!out_objects) {
    return Status::Error(ErrorCode::InvalidArgument, "project scene output is null");
  }
  if (bytes.size() > Limits::kMaxProjectBytes || bytes.size() < 16) {
    return Status::Error(ErrorCode::LimitExceeded, "project file size is invalid");
  }
  Reader reader(bytes);
  std::uint8_t magic[sizeof(kMagic)]{};
  std::uint32_t version = 0, objectCount = 0;
  if (!reader.raw(magic, sizeof(magic)) ||
      std::memcmp(magic, kMagic, sizeof(kMagic)) != 0 ||
      !reader.u32(&version) || !reader.u32(&objectCount)) {
    return Status::Error(ErrorCode::InvalidArgument, "project header is invalid");
  }
  if (version != kProjectFormatVersion) {
    return Status::Error(ErrorCode::InvalidArgument, "unsupported project format version");
  }
  if (objectCount > Limits::kMaxObjects) {
    return Status::Error(ErrorCode::LimitExceeded, "project object limit exceeded");
  }

  std::vector<Object> decoded;
  decoded.reserve(objectCount);
  for (std::uint32_t i = 0; i < objectCount; ++i) {
    Object object;
    std::uint32_t nameLength = 0, vertexCount = 0, indexCount = 0;
    if (!reader.u64(&object.id) || !reader.u32(&nameLength) ||
        nameLength == 0 || nameLength > Limits::kMaxNameBytes ||
        nameLength > reader.remaining()) {
      return Status::Error(ErrorCode::InvalidArgument, "project object header is invalid");
    }
    object.name.resize(nameLength);
    if (!reader.raw(&object.name[0], nameLength)) {
      return Status::Error(ErrorCode::InvalidArgument, "project object name is truncated");
    }
    float values[9]{};
    for (float &value : values) {
      if (!reader.f32(&value)) {
        return Status::Error(ErrorCode::InvalidArgument, "project transform is truncated");
      }
    }
    object.transform.translation_m = {values[0], values[1], values[2]};
    object.transform.rotation_euler_rad = {values[3], values[4], values[5]};
    object.transform.scale = {values[6], values[7], values[8]};
    if (!reader.u32(&vertexCount) || !reader.u32(&indexCount) ||
        vertexCount > Limits::kMaxMeshVertices ||
        indexCount > Limits::kMaxMeshIndices || indexCount % 3 != 0) {
      return Status::Error(ErrorCode::LimitExceeded, "project mesh header is invalid");
    }
    constexpr std::size_t kBytesPerVertex = 3 * sizeof(float);
    constexpr std::size_t kBytesPerIndex = sizeof(std::uint32_t);
    const std::size_t needed = static_cast<std::size_t>(vertexCount) * kBytesPerVertex +
                               static_cast<std::size_t>(indexCount) * kBytesPerIndex;
    if (needed > reader.remaining()) {
      return Status::Error(ErrorCode::InvalidArgument, "project mesh data is truncated");
    }
    object.mesh.positions_m.resize(vertexCount);
    object.mesh.triangles.resize(indexCount);
    for (Vec3 &p : object.mesh.positions_m) {
      if (!reader.f32(&p.x) || !reader.f32(&p.y) || !reader.f32(&p.z)) {
        return Status::Error(ErrorCode::InvalidArgument, "project vertex data is truncated");
      }
    }
    for (std::uint32_t &index : object.mesh.triangles) {
      if (!reader.u32(&index)) {
        return Status::Error(ErrorCode::InvalidArgument, "project index data is truncated");
      }
    }
    decoded.push_back(std::move(object));
  }
  if (reader.remaining() != 0) {
    return Status::Error(ErrorCode::InvalidArgument, "project has unexpected trailing data");
  }
  const Status valid = validate_project_objects(decoded);
  if (!valid.ok()) return valid;
  out_objects->swap(decoded);
  return Status::Ok();
}

}  // namespace autocraft
