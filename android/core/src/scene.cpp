// SPDX-License-Identifier: GPL-2.0-or-later
#include "autocraft/scene.hpp"

#include <algorithm>
#include <utility>

namespace autocraft {

const Object *Scene::find(ObjectId id) const
{
  const auto it = objects_.find(id);
  return it == objects_.end() ? nullptr : &it->second;
}

Object *Scene::find(ObjectId id)
{
  const auto it = objects_.find(id);
  return it == objects_.end() ? nullptr : &it->second;
}

void Scene::insert(Object object)
{
  const ObjectId id = object.id;
  objects_[id] = std::move(object);
}

bool Scene::erase(ObjectId id, Object *removed)
{
  const auto it = objects_.find(id);
  if (it == objects_.end()) {
    return false;
  }
  if (removed != nullptr) {
    *removed = std::move(it->second);
  }
  objects_.erase(it);
  return true;
}

void Scene::replace(std::vector<Object> objects)
{
  std::map<ObjectId, Object> replacement;
  ObjectId nextId = 1;
  for (Object &object : objects) {
    nextId = std::max(nextId, object.id + 1);
    replacement.emplace(object.id, std::move(object));
  }
  objects_.swap(replacement);
  next_id_ = nextId;
}

}  // namespace autocraft
