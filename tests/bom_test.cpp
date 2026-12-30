#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <cstddef>
#include <optional>
#include <span>
#include <vector>

#include "trysac/utf8_transcoder/bom.hpp"

namespace lib = trysac::utf8_transcoder;

using std::byte;

TEST_CASE("detect_bom recognizes all BOMs", "[bom]") {
  SECTION("UTF-8") {
    const std::vector<byte> bom = {byte(0xEF), byte(0xBB), byte(0xBF)};
    const auto result = lib::detect_bom(bom);
    CHECK(result == lib::Encoding::UTF8);
  }
  SECTION("UTF-16LE") {
    const std::vector<byte> bom = {byte(0xFF), byte(0xFE)};
    const auto result = lib::detect_bom(bom);
    CHECK(result == lib::Encoding::UTF16LE);
  }
  SECTION("UTF-16BE") {
    const std::vector<byte> bom = {byte(0xFE), byte(0xFF)};
    const auto result = lib::detect_bom(bom);
    CHECK(result == lib::Encoding::UTF16BE);
  }
  SECTION("UTF-32LE") {
    const std::vector<byte> bom = {byte(0xFF), byte(0xFE), byte(0x00), byte(0x00)};
    const auto result = lib::detect_bom(bom);
    CHECK(result == lib::Encoding::UTF32LE);
  }
  SECTION("UTF-32BE") {
    const std::vector<byte> bom = {byte(0x00), byte(0x00), byte(0xFE), byte(0xFF)};
    const auto result = lib::detect_bom(bom);
    CHECK(result == lib::Encoding::UTF32BE);
  }
  SECTION("No BOM") {
    const std::vector<byte> data = {byte(0x41)};
    const auto result = lib::detect_bom(data);
    CHECK(!result.has_value());
  }
}

TEST_CASE("detect_bom distinguishes UTF-16LE from UTF-32LE", "[bom]") {
  // FF FE 00 00 should be UTF-32LE, not UTF-16LE
  const std::vector<byte> bytes = {byte(0xFF), byte(0xFE), byte(0x00), byte(0x00)};
  const auto result = lib::detect_bom(bytes);
  CHECK(result == lib::Encoding::UTF32LE);
}

TEST_CASE("detect_bom ignores bytes after the BOM", "[bom]") {
  const std::vector<byte> utf8 = {byte(0xEF), byte(0xBB), byte(0xBF), byte(0x41), byte(0x42)};
  CHECK(lib::detect_bom(utf8) == lib::Encoding::UTF8);
  const std::vector<byte> utf32le = {byte(0xFF), byte(0xFE), byte(0x00), byte(0x00), byte(0x41)};
  CHECK(lib::detect_bom(utf32le) == lib::Encoding::UTF32LE);
}
