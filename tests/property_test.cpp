#include <array>
#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <random>
#include <span>
#include <string>
#include <string_view>

#include "reference_decode.hpp"
#include "trysac/utf8_transcoder/convert.hpp"
#include "trysac/utf8_transcoder/on_error.hpp"
#include "trysac/utf8_transcoder/stream_decoder.hpp"
#include "trysac/utf8_transcoder/validate.hpp"

namespace lib = trysac::utf8_transcoder;

namespace {

std::string encode_utf8(char32_t cp) {
  const auto value = static_cast<std::uint32_t>(cp);
  std::string utf8;
  if (value <= 0x7FU) {
    utf8.push_back(static_cast<char>(value));
  } else if (value <= 0x7FFU) {
    utf8.push_back(static_cast<char>(0xC0U | (value >> 6U)));
    utf8.push_back(static_cast<char>(0x80U | (value & 0x3FU)));
  } else if (value <= 0xFFFFU) {
    utf8.push_back(static_cast<char>(0xE0U | (value >> 12U)));
    utf8.push_back(static_cast<char>(0x80U | ((value >> 6U) & 0x3FU)));
    utf8.push_back(static_cast<char>(0x80U | (value & 0x3FU)));
  } else {
    utf8.push_back(static_cast<char>(0xF0U | (value >> 18U)));
    utf8.push_back(static_cast<char>(0x80U | ((value >> 12U) & 0x3FU)));
    utf8.push_back(static_cast<char>(0x80U | ((value >> 6U) & 0x3FU)));
    utf8.push_back(static_cast<char>(0x80U | (value & 0x3FU)));
  }
  return utf8;
}

std::u16string encode_utf16(char32_t cp) {
  const auto value = static_cast<std::uint32_t>(cp);
  std::u16string utf16;
  if (value <= 0xFFFFU) {
    utf16.push_back(static_cast<char16_t>(value));
  } else {
    const auto v = value - 0x10000U;
    utf16.push_back(static_cast<char16_t>(0xD800U + (v >> 10U)));
    utf16.push_back(static_cast<char16_t>(0xDC00U + (v & 0x3FFU)));
  }
  return utf16;
}

int pick(std::mt19937& rng, int low, int high) { return std::uniform_int_distribution<int>(low, high)(rng); }

std::string random_ascii(std::mt19937& rng) {
  std::string input;
  const int length = pick(rng, 0, 40);
  for (int i = 0; i < length; ++i) {
    input.push_back(static_cast<char>(pick(rng, 0, 0x7F)));
  }
  return input;
}

std::string random_text(std::mt19937& rng) {
  // Runs of ASCII longer than one block of the fast path, mixed with sequences of two, three and four bytes.
  std::string input;
  const int parts = pick(rng, 1, 5);
  for (int i = 0; i < parts; ++i) {
    input += random_ascii(rng);
    input += encode_utf8(static_cast<char32_t>(pick(rng, 0x80, 0x7FF)));
    input += encode_utf8(static_cast<char32_t>(pick(rng, 0xE000, 0xFFFF)));
    input += encode_utf8(static_cast<char32_t>(pick(rng, 0x10000, 0x10FFFF)));
  }
  return input;
}

void mutate(std::string& input, std::mt19937& rng) {
  const auto at = static_cast<std::size_t>(pick(rng, 0, static_cast<int>(input.size()) - 1));
  switch (pick(rng, 0, 3)) {
    case 0:
      input.at(at) = static_cast<char>(pick(rng, 0, 0xFF));
      break;
    case 1:
      input.erase(at, 1);
      break;
    case 2:
      input.insert(at, 1, static_cast<char>(pick(rng, 0x80, 0xFF)));
      break;
    default:
      input.resize(at);
      break;
  }
}

std::u16string to_utf16(const std::u32string& text) {
  std::u16string out;
  for (const char32_t cp : text) {
    out += encode_utf16(cp);
  }
  return out;
}

// Decodes the input in chunks of random size. The value is empty when the decoder reports an error.
std::optional<std::u32string> stream_decode(std::string_view input, lib::OnError policy, std::mt19937& rng) {
  lib::StreamDecoder decoder(policy);
  std::u32string out;
  while (!input.empty()) {
    const std::string_view chunk = input.substr(0, static_cast<std::size_t>(pick(rng, 1, 9)));
    input.remove_prefix(chunk.size());
    const auto part = decoder.push(std::as_bytes(std::span<const char>(chunk)));
    if (!part.has_value()) {
      return std::nullopt;
    }
    out.append(part.value().begin(), part.value().end());
  }
  const auto last = decoder.finish();
  if (!last.has_value()) {
    return std::nullopt;
  }
  out.append(last.value().begin(), last.value().end());
  return out;
}

// Returns the name of the first function that disagrees with the reference decoder, or an empty text.
std::string_view first_difference(const std::string& input, std::mt19937& rng) {
  const ReferenceText expected = reference_decode(input);
  if (lib::validate_utf8(std::as_bytes(std::span<const char>(input))).has_value() == expected.well_formed) {
    return "validate_utf8";
  }
  const auto strict = lib::utf8_to_utf32(input);
  if (strict.has_value() != expected.well_formed || (strict.has_value() && strict.value() != expected.text)) {
    return "utf8_to_utf32 strict";
  }
  const auto replaced = lib::utf8_to_utf32(input, lib::OnError::Replace);
  if (!replaced.has_value() || replaced.value() != expected.text) {
    return "utf8_to_utf32 replace";
  }
  const auto units = lib::utf8_to_utf16(input, lib::OnError::Replace);
  if (!units.has_value() || units.value() != to_utf16(expected.text)) {
    return "utf8_to_utf16 replace";
  }
  if (stream_decode(input, lib::OnError::Replace, rng) != expected.text) {
    return "StreamDecoder replace";
  }
  const auto stream = stream_decode(input, lib::OnError::Strict, rng);
  if (stream.has_value() != expected.well_formed || (stream.has_value() && *stream != expected.text)) {
    return "StreamDecoder strict";
  }
  return "";
}

}  // namespace

TEST_CASE("the library matches reference_decode for 100,000 random inputs and mutations", "[property]") {
  constexpr std::array<std::uint32_t, 10> seeds = {1U, 2U, 3U, 4U, 5U, 6U, 7U, 8U, 9U, 10U};
  constexpr int inputs_per_seed = 10000;
  int ill_formed = 0;
  for (const auto seed : seeds) {
    std::mt19937 rng(seed);
    for (int i = 0; i < inputs_per_seed; ++i) {
      std::string input = i % 4 == 0 ? random_ascii(rng) : random_text(rng);
      if (i % 4 > 1) {
        mutate(input, rng);
      }
      ill_formed += reference_decode(input).well_formed ? 0 : 1;
      const std::string_view difference = first_difference(input, rng);
      if (!difference.empty()) {
        FAIL(difference << " differs from the reference for seed " << seed << ", input " << i);
      }
    }
  }
  // The comparison is only useful when many inputs are ill formed.
  CHECK(ill_formed > 20000);
}

TEST_CASE("every code point roundtrips through each pair of encodings", "[property]") {
  for (std::uint32_t cp = 0U; cp <= 0x10FFFFU; ++cp) {
    if (cp >= 0xD800U && cp <= 0xDFFFU) {
      continue;
    }
    const auto code_point = static_cast<char32_t>(cp);
    const std::string utf8 = encode_utf8(code_point);
    const std::u16string utf16 = encode_utf16(code_point);
    const std::u32string utf32(1U, code_point);

    const auto validation = lib::validate_utf8(std::as_bytes(std::span<const char>(utf8.data(), utf8.size())));
    if (validation.has_value()) {
      FAIL("code point " << cp << " failed UTF-8 validation");
      return;
    }

    const auto u8_to_16 = lib::utf8_to_utf16(utf8);
    const auto u8_to_32 = lib::utf8_to_utf32(utf8);
    const auto u16_to_8 = lib::utf16_to_utf8(utf16);
    const auto u16_to_32 = lib::utf16_to_utf32(utf16);
    const auto u32_to_8 = lib::utf32_to_utf8(utf32);
    const auto u32_to_16 = lib::utf32_to_utf16(utf32);

    if (!u8_to_16.has_value() || u8_to_16.value() != utf16 || !u8_to_32.has_value() || u8_to_32.value() != utf32 ||
        !u16_to_8.has_value() || u16_to_8.value() != utf8 || !u16_to_32.has_value() || u16_to_32.value() != utf32 ||
        !u32_to_8.has_value() || u32_to_8.value() != utf8 || !u32_to_16.has_value() || u32_to_16.value() != utf16) {
      FAIL("roundtrip failed for code point " << cp);
      return;
    }
  }
}
