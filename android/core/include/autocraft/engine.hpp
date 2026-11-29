// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <cstddef>
#include <mutex>
#include <string>

#include "autocraft/command.hpp"
#include "autocraft/scene.hpp"
#include "autocraft/status.hpp"
#include "autocraft/types.hpp"

namespace autocraft {

/// Version of the native API exposed through JNI. Bump it on any incompatible
/// change; the Kotlin side refuses to run against a different version.
constexpr int kApiVersion = 1;

/// The single entry point for scene changes. Thread-safe: every call takes an
/// internal lock, and no exception escapes (failures become a Status).
class Engine {
 public:
  Engine() = default;
  Engine(const Engine &) = delete;
  Engine &operator=(const Engine &) = delete;

  Status create_primitive(PrimitiveKind kind,
                          float size_m,
                          const std::string &name,
                          ObjectId *out_id);
  Status create_primitive_from_code(int kind_code,
                                    float size_m,
                                    const std::string &name,
                                    ObjectId *out_id);
  Status set_transform(ObjectId id, const Transform &transform);
  Status delete_object(ObjectId id);
  Status undo();
  Status redo();

  Status get_object_info(ObjectId id, ObjectInfo *out) const;
  std::size_t object_count() const;
  bool can_undo() const;
  bool can_redo() const;

  /// Records and returns an error produced by a caller (for example the JNI
  /// layer rejecting a null argument) so that last_error_* stays accurate.
  Status reject(ErrorCode code, std::string message);

  ErrorCode last_error_code() const;
  std::string last_error_message() const;

 private:
  template <typename F>
  Status guarded(F &&fn) const;
  void record(const Status &status) const;

  mutable std::mutex mutex_;
  mutable ErrorCode last_code_ = ErrorCode::Ok;
  mutable std::string last_message_;
  Scene scene_;
  History history_;
};

}  // namespace autocraft
