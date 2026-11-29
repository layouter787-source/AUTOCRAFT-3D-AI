// SPDX-License-Identifier: GPL-2.0-or-later
#include "autocraft/command.hpp"

#include <utility>

#include "autocraft/limits.hpp"
#include "autocraft/primitives.hpp"
#include "autocraft/validation.hpp"

namespace autocraft {

// ---------------------------------------------------------------------------
// CreatePrimitiveCommand

CreatePrimitiveCommand::CreatePrimitiveCommand(PrimitiveKind kind, float size_m, std::string name)
    : kind_(kind), size_m_(size_m), name_(std::move(name))
{
}

Status CreatePrimitiveCommand::apply(Scene &scene)
{
  if (!built_) {
    Status status = validate_primitive_size(size_m_);
    if (!status.ok()) {
      return status;
    }
    status = validate_name(name_);
    if (!status.ok()) {
      return status;
    }
    if (scene.object_count() >= Limits::kMaxObjects) {
      return Status::Error(ErrorCode::LimitExceeded, "object limit reached");
    }
    Object object;
    object.mesh = make_primitive_mesh(kind_, size_m_);
    object.name = name_;
    object.id = scene.allocate_id();
    object_ = std::move(object);
    built_ = true;
  }
  else if (scene.object_count() >= Limits::kMaxObjects) {
    return Status::Error(ErrorCode::LimitExceeded, "object limit reached");
  }
  scene.insert(object_);
  return Status::Ok();
}

void CreatePrimitiveCommand::revert(Scene &scene)
{
  scene.erase(object_.id, nullptr);
}

// ---------------------------------------------------------------------------
// SetTransformCommand

SetTransformCommand::SetTransformCommand(ObjectId id, const Transform &transform)
    : id_(id), new_(transform)
{
}

Status SetTransformCommand::apply(Scene &scene)
{
  const Status status = validate_transform(new_);
  if (!status.ok()) {
    return status;
  }
  Object *object = scene.find(id_);
  if (object == nullptr) {
    return Status::Error(ErrorCode::NotFound, "object not found");
  }
  if (!has_old_) {
    old_ = object->transform;
    has_old_ = true;
  }
  object->transform = new_;
  return Status::Ok();
}

void SetTransformCommand::revert(Scene &scene)
{
  Object *object = scene.find(id_);
  if (object != nullptr) {
    object->transform = old_;
  }
}

// ---------------------------------------------------------------------------
// DeleteObjectCommand

DeleteObjectCommand::DeleteObjectCommand(ObjectId id) : id_(id) {}

Status DeleteObjectCommand::apply(Scene &scene)
{
  Object removed;
  if (!scene.erase(id_, &removed)) {
    return Status::Error(ErrorCode::NotFound, "object not found");
  }
  saved_ = std::move(removed);
  has_saved_ = true;
  return Status::Ok();
}

void DeleteObjectCommand::revert(Scene &scene)
{
  if (has_saved_) {
    scene.insert(saved_);
  }
}

// ---------------------------------------------------------------------------
// History

Status History::execute(Scene &scene, std::unique_ptr<Command> command)
{
  if (!command) {
    return Status::Error(ErrorCode::InvalidArgument, "command is null");
  }
  // Reserve first so that recording the command cannot throw after the scene changed.
  undo_.reserve(undo_.size() + 1);
  const Status status = command->apply(scene);
  if (!status.ok()) {
    return status;
  }
  redo_.clear();
  undo_.push_back(std::move(command));
  if (undo_.size() > Limits::kMaxHistoryDepth) {
    undo_.erase(undo_.begin());
  }
  return Status::Ok();
}

Status History::undo(Scene &scene)
{
  if (undo_.empty()) {
    return Status::Error(ErrorCode::NothingToUndo, "nothing to undo");
  }
  redo_.reserve(redo_.size() + 1);
  undo_.back()->revert(scene);
  redo_.push_back(std::move(undo_.back()));
  undo_.pop_back();
  return Status::Ok();
}

Status History::redo(Scene &scene)
{
  if (redo_.empty()) {
    return Status::Error(ErrorCode::NothingToRedo, "nothing to redo");
  }
  undo_.reserve(undo_.size() + 1);
  const Status status = redo_.back()->apply(scene);
  if (!status.ok()) {
    return status;
  }
  undo_.push_back(std::move(redo_.back()));
  redo_.pop_back();
  if (undo_.size() > Limits::kMaxHistoryDepth) {
    undo_.erase(undo_.begin());
  }
  return Status::Ok();
}

}  // namespace autocraft
