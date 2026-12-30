#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_exception.hpp>
#include <cstddef>
#include <span>
#include <string>
#include <vector>

#include "trysac/utf8_transcoder/buffer.hpp"
#include "trysac/utf8_transcoder/encoding_error.hpp"
#include "trysac/utf8_transcoder/result.hpp"

namespace lib = trysac::utf8_transcoder;

TEST_CASE("utf16_length_from_utf8 returns exact size", "[buffer]") {
  const std::string input = "\xE2\x82\xAC";  // €, one UTF-16 unit
  const auto len = lib::utf16_length_from_utf8(input);
  REQUIRE(len.has_value());
  CHECK(len.value() == 1U);

  const std::string input2 = "A\xF0\x90\x8D\x88";  // A + U+10348 (2 UTF-16 units)
  const auto len2 = lib::utf16_length_from_utf8(input2);
  REQUIRE(len2.has_value());
  CHECK(len2.value() == 3U);  // 'A' (1) + surrogate pair (2)
}

TEST_CASE("convert_into writes to buffer and returns size", "[buffer]") {
  const std::string input = "\xE2\x82\xAC";
  const auto bytes = std::as_bytes(std::span<const char>(input.data(), input.size()));
  std::vector<char16_t> output(1);
  const auto result = lib::convert_into(bytes, output);
  REQUIRE(result.has_value());
  CHECK(result.value() == 1U);
  REQUIRE(output.size() == 1U);
  CHECK(output.at(0) == 0x20AC);
}

TEST_CASE("convert_into returns buffer_too_small and writes nothing", "[buffer]") {
  // Four units are needed: A, the surrogate pair of U+10348, and B. Every smaller part of the array is refused.
  const std::string input =
      "A\xF0\x90\x8D\x88"
      "B";
  const auto bytes = std::as_bytes(std::span<const char>(input));
  constexpr char16_t sentinel = 0x5A5A;
  for (std::size_t size = 0; size < 4U; ++size) {
    std::vector<char16_t> storage(8, sentinel);
    const auto result = lib::convert_into(bytes, std::span<char16_t>(storage).subspan(2, size));
    REQUIRE(!result.has_value());
    CHECK(result.error().code() == lib::ErrorCode::buffer_too_small);
    CHECK(storage == std::vector<char16_t>(8, sentinel));
  }
}

TEST_CASE("convert_into leaves the units after the text unchanged", "[buffer]") {
  const std::string input = "A\xF0\x90\x8D\x88";
  std::vector<char16_t> output(5, 0x5A5A);
  const auto result = lib::convert_into(std::as_bytes(std::span<const char>(input)), output);
  REQUIRE(result.has_value());
  CHECK(result.value() == 3U);
  CHECK(output == std::vector<char16_t>{0x41, 0xD800, 0xDF48, 0x5A5A, 0x5A5A});
}

TEST_CASE("utf16_length_from_utf8 reports invalid UTF-8", "[buffer]") {
  const std::string input = "\xC0\x80";
  const auto len = lib::utf16_length_from_utf8(input);
  REQUIRE(!len.has_value());
  CHECK(len.error().code() == lib::ErrorCode::invalid_utf8);
}

TEST_CASE("convert_into reports invalid UTF-8", "[buffer]") {
  const std::vector<std::byte> bytes = {std::byte(0xC0), std::byte(0x80)};
  std::vector<char16_t> output(2, 0x5A5A);
  const auto result = lib::convert_into(bytes, output);
  REQUIRE(!result.has_value());
  CHECK(result.error().code() == lib::ErrorCode::invalid_utf8);
  CHECK(output == std::vector<char16_t>(2, 0x5A5A));
}
