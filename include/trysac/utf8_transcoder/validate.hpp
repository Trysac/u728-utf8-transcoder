// SPDX-License-Identifier: MIT

/// @file
/// @brief UTF-8 validation with precise error reporting.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace trysac::utf8_transcoder {

/// @brief The kinds of errors that can occur in UTF-8.
enum class Utf8ErrorKind : std::uint8_t {
  /// The sequence is overlong (e.g., C0 80). The bytes C0 and C1 can only start such a sequence.
  overlong,
  /// The sequence encodes a surrogate code point (e.g., ED A0 80).
  surrogate,
  /// The sequence encodes a code point greater than U+10FFFF (e.g., F4 90 80 80).
  too_large,
  /// The input ends inside a sequence that is well formed so far (e.g., E2 82).
  truncated,
  /// A byte cannot appear at its position: a continuation byte without a lead byte, a byte F5 to FF, or any byte
  /// other than a continuation byte inside a sequence (e.g., the 41 in E2 41).
  unexpected_byte,
};

/// @brief Information about the first UTF-8 error.
struct Utf8ValidationError {
  /// The byte offset (0-based) of the error: the unexpected byte itself for unexpected_byte, and the first byte of the
  /// sequence for every other kind.
  std::size_t offset;
  /// The kind of error.
  Utf8ErrorKind kind;
};

/// @brief Validates a byte sequence as UTF-8 and returns the first error, if any.
/// @param bytes The input bytes to validate.
/// @return std::nullopt if valid, otherwise the first error.
/// @note This function is noexcept and does not allocate.
[[nodiscard]] std::optional<Utf8ValidationError> validate_utf8(std::span<const std::byte> bytes) noexcept;

}  // namespace trysac::utf8_transcoder
