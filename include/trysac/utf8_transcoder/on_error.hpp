// SPDX-License-Identifier: MIT

/// @file
/// @brief The policy for ill-formed input shared by the conversions and the stream decoder.
#pragma once

#include <cstdint>

namespace trysac::utf8_transcoder {

/// @brief Policy for ill-formed input.
enum class OnError : std::uint8_t {
  /// Strict mode: stop at the first ill-formed sequence and return an error.
  Strict,
  /// Replace mode: write one U+FFFD for each ill-formed part and continue. In UTF-8 a part is a maximal subpart as
  /// the Unicode Standard defines it; in UTF-16 it is a lone surrogate; in UTF-32 it is a value that is a surrogate
  /// or is above U+10FFFF.
  Replace,
};

}  // namespace trysac::utf8_transcoder
