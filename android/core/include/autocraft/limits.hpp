// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <cstddef>

namespace autocraft {

/// Hard limits enforced by the core. Every tool exposed to the UI or to AI
/// agents must stay inside these bounds (CLAUDE.md: limit counts, sizes, memory).
struct Limits {
  static constexpr std::size_t kMaxObjects = 10000;
  static constexpr std::size_t kMaxNameBytes = 128;
  static constexpr std::size_t kMaxHistoryDepth = 256;
  static constexpr float kMaxPrimitiveSizeM = 1000.0f;
  static constexpr float kMaxAbsTranslationM = 1.0e6f;
  static constexpr float kMaxScale = 1.0e4f;
  static constexpr std::size_t kMaxProjectBytes = 128u * 1024u * 1024u;
  static constexpr std::size_t kMaxMeshVertices = 2u * 1000u * 1000u;
  static constexpr std::size_t kMaxMeshIndices = 6u * 1000u * 1000u;
  static constexpr std::size_t kMaxProjectVertices = 4u * 1000u * 1000u;
  static constexpr std::size_t kMaxProjectIndices = 12u * 1000u * 1000u;
};

}  // namespace autocraft
