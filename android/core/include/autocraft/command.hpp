// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <memory>
#include <string>
#include <vector>

#include "autocraft/scene.hpp"
#include "autocraft/status.hpp"
#include "autocraft/types.hpp"

namespace autocraft {

/// A typed, validated, reversible scene mutation. `apply` must leave the scene
/// untouched when it returns an error. `revert` undoes a successful `apply`
/// (it may throw std::bad_alloc, which History handles without corrupting state).
/// `apply` may be called again after `revert` (redo).
class Command {
 public:
  virtual ~Command() = default;
  virtual const char *name() const noexcept = 0;
  virtual Status apply(Scene &scene) = 0;
  virtual void revert(Scene &scene) = 0;
};

class CreatePrimitiveCommand final : public Command {
 public:
  CreatePrimitiveCommand(PrimitiveKind kind, float size_m, std::string name);

  const char *name() const noexcept override { return "create_primitive"; }
  Status apply(Scene &scene) override;
  void revert(Scene &scene) override;

  /// Valid only after a successful `apply`.
  ObjectId created_id() const noexcept { return object_.id; }

 private:
  PrimitiveKind kind_;
  float size_m_;
  std::string name_;
  bool built_ = false;
  Object object_;
};

class SetTransformCommand final : public Command {
 public:
  SetTransformCommand(ObjectId id, const Transform &transform);

  const char *name() const noexcept override { return "set_transform"; }
  Status apply(Scene &scene) override;
  void revert(Scene &scene) override;

 private:
  ObjectId id_;
  Transform new_;
  Transform old_;
  bool has_old_ = false;
};

class DeleteObjectCommand final : public Command {
 public:
  explicit DeleteObjectCommand(ObjectId id);

  const char *name() const noexcept override { return "delete_object"; }
  Status apply(Scene &scene) override;
  void revert(Scene &scene) override;

 private:
  ObjectId id_;
  Object saved_;
  bool has_saved_ = false;
};

/// Linear undo/redo history bounded by Limits::kMaxHistoryDepth.
class History {
 public:
  Status execute(Scene &scene, std::unique_ptr<Command> command);
  Status undo(Scene &scene);
  Status redo(Scene &scene);

  bool can_undo() const noexcept { return !undo_.empty(); }
  bool can_redo() const noexcept { return !redo_.empty(); }
  void clear() noexcept { undo_.clear(); redo_.clear(); }

 private:
  std::vector<std::unique_ptr<Command>> undo_;
  std::vector<std::unique_ptr<Command>> redo_;
};

}  // namespace autocraft
