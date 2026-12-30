// SPDX-License-Identifier: MIT

/// @file
/// @brief Internal: the one UTF-8 decoding step that validation, conversion and streaming share.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "trysac/utf8_transcoder/encoding_error.hpp"
#include "trysac/utf8_transcoder/validate.hpp"

namespace trysac::utf8_transcoder::detail {

/// @brief The code point that replaces ill-formed input.
inline constexpr char32_t replacement_character = 0xFFFD;

/// @brief What decode_step found at the start of its input.
enum class StepStatus : std::uint8_t {
  /// A complete, well-formed sequence.
  complete,
  /// An ill-formed sequence.
  invalid,
  /// The input ends inside a sequence that is well formed so far.
  incomplete,
};

/// @brief Result of decoding one sequence.
struct Step {
  /// What was found.
  StepStatus status = StepStatus::complete;
  /// The code point, when complete.
  char32_t code_point = 0;
  /// Bytes of the sequence, or of its maximal subpart when it is not complete.
  std::size_t length = 1;
  /// Offset of the error from the first byte of the sequence.
  std::size_t error_offset = 0;
  /// Kind of the error, when not complete.
  Utf8ErrorKind kind = Utf8ErrorKind::unexpected_byte;
};

/// @brief Decodes the sequence at the start of the input.
/// @param bytes the input; must not be empty.
/// @return the step.
[[nodiscard]] Step decode_step(std::span<const std::byte> bytes) noexcept;

/// @brief Counts the ASCII bytes at the start of the input, eight at a time.
/// @param bytes the input.
/// @return the length of the ASCII prefix.
[[nodiscard]] std::size_t ascii_prefix_length(std::span<const std::byte> bytes) noexcept;

/// @brief Builds the error for a step that is not complete.
/// @param code the error code.
/// @param step the step.
/// @param start offset of the first byte of the sequence in the input.
/// @return the error, with the offset of the error and a message that names its kind.
[[nodiscard]] EncodingError step_error(ErrorCode code, const Step& step, std::size_t start);

}  // namespace trysac::utf8_transcoder::detail
