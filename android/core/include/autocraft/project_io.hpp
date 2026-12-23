// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <cstdint>
#include <vector>

#include "autocraft/status.hpp"
#include "autocraft/types.hpp"

namespace autocraft {

/// Versioned, bounded binary project container. Mesh data is preserved verbatim.
constexpr std::uint32_t kProjectFormatVersion = 1;

Status serialize_project(const std::vector<Object> &objects,
                         std::vector<std::uint8_t> *out_bytes);
Status deserialize_project(const std::vector<std::uint8_t> &bytes,
                           std::vector<Object> *out_objects);

}  // namespace autocraft
