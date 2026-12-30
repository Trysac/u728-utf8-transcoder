// SPDX-License-Identifier: MIT

/// @file
/// @brief Buffer-oriented conversion utilities.
#pragma once

#include <cstddef>
#include <span>
#include <string_view>

#include "encoding_error.hpp"
#include "result.hpp"

namespace trysac::utf8_transcoder {

/// @brief Computes the exact number of UTF-16 code units needed to represent a UTF-8 string.
/// @param input the UTF-8 string.
/// @return Result containing the number of UTF-16 units, or an EncodingError if the input is invalid.
/// @note This function does not allocate when the input is valid.
[[nodiscard]] Result<std::size_t, EncodingError> utf16_length_from_utf8(std::string_view input);

/// @brief Converts UTF-8 bytes into a pre-allocated buffer of UTF-16 code units.
/// @param input the UTF-8 bytes.
/// @param output the output buffer. It needs at least the number of units that utf16_length_from_utf8 returns; units
///        after the converted text are not changed.
/// @return Result containing the number of UTF-16 units written, or an EncodingError: buffer_too_small if the text
///         does not fit, invalid_utf8 if the input is invalid. On error nothing is written to the output buffer.
/// @note This function does not allocate when it succeeds.
[[nodiscard]] Result<std::size_t, EncodingError> convert_into(std::span<const std::byte> input,
                                                              std::span<char16_t> output);

}  // namespace trysac::utf8_transcoder
