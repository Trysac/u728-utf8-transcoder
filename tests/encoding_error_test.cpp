#include <catch2/catch_test_macros.hpp>
#include <string>

#include "trysac/utf8_transcoder/encoding_error.hpp"

namespace lib = trysac::utf8_transcoder;

TEST_CASE("EncodingError defaults its message from the error code", "[error]") {
  CHECK(std::string(lib::EncodingError(lib::ErrorCode::invalid_utf8).what()) == "invalid UTF-8");
  CHECK(std::string(lib::EncodingError(lib::ErrorCode::invalid_utf16).what()) == "invalid UTF-16");
  CHECK(std::string(lib::EncodingError(lib::ErrorCode::invalid_utf32).what()) == "invalid UTF-32");
  CHECK(std::string(lib::EncodingError(lib::ErrorCode::buffer_too_small).what()) == "buffer too small");
  CHECK(std::string(lib::EncodingError(lib::ErrorCode::incomplete_stream).what()) == "incomplete stream");
  const lib::EncodingError custom(lib::ErrorCode::invalid_utf8, "custom message");
  CHECK(std::string(custom.what()) == "custom message");
  CHECK(custom.code() == lib::ErrorCode::invalid_utf8);
  CHECK(custom.offset() == 0U);
  CHECK(lib::EncodingError(lib::ErrorCode::invalid_utf16, "", 7U).offset() == 7U);
}
