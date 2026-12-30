#include "trysac/utf8_transcoder/encoding_error.hpp"

#include <cstddef>
#include <stdexcept>
#include <string>

namespace trysac::utf8_transcoder {

namespace {
const char* to_string(ErrorCode code) {
  switch (code) {
    case ErrorCode::invalid_utf8:
      return "invalid UTF-8";
    case ErrorCode::invalid_utf16:
      return "invalid UTF-16";
    case ErrorCode::invalid_utf32:
      return "invalid UTF-32";
    case ErrorCode::buffer_too_small:
      return "buffer too small";
    case ErrorCode::incomplete_stream:
      return "incomplete stream";
  }
  return "unknown error";
}
}  // namespace

EncodingError::EncodingError(ErrorCode code, const std::string& message, std::size_t offset)
    : std::runtime_error(message.empty() ? to_string(code) : message), code_(code), offset_(offset) {}

}  // namespace trysac::utf8_transcoder
