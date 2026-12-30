// SPDX-License-Identifier: MIT

/// @file
/// @brief The EncodingError exception and its error codes.
#pragma once

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>

namespace trysac::utf8_transcoder {

/// @brief Machine-readable error codes used by EncodingError.
enum class ErrorCode : std::uint8_t {
  /// The input is not valid UTF-8.
  invalid_utf8,
  /// The input is not valid UTF-16.
  invalid_utf16,
  /// The input is not valid UTF-32.
  invalid_utf32,
  /// The output buffer is too small.
  buffer_too_small,
  /// The stream finished with an incomplete sequence.
  incomplete_stream,
};

/// @brief Error value for encoding and decoding failures. The library returns it in a Result and never throws it.
class EncodingError : public std::runtime_error {
 public:
  /// @brief Constructs an EncodingError with a code, an optional message and the position of the error.
  /// @param code the error code.
  /// @param message human-readable message; when empty, a default text for the code is used.
  /// @param offset position of the error, counted in code units of the input (bytes for UTF-8).
  explicit EncodingError(ErrorCode code, const std::string& message = "", std::size_t offset = 0);

  /// @brief Returns the error code.
  /// @return the error code.
  [[nodiscard]] ErrorCode code() const noexcept { return code_; }

  /// @brief Returns the position of the error in the input.
  /// @return the offset in code units of the input. For StreamDecoder it counts from the start of the stream. For
  ///         buffer_too_small it is 0 and has no meaning.
  [[nodiscard]] std::size_t offset() const noexcept { return offset_; }

 private:
  ErrorCode code_;
  std::size_t offset_;
};

}  // namespace trysac::utf8_transcoder
