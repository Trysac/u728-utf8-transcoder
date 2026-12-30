#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_exception.hpp>
#include <cstddef>
#include <optional>
#include <span>
#include <vector>

#include "trysac/utf8_transcoder/encoding_error.hpp"
#include "trysac/utf8_transcoder/on_error.hpp"
#include "trysac/utf8_transcoder/result.hpp"
#include "trysac/utf8_transcoder/stream_decoder.hpp"

namespace lib = trysac::utf8_transcoder;

using std::byte;

TEST_CASE("StreamDecoder strict mode accepts valid chunks of any size", "[stream]") {
  // Euro sign UTF-8 bytes: E2 82 AC
  const std::vector<byte> bytes = {byte(0xE2), byte(0x82), byte(0xAC)};
  const std::span<const byte> all(bytes);
  // Test cut at each byte boundary
  for (size_t cut = 0; cut <= bytes.size(); ++cut) {
    lib::StreamDecoder decoder(lib::OnError::Strict);
    std::vector<char32_t> output;

    if (cut > 0) {
      const auto r1 = decoder.push(all.first(cut));
      REQUIRE(r1.has_value());
      output.insert(output.end(), r1.value().begin(), r1.value().end());
    }
    if (cut < bytes.size()) {
      const auto r2 = decoder.push(all.subspan(cut));
      REQUIRE(r2.has_value());
      output.insert(output.end(), r2.value().begin(), r2.value().end());
    }
    const auto finish = decoder.finish();
    REQUIRE(finish.has_value());
    output.insert(output.end(), finish.value().begin(), finish.value().end());

    REQUIRE(output.size() == 1U);
    CHECK(output.at(0) == 0x20AC);
  }
}

TEST_CASE("StreamDecoder strict mode reports incomplete sequence on finish", "[stream]") {
  // Truncated: E2 82 (missing AC)
  const std::vector<byte> bytes = {byte(0xE2), byte(0x82)};
  lib::StreamDecoder decoder(lib::OnError::Strict);
  const auto r1 = decoder.push(bytes);
  REQUIRE(r1.has_value());  // no output yet
  CHECK(r1.value().empty());
  const auto finish = decoder.finish();
  REQUIRE(!finish.has_value());
  CHECK(finish.error().code() == lib::ErrorCode::incomplete_stream);
}

TEST_CASE("StreamDecoder replace mode uses Unicode maximal subparts", "[stream]") {
  SECTION("invalid second byte keeps each byte as its own maximal subpart") {
    // Input: F0 80 80 41 -> F0 followed by 80 is not a valid prefix, so each byte
    // is its own maximal subpart: three U+FFFD and 'A'.
    const std::vector<byte> bytes = {byte(0xF0), byte(0x80), byte(0x80), byte(0x41)};
    lib::StreamDecoder decoder(lib::OnError::Replace);
    const auto r = decoder.push(bytes);
    REQUIRE(r.has_value());
    const auto& output = r.value();
    REQUIRE(output.size() == 4U);
    CHECK(output.at(0) == 0xFFFD);
    CHECK(output.at(1) == 0xFFFD);
    CHECK(output.at(2) == 0xFFFD);
    CHECK(output.at(3) == 0x41);

    const auto finish = decoder.finish();
    REQUIRE(finish.has_value());
    CHECK(finish.value().empty());
  }
  SECTION("valid prefix is replaced as a single maximal subpart") {
    // Input: F0 90 80 41 -> F0 90 80 is a valid 4-byte prefix, so it becomes one U+FFFD.
    const std::vector<byte> bytes = {byte(0xF0), byte(0x90), byte(0x80), byte(0x41)};
    lib::StreamDecoder decoder(lib::OnError::Replace);
    const auto r = decoder.push(bytes);
    REQUIRE(r.has_value());
    const auto& output = r.value();
    REQUIRE(output.size() == 2U);
    CHECK(output.at(0) == 0xFFFD);
    CHECK(output.at(1) == 0x41);
  }
}

TEST_CASE("StreamDecoder decodes ASCII and multi-byte sequences", "[stream]") {
  const std::vector<byte> bytes = {byte(0x41), byte(0xC2), byte(0xA2), byte(0xF0), byte(0x90), byte(0x8D), byte(0x88)};
  lib::StreamDecoder decoder(lib::OnError::Strict);
  const auto r = decoder.push(bytes);
  REQUIRE(r.has_value());
  REQUIRE(r.value().size() == 3U);
  CHECK(r.value().at(0) == 0x41);
  CHECK(r.value().at(1) == 0xA2);
  CHECK(r.value().at(2) == 0x10348);
}

TEST_CASE("StreamDecoder strict mode rejects invalid sequences in push", "[stream]") {
  SECTION("overlong") {
    const std::vector<byte> bytes = {byte(0xC0), byte(0x80)};
    lib::StreamDecoder decoder(lib::OnError::Strict);
    const auto r = decoder.push(bytes);
    REQUIRE(!r.has_value());
    CHECK(r.error().code() == lib::ErrorCode::invalid_utf8);
    const auto finish = decoder.finish();
    REQUIRE(!finish.has_value());
  }
  SECTION("surrogate") {
    const std::vector<byte> bytes = {byte(0xED), byte(0xA0), byte(0x80)};
    lib::StreamDecoder decoder(lib::OnError::Strict);
    const auto r = decoder.push(bytes);
    REQUIRE(!r.has_value());
    CHECK(r.error().code() == lib::ErrorCode::invalid_utf8);
  }
  SECTION("too large") {
    const std::vector<byte> bytes = {byte(0xF4), byte(0x90), byte(0x80), byte(0x80)};
    lib::StreamDecoder decoder(lib::OnError::Strict);
    const auto r = decoder.push(bytes);
    REQUIRE(!r.has_value());
    CHECK(r.error().code() == lib::ErrorCode::invalid_utf8);
  }
  SECTION("unexpected byte") {
    const std::vector<byte> bytes = {byte(0x80)};
    lib::StreamDecoder decoder(lib::OnError::Strict);
    const auto r = decoder.push(bytes);
    REQUIRE(!r.has_value());
    CHECK(r.error().code() == lib::ErrorCode::invalid_utf8);
  }
}

TEST_CASE("StreamDecoder replace mode handles each error kind", "[stream]") {
  SECTION("unexpected byte") {
    const std::vector<byte> bytes = {byte(0x80)};
    lib::StreamDecoder decoder(lib::OnError::Replace);
    const auto r = decoder.push(bytes);
    REQUIRE(r.has_value());
    REQUIRE(r.value().size() == 1U);
    CHECK(r.value().at(0) == 0xFFFD);
  }
  SECTION("overlong") {
    const std::vector<byte> bytes = {byte(0xC0), byte(0x80)};
    lib::StreamDecoder decoder(lib::OnError::Replace);
    const auto r = decoder.push(bytes);
    REQUIRE(r.has_value());
    REQUIRE(r.value().size() == 2U);
    CHECK(r.value().at(0) == 0xFFFD);
    CHECK(r.value().at(1) == 0xFFFD);
  }
  SECTION("surrogate") {
    const std::vector<byte> bytes = {byte(0xED), byte(0xA0), byte(0x80)};
    lib::StreamDecoder decoder(lib::OnError::Replace);
    const auto r = decoder.push(bytes);
    REQUIRE(r.has_value());
    REQUIRE(r.value().size() == 3U);
    CHECK(r.value().at(0) == 0xFFFD);
    CHECK(r.value().at(1) == 0xFFFD);
    CHECK(r.value().at(2) == 0xFFFD);
  }
  SECTION("too large") {
    const std::vector<byte> bytes = {byte(0xF4), byte(0x90), byte(0x80), byte(0x80)};
    lib::StreamDecoder decoder(lib::OnError::Replace);
    const auto r = decoder.push(bytes);
    REQUIRE(r.has_value());
    REQUIRE(r.value().size() == 4U);
    CHECK(r.value().at(0) == 0xFFFD);
    CHECK(r.value().at(1) == 0xFFFD);
    CHECK(r.value().at(2) == 0xFFFD);
    CHECK(r.value().at(3) == 0xFFFD);
  }
}

TEST_CASE("StreamDecoder replace mode flushes incomplete sequence", "[stream]") {
  // E2 82 is a valid 3-byte prefix, so it is one maximal subpart -> a single U+FFFD.
  const std::vector<byte> bytes = {byte(0xE2), byte(0x82)};
  lib::StreamDecoder decoder(lib::OnError::Replace);
  const auto r = decoder.push(bytes);
  REQUIRE(r.has_value());
  CHECK(r.value().empty());
  const auto finish = decoder.finish();
  REQUIRE(finish.has_value());
  REQUIRE(finish.value().size() == 1U);
  CHECK(finish.value().at(0) == 0xFFFD);
}

namespace {

struct Streamed {
  std::vector<char32_t> text;
  std::optional<lib::EncodingError> error;
};

void add(Streamed& out, const lib::Result<std::vector<char32_t>, lib::EncodingError>& part) {
  if (part.has_value()) {
    out.text.insert(out.text.end(), part.value().begin(), part.value().end());
  } else if (!out.error.has_value()) {
    out.error = part.error();
  }
}

// Decodes the bytes in three chunks, cut at the two positions.
Streamed decode_cut(std::span<const byte> bytes, std::size_t first, std::size_t second, lib::OnError policy) {
  lib::StreamDecoder decoder(policy);
  Streamed out;
  add(out, decoder.push(bytes.first(first)));
  add(out, decoder.push(bytes.subspan(first, second - first)));
  add(out, decoder.push(bytes.subspan(second)));
  add(out, decoder.finish());
  return out;
}

}  // namespace

TEST_CASE("StreamDecoder gives the same result for every pair of cuts", "[stream]") {
  // a, U+00A2, U+20AC, U+10348, then: E2 82 without its third byte, 41, a surrogate, a lone 80, and F0 90 at the end.
  const std::vector<byte> valid = {
      byte(0x61), byte(0xC2), byte(0xA2), byte(0xE2), byte(0x82),
      byte(0xAC), byte(0xF0), byte(0x90), byte(0x8D), byte(0x88),
  };
  std::vector<byte> mixed = valid;
  mixed.insert(mixed.end(), {
                                byte(0xE2),
                                byte(0x82),
                                byte(0x41),
                                byte(0xED),
                                byte(0xA0),
                                byte(0x80),
                                byte(0x80),
                                byte(0xF0),
                                byte(0x90),
                            });
  const std::vector<char32_t> valid_text = {0x61, 0xA2, 0x20AC, 0x10348};
  const std::vector<char32_t> mixed_text = {
      0x61, 0xA2, 0x20AC, 0x10348, 0xFFFD, 0x41, 0xFFFD, 0xFFFD, 0xFFFD, 0xFFFD, 0xFFFD,
  };
  for (std::size_t second = 0; second <= mixed.size(); ++second) {
    for (std::size_t first = 0; first <= second; ++first) {
      const Streamed replaced = decode_cut(mixed, first, second, lib::OnError::Replace);
      CHECK(!replaced.error.has_value());
      CHECK(replaced.text == mixed_text);

      const Streamed strict = decode_cut(mixed, first, second, lib::OnError::Strict);
      CHECK(strict.error.has_value());
      if (strict.error.has_value()) {
        CHECK(strict.error->code() == lib::ErrorCode::invalid_utf8);
        CHECK(strict.error->offset() == 12U);
      }

      if (second <= valid.size()) {
        const Streamed accepted = decode_cut(valid, first, second, lib::OnError::Strict);
        CHECK(!accepted.error.has_value());
        CHECK(accepted.text == valid_text);
      }
    }
  }
}

TEST_CASE("StreamDecoder reports a broken sequence as soon as it is visible", "[stream]") {
  const std::vector<std::vector<byte>> broken = {
      {byte(0xE2), byte(0x41)},
      {byte(0xED), byte(0xA0)},
      {byte(0xF0), byte(0x80)},
      {byte(0xC0)},
  };
  for (const auto& bytes : broken) {
    lib::StreamDecoder strict(lib::OnError::Strict);
    const auto result = strict.push(bytes);
    REQUIRE(!result.has_value());
    CHECK(result.error().code() == lib::ErrorCode::invalid_utf8);
  }
  lib::StreamDecoder replace(lib::OnError::Replace);
  CHECK(replace.push(broken.front()).value() == std::vector<char32_t>{0xFFFD, 0x41});
  CHECK(replace.finish().value().empty());
}

TEST_CASE("StreamDecoder keeps a strict error until finish and then starts a new stream", "[stream]") {
  const std::vector<byte> bad = {byte(0x41), byte(0x80)};
  const std::vector<byte> good = {byte(0x42)};
  lib::StreamDecoder decoder(lib::OnError::Strict);
  CHECK(!decoder.push(bad).has_value());

  const auto later = decoder.push(good);
  REQUIRE(!later.has_value());
  CHECK(later.error().offset() == 1U);
  const auto end = decoder.finish();
  REQUIRE(!end.has_value());
  CHECK(end.error().code() == lib::ErrorCode::invalid_utf8);
  CHECK(end.error().offset() == 1U);

  CHECK(decoder.push(good).value() == std::vector<char32_t>{0x42});
  CHECK(decoder.finish().has_value());
}
