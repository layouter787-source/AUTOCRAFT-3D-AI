// SPDX-License-Identifier: GPL-2.0-or-later
#include "autocraft/validation.hpp"

#include <cmath>

#include "autocraft/limits.hpp"

namespace autocraft {

namespace {

bool is_finite(const Vec3 &v)
{
  return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

bool within_abs(const Vec3 &v, float limit)
{
  return std::fabs(v.x) <= limit && std::fabs(v.y) <= limit && std::fabs(v.z) <= limit;
}

}  // namespace

Status validate_primitive_size(float size_m)
{
  if (!std::isfinite(size_m)) {
    return Status::Error(ErrorCode::NonFiniteValue, "size must be a finite number");
  }
  if (size_m <= 0.0f) {
    return Status::Error(ErrorCode::InvalidArgument, "size must be greater than zero");
  }
  if (size_m > Limits::kMaxPrimitiveSizeM) {
    return Status::Error(ErrorCode::LimitExceeded, "size exceeds the maximum primitive size");
  }
  return Status::Ok();
}

Status validate_name(const std::string &name)
{
  if (name.empty()) {
    return Status::Error(ErrorCode::InvalidArgument, "name must not be empty");
  }
  if (name.size() > Limits::kMaxNameBytes) {
    return Status::Error(ErrorCode::LimitExceeded, "name exceeds the maximum length");
  }
  for (const char c : name) {
    const unsigned char u = static_cast<unsigned char>(c);
    if (u < 0x20 || u == 0x7F) {
      return Status::Error(ErrorCode::InvalidArgument, "name contains control characters");
    }
  }
  return Status::Ok();
}

Status validate_transform(const Transform &transform)
{
  if (!is_finite(transform.translation_m) || !is_finite(transform.rotation_euler_rad) ||
      !is_finite(transform.scale))
  {
    return Status::Error(ErrorCode::NonFiniteValue, "transform values must be finite numbers");
  }
  if (!within_abs(transform.translation_m, Limits::kMaxAbsTranslationM)) {
    return Status::Error(ErrorCode::LimitExceeded, "translation exceeds the allowed range");
  }
  const Vec3 &s = transform.scale;
  if (s.x <= 0.0f || s.y <= 0.0f || s.z <= 0.0f) {
    return Status::Error(ErrorCode::InvalidArgument, "scale components must be greater than zero");
  }
  if (s.x > Limits::kMaxScale || s.y > Limits::kMaxScale || s.z > Limits::kMaxScale) {
    return Status::Error(ErrorCode::LimitExceeded, "scale exceeds the allowed range");
  }
  return Status::Ok();
}

}  // namespace autocraft
