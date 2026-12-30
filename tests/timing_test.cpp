#include <catch2/catch_test_macros.hpp>
#include <chrono>
#include <cstddef>
#include <iostream>
#include <string>
#include <string_view>

#include "reference_decode.hpp"
#include "trysac/utf8_transcoder/convert.hpp"

namespace lib = trysac::utf8_transcoder;

namespace {

std::string repeat(std::string_view part, std::size_t times) {
  std::string out;
  for (std::size_t i = 0; i < times; ++i) {
    out += part;
  }
  return out;
}

double milliseconds_since(std::chrono::steady_clock::time_point start) {
  return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
}

// Decodes the text with the library and with the reference decoder and prints both times. It asserts no time.
void print_timing_comparison(std::string_view name, const std::string& text) {
  const auto library_start = std::chrono::steady_clock::now();
  const auto decoded = lib::utf8_to_utf32(text);
  const double library_ms = milliseconds_since(library_start);

  const auto reference_start = std::chrono::steady_clock::now();
  const ReferenceText expected = reference_decode(text);
  const double reference_ms = milliseconds_since(reference_start);

  std::cout << name << ": " << text.size() << " bytes, library " << library_ms << " ms, reference_decode "
            << reference_ms << " ms\n";
  REQUIRE(decoded.has_value());
  CHECK(decoded.value() == expected.text);
}

}  // namespace

TEST_CASE("timing comparison with the reference decoder", "[timing]") {
  print_timing_comparison("ASCII text", repeat("The quick brown fox jumps over the lazy dog. ", 20000));
  print_timing_comparison("mixed text", repeat("caf\xC3\xA9 \xE2\x82\xAC \xF0\x9F\x98\x80 ", 50000));
}
