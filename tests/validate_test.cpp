#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_exception.hpp>
#include <cstddef>
#include <optional>
#include <span>
#include <vector>

#include "trysac/utf8_transcoder/validate.hpp"

namespace lib = trysac::utf8_transcoder;

using std::byte;

namespace {

void check_first_error(const std::vector<byte>& bytes, std::size_t offset, lib::Utf8ErrorKind kind) {
  const auto err = lib::validate_utf8(bytes);
  if (!err.has_value()) {
    FAIL("expected a validation error");
    return;
  }
  CHECK(err->offset == offset);
  CHECK(err->kind == kind);
}

}  // namespace

TEST_CASE("validate_utf8 accepts valid sequences", "[validate]") {
  const std::vector<byte> valid = {
      byte(0x24),                                      // '$'
      byte(0xC2), byte(0xA2),                          // '¢'
      byte(0xE2), byte(0x82), byte(0xAC),              // '€'
      byte(0xF0), byte(0x90), byte(0x8D), byte(0x88),  // U+10348
  };
  CHECK(!lib::validate_utf8(valid).has_value());
}

TEST_CASE("validate_utf8 reports specific errors", "[validate]") {
  SECTION("overlong C0 80") {
    const std::vector<byte> bytes = {byte(0xC0), byte(0x80)};
    check_first_error(bytes, 0U, lib::Utf8ErrorKind::overlong);
  }
  SECTION("surrogate ED A0 80") {
    const std::vector<byte> bytes = {byte(0xED), byte(0xA0), byte(0x80)};
    check_first_error(bytes, 0U, lib::Utf8ErrorKind::surrogate);
  }
  SECTION("too_large F4 90 80 80") {
    const std::vector<byte> bytes = {byte(0xF4), byte(0x90), byte(0x80), byte(0x80)};
    check_first_error(bytes, 0U, lib::Utf8ErrorKind::too_large);
  }
  SECTION("truncated E2 82") {
    const std::vector<byte> bytes = {byte(0xE2), byte(0x82)};
    check_first_error(bytes, 0U, lib::Utf8ErrorKind::truncated);
  }
  SECTION("unexpected byte") {
    const std::vector<byte> bytes = {byte(0x80)};
    check_first_error(bytes, 0U, lib::Utf8ErrorKind::unexpected_byte);
  }
  SECTION("invalid lead byte F5") {
    const std::vector<byte> bytes = {byte(0xF5), byte(0x80), byte(0x80), byte(0x80)};
    check_first_error(bytes, 0U, lib::Utf8ErrorKind::unexpected_byte);
  }
  SECTION("overlong E0 80 80") {
    const std::vector<byte> bytes = {byte(0xE0), byte(0x80), byte(0x80)};
    check_first_error(bytes, 0U, lib::Utf8ErrorKind::overlong);
  }
  SECTION("overlong F0 80 80 80") {
    const std::vector<byte> bytes = {byte(0xF0), byte(0x80), byte(0x80), byte(0x80)};
    check_first_error(bytes, 0U, lib::Utf8ErrorKind::overlong);
  }
  SECTION("missing second continuation byte") {
    const std::vector<byte> bytes = {byte(0xE2), byte(0x41), byte(0xAC)};
    check_first_error(bytes, 1U, lib::Utf8ErrorKind::unexpected_byte);
  }
  SECTION("missing third continuation byte") {
    const std::vector<byte> bytes = {byte(0xE2), byte(0x82), byte(0x41)};
    check_first_error(bytes, 2U, lib::Utf8ErrorKind::unexpected_byte);
  }
  SECTION("a visible bad byte wins over the end of the input") {
    check_first_error({byte(0xE2), byte(0x41)}, 1U, lib::Utf8ErrorKind::unexpected_byte);
    check_first_error({byte(0xED), byte(0xA0)}, 0U, lib::Utf8ErrorKind::surrogate);
    check_first_error({byte(0xF0), byte(0x80)}, 0U, lib::Utf8ErrorKind::overlong);
    check_first_error({byte(0xF4), byte(0x90)}, 0U, lib::Utf8ErrorKind::too_large);
    check_first_error({byte(0xC0)}, 0U, lib::Utf8ErrorKind::overlong);
  }
  SECTION("the offset counts the valid text before the error") {
    std::vector<byte> bytes(20, byte(0x61));
    bytes.insert(bytes.end(), {byte(0xE2), byte(0x82), byte(0xAC), byte(0xED), byte(0xA0), byte(0x80)});
    check_first_error(bytes, 23U, lib::Utf8ErrorKind::surrogate);
  }
}
