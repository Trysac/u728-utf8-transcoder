// SPDX-License-Identifier: MIT

/// @file
/// @brief Streaming UTF-8 decoder with error policies.
#pragma once

#include <cstddef>
#include <memory>
#include <span>
#include <vector>

#include "encoding_error.hpp"
#include "on_error.hpp"
#include "result.hpp"

namespace trysac::utf8_transcoder {

/// @brief A streaming decoder that accepts UTF-8 bytes and emits UTF-32 code points.
/// @details Chunks of any size can be fed. The result does not depend on where the input is cut: an ill-formed sequence
/// is reported or replaced as soon as the byte that breaks it arrives, and only a sequence that is well formed so far
/// (at most three bytes) is kept for the next push(). Call finish() at the end of the stream. A moved-from decoder may
/// only be assigned to or destroyed.
class StreamDecoder {
 public:
  /// @brief Constructs a StreamDecoder with the specified error policy.
  /// @param policy the error policy (default Strict).
  explicit StreamDecoder(OnError policy = OnError::Strict);

  /// @brief Destructor.
  ~StreamDecoder();

  /// @brief Movable.
  StreamDecoder(StreamDecoder&&) noexcept;
  /// @brief Movable assignment.
  /// @return a reference to this decoder.
  StreamDecoder& operator=(StreamDecoder&&) noexcept;

  // Non-copyable.
  StreamDecoder(const StreamDecoder&) = delete;
  StreamDecoder& operator=(const StreamDecoder&) = delete;

  /// @brief Feeds a chunk of UTF-8 bytes to the decoder.
  /// @param bytes the bytes to process.
  /// @return Result containing the code points completed by this chunk, or, in strict mode, an EncodingError with code
  ///         invalid_utf8 and the offset from the start of the stream.
  /// @note A strict error is final for the stream: the code points decoded earlier in the same chunk are not returned,
  ///       and every later push() returns the same error until finish() is called.
  [[nodiscard]] Result<std::vector<char32_t>, EncodingError> push(std::span<const std::byte> bytes);

  /// @brief Ends the stream and resets the decoder, so that it can decode a new stream.
  /// @return In strict mode, the error of the stream if push() returned one, or an EncodingError with code
  ///         incomplete_stream if the stream ends inside a sequence. In replace mode, one U+FFFD if the stream ends
  ///         inside a sequence. Otherwise an empty vector.
  [[nodiscard]] Result<std::vector<char32_t>, EncodingError> finish();

 private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};

}  // namespace trysac::utf8_transcoder
