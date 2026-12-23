// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <string>

#include "autocraft/status.hpp"
#include "autocraft/types.hpp"

namespace autocraft {

Status validate_primitive_size(float size_m);
Status validate_name(const std::string &name);
Status validate_transform(const Transform &transform);

}  // namespace autocraft
