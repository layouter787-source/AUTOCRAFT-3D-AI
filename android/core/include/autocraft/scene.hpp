// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <cstddef>
#include <map>
#include <vector>

#include "autocraft/types.hpp"

namespace autocraft {

/// Plain scene container. It performs no validation: all mutation must
/// go through commands (command.hpp) so that it is validated and undoable.
class Scene {
 public:
  std::size_t object_count() const noexcept { return objects_.size(); }

  const Object *find(ObjectId id) const;
  Object *find(ObjectId id);

  /// Read-only object map. Callers must hold the owning Engine lock.
  const std::map<ObjectId, Object> &objects() const noexcept { return objects_; }

  /// Ids are never reused, even after undo or delete.
  ObjectId allocate_id() noexcept { return next_id_++; }

  void insert(Object object);

  /// Removes the object. If `removed` is not null it receives the object.
  bool erase(ObjectId id, Object *removed);

  /// Atomically replaces all scene objects and advances the next id.
  void replace(std::vector<Object> objects);

 private:
  std::map<ObjectId, Object> objects_;
  ObjectId next_id_ = 1;
};

}  // namespace autocraft
