#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_exception.hpp>
#include <string>
#include <string_view>

#include "trysac/utf8_transcoder/convert.hpp"
#include "trysac/utf8_transcoder/encoding_error.hpp"
#include "trysac/utf8_transcoder/on_error.hpp"
#include "trysac/utf8_transcoder/result.hpp"

namespace lib = trysac::utf8_transcoder;

TEST_CASE("utf8_to_utf16 converts euro sign to single UTF-16 unit", "[convert]") {
  const std::string input = "\xE2\x82\xAC";  // UTF-8 for €
  const auto result = lib::utf8_to_utf16(input);
  REQUIRE(result.has_value());
  const std::u16string& out = result.value();
  REQUIRE(out.size() == 1U);
  CHECK(out.at(0) == 0x20AC);
}

TEST_CASE("utf8_to_utf16 returns Result<std::u16string>, a std::expected-like type", "[convert]") {
  // The library ships its own std::expected-like Result type because the build targets C++20.
  const std::string input = "€";
  const lib::Result<std::u16string, lib::EncodingError> result = lib::utf8_to_utf16(input);
  REQUIRE(result.has_value());
  REQUIRE(result.value().size() == 1U);
  CHECK(result.value().at(0) == 0x20AC);
}

TEST_CASE("all six conversion directions exist and work for basic text", "[convert]") {
  const std::string utf8 = "Hello";
  const std::u16string utf16 = u"Hello";
  const std::u32string utf32 = U"Hello";

  SECTION("utf8 -> utf16") {
    const auto r = lib::utf8_to_utf16(utf8);
    REQUIRE(r.has_value());
    CHECK(r.value() == utf16);
  }
  SECTION("utf8 -> utf32") {
    const auto r = lib::utf8_to_utf32(utf8);
    REQUIRE(r.has_value());
    CHECK(r.value() == utf32);
  }
  SECTION("utf16 -> utf8") {
    const auto r = lib::utf16_to_utf8(utf16);
    REQUIRE(r.has_value());
    CHECK(r.value() == utf8);
  }
  SECTION("utf16 -> utf32") {
    const auto r = lib::utf16_to_utf32(utf16);
    REQUIRE(r.has_value());
    CHECK(r.value() == utf32);
  }
  SECTION("utf32 -> utf8") {
    const auto r = lib::utf32_to_utf8(utf32);
    REQUIRE(r.has_value());
    CHECK(r.value() == utf8);
  }
  SECTION("utf32 -> utf16") {
    const auto r = lib::utf32_to_utf16(utf32);
    REQUIRE(r.has_value());
    CHECK(r.value() == utf16);
  }
}

TEST_CASE("invalid inputs return EncodingError", "[convert]") {
  SECTION("invalid UTF-8") {
    const std::string bad = "\xC0\x80";  // overlong
    const auto r = lib::utf8_to_utf16(bad);
    REQUIRE(!r.has_value());
    CHECK(r.error().code() == lib::ErrorCode::invalid_utf8);
  }
  SECTION("lone surrogate in UTF-16") {
    const std::u16string bad = u"\xD800";  // high surrogate alone
    const auto r = lib::utf16_to_utf8(bad);
    REQUIRE(!r.has_value());
    CHECK(r.error().code() == lib::ErrorCode::invalid_utf16);
  }
  SECTION("code point > U+10FFFF in UTF-32") {
    const std::u32string bad = U"\x110000";
    const auto r = lib::utf32_to_utf8(bad);
    REQUIRE(!r.has_value());
    CHECK(r.error().code() == lib::ErrorCode::invalid_utf32);
  }
  SECTION("invalid lead byte in UTF-8") {
    const std::string bad = "\x80";
    const auto r = lib::utf8_to_utf16(bad);
    REQUIRE(!r.has_value());
    CHECK(r.error().code() == lib::ErrorCode::invalid_utf8);
  }
  SECTION("truncated UTF-8") {
    const std::string bad = "\xE2\x82";
    const auto r = lib::utf8_to_utf16(bad);
    REQUIRE(!r.has_value());
    CHECK(r.error().code() == lib::ErrorCode::invalid_utf8);
  }
  SECTION("invalid continuation byte in UTF-8") {
    const std::string bad = "\xE2\x41\xAC";
    const auto r = lib::utf8_to_utf16(bad);
    REQUIRE(!r.has_value());
    CHECK(r.error().code() == lib::ErrorCode::invalid_utf8);
  }
  SECTION("surrogate in UTF-8") {
    const std::string bad = "\xED\xA0\x80";
    const auto r = lib::utf8_to_utf16(bad);
    REQUIRE(!r.has_value());
    CHECK(r.error().code() == lib::ErrorCode::invalid_utf8);
  }
  SECTION("too large in UTF-8") {
    const std::string bad = "\xF4\x90\x80\x80";
    const auto r = lib::utf8_to_utf16(bad);
    REQUIRE(!r.has_value());
    CHECK(r.error().code() == lib::ErrorCode::invalid_utf8);
  }
  SECTION("invalid low surrogate in UTF-16") {
    const std::u16string bad = u"\xD800\x0041";
    const auto r = lib::utf16_to_utf8(bad);
    REQUIRE(!r.has_value());
    CHECK(r.error().code() == lib::ErrorCode::invalid_utf16);
  }
  SECTION("lone low surrogate in UTF-16") {
    const std::u16string bad = u"\xDC00";
    const auto r = lib::utf16_to_utf8(bad);
    REQUIRE(!r.has_value());
    CHECK(r.error().code() == lib::ErrorCode::invalid_utf16);
  }
  SECTION("surrogate in UTF-32") {
    const std::u32string bad = U"\xD800";
    const auto r = lib::utf32_to_utf8(bad);
    REQUIRE(!r.has_value());
    CHECK(r.error().code() == lib::ErrorCode::invalid_utf32);
  }
  SECTION("utf8_to_utf32 propagates invalid UTF-8") {
    const std::string bad = "\xC0\x80";
    const auto r = lib::utf8_to_utf32(bad);
    REQUIRE(!r.has_value());
    CHECK(r.error().code() == lib::ErrorCode::invalid_utf8);
  }
  SECTION("utf16_to_utf32 propagates invalid UTF-16") {
    const std::u16string bad = u"\xDC00";
    const auto r = lib::utf16_to_utf32(bad);
    REQUIRE(!r.has_value());
    CHECK(r.error().code() == lib::ErrorCode::invalid_utf16);
  }
  SECTION("utf32_to_utf16 propagates invalid UTF-32") {
    const std::u32string bad = U"\x110000";
    const auto r = lib::utf32_to_utf16(bad);
    REQUIRE(!r.has_value());
    CHECK(r.error().code() == lib::ErrorCode::invalid_utf32);
  }
}

TEST_CASE("a lone UTF-16 surrogate is an error in strict mode and one U+FFFD in replace mode", "[convert]") {
  const std::u16string high = {u'a', 0xD800, u'b'};
  const std::u16string low = {u'a', 0xDC00, u'b'};
  const std::u16string last = {u'a', 0xD83D};
  const std::u16string reversed = {0xDC00, 0xD800};
  const std::u16string high_before_pair = {0xD83D, 0xD83D, 0xDE00};

  const auto strict = lib::utf16_to_utf32(high);
  REQUIRE(!strict.has_value());
  CHECK(strict.error().code() == lib::ErrorCode::invalid_utf16);
  CHECK(strict.error().offset() == 1U);

  CHECK(lib::utf16_to_utf32(high, lib::OnError::Replace).value() == U"a\uFFFDb");
  CHECK(lib::utf16_to_utf32(low, lib::OnError::Replace).value() == U"a\uFFFDb");
  CHECK(lib::utf16_to_utf32(last, lib::OnError::Replace).value() == U"a\uFFFD");
  CHECK(lib::utf16_to_utf32(reversed, lib::OnError::Replace).value() == U"\uFFFD\uFFFD");
  CHECK(lib::utf16_to_utf32(high_before_pair, lib::OnError::Replace).value() == U"\uFFFD\U0001F600");
  CHECK(lib::utf16_to_utf8(high, lib::OnError::Replace).value() ==
        "a\xEF\xBF\xBD"
        "b");
}

TEST_CASE("replace mode covers UTF-8 and UTF-32 input", "[convert]") {
  const std::string overlong = "\xF0\x80\x80\x41";
  CHECK(lib::utf8_to_utf32(overlong, lib::OnError::Replace).value() == U"\uFFFD\uFFFD\uFFFDA");
  CHECK(lib::utf8_to_utf16(overlong, lib::OnError::Replace).value() == u"\uFFFD\uFFFD\uFFFDA");

  const std::u32string values = {U'a', 0xD800, 0x110000, U'b'};
  CHECK(lib::utf32_to_utf16(values, lib::OnError::Replace).value() == u"a\uFFFD\uFFFDb");
  CHECK(lib::utf32_to_utf8(values, lib::OnError::Replace).value() ==
        "a\xEF\xBF\xBD\xEF\xBF\xBD"
        "b");
}

TEST_CASE("conversion errors carry the offset and the kind", "[convert]") {
  const auto utf8 = lib::utf8_to_utf16("0123456789\xE2\x82\xAC\xED\xA0\x80");
  REQUIRE(!utf8.has_value());
  CHECK(utf8.error().offset() == 13U);
  CHECK(std::string(utf8.error().what()) == "surrogate code point at byte 13");

  const auto utf32 = lib::utf32_to_utf8(std::u32string{U'a', U'b', 0x110000});
  REQUIRE(!utf32.has_value());
  CHECK(utf32.error().offset() == 2U);
}
