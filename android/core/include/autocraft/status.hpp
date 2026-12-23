// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <string>
#include <utility>

namespace autocraft {

/// Stable error codes. The numeric values are part of the JNI/Kotlin contract
/// (see docs/android/ARCHITECTURE_FOUNDATION.md). Never reorder or reuse them.
enum class ErrorCode : int {
  Ok = 0,
  InvalidArgument = 1,
  NonFiniteValue = 2,
  LimitExceeded = 3,
  NotFound = 4,
  NothingToUndo = 5,
  NothingToRedo = 6,
  Internal = 7,
};

class Status {
 public:
  Status() = default;

  static Status Ok() { return Status(); }
  static Status Error(ErrorCode code, std::string message) {
    return Status(code, std::move(message));
  }

  bool ok() const { return code_ == ErrorCode::Ok; }
  ErrorCode code() const { return code_; }
  const std::string &message() const { return message_; }

 private:
  Status(ErrorCode code, std::string message) : code_(code), message_(std::move(message)) {}

  ErrorCode code_ = ErrorCode::Ok;
  std::string message_;
};

}  // namespace autocraft
