// SPDX-License-Identifier: MIT

/// @file
/// @brief Conversion functions between UTF-8, UTF-16, and UTF-32.
#pragma once

#include <string>
#include <string_view>

#include "encoding_error.hpp"
#include "on_error.hpp"
#include "result.hpp"

namespace trysac::utf8_transcoder {

/// @brief Converts a UTF-8 string to UTF-16.
/// @param input UTF-8 encoded string.
/// @param policy what to do with ill-formed input (default Strict).
/// @return Result containing the UTF-16 string, or the first error with its offset. Replace mode never returns an
/// error.
[[nodiscard]] Result<std::u16string, EncodingError> utf8_to_utf16(std::string_view input,
                                                                  OnError policy = OnError::Strict);

/// @brief Converts a UTF-8 string to UTF-32.
/// @param input UTF-8 encoded string.
/// @param policy what to do with ill-formed input (default Strict).
/// @return Result containing the UTF-32 string, or the first error with its offset. Replace mode never returns an
/// error.
[[nodiscard]] Result<std::u32string, EncodingError> utf8_to_utf32(std::string_view input,
                                                                  OnError policy = OnError::Strict);

/// @brief Converts a UTF-16 string to UTF-8.
/// @param input UTF-16 encoded string.
/// @param policy what to do with ill-formed input (default Strict).
/// @return Result containing the UTF-8 string, or the first error with its offset. Replace mode never returns an error.
[[nodiscard]] Result<std::string, EncodingError> utf16_to_utf8(std::u16string_view input,
                                                               OnError policy = OnError::Strict);

/// @brief Converts a UTF-16 string to UTF-32.
/// @param input UTF-16 encoded string.
/// @param policy what to do with ill-formed input (default Strict).
/// @return Result containing the UTF-32 string, or the first error with its offset. Replace mode never returns an
/// error.
[[nodiscard]] Result<std::u32string, EncodingError> utf16_to_utf32(std::u16string_view input,
                                                                   OnError policy = OnError::Strict);

/// @brief Converts a UTF-32 string to UTF-8.
/// @param input UTF-32 encoded string.
/// @param policy what to do with ill-formed input (default Strict).
/// @return Result containing the UTF-8 string, or the first error with its offset. Replace mode never returns an error.
[[nodiscard]] Result<std::string, EncodingError> utf32_to_utf8(std::u32string_view input,
                                                               OnError policy = OnError::Strict);

/// @brief Converts a UTF-32 string to UTF-16.
/// @param input UTF-32 encoded string.
/// @param policy what to do with ill-formed input (default Strict).
/// @return Result containing the UTF-16 string, or the first error with its offset. Replace mode never returns an
/// error.
[[nodiscard]] Result<std::u16string, EncodingError> utf32_to_utf16(std::u32string_view input,
                                                                   OnError policy = OnError::Strict);

}  // namespace trysac::utf8_transcoder
