// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "autocraft/status.hpp"
#include "autocraft/types.hpp"

namespace autocraft {

/// Builds a triangle mesh centered at the origin. `size_m` must already be
/// validated (see validate_primitive_size). Cube: edge length. Plane: side
/// length in XY. Sphere: diameter. Cylinder and cone: diameter and height.

Mesh make_primitive_mesh(PrimitiveKind kind, float size_m);

/// Maps the stable integer code used across JNI to a PrimitiveKind.
Status primitive_kind_from_code(int code, PrimitiveKind *out);

}  // namespace autocraft
