#include <catch2/catch_test_macros.hpp>
#include <iostream>
#include <span>
#include <sstream>
#include <streambuf>
#include <string_view>

#include "trysac/utf8_transcoder/convert.hpp"
#include "trysac/utf8_transcoder/stream_decoder.hpp"

namespace {

// The body of main() in README.md. Keep both the same.
int readme_example() {
  namespace utf = trysac::utf8_transcoder;

  const auto euro = utf::utf8_to_utf16("\xE2\x82\xAC");
  if (!euro) {
    std::cerr << euro.error().what() << '\n';
    return 1;
  }
  std::cout << euro.value().size() << " UTF-16 unit\n";

  const std::string_view broken = "\xF0\x80\x80\x41";
  const auto strict = utf::utf8_to_utf32(broken);
  if (!strict) {
    std::cout << strict.error().what() << '\n';
  }

  utf::StreamDecoder decoder(utf::OnError::Replace);
  const auto text = decoder.push(std::as_bytes(std::span<const char>(broken)));
  std::cout << text.value().size() << " code points\n";
  return 0;
}

}  // namespace

TEST_CASE("the README example runs and prints what the README says", "[readme]") {
  std::stringbuf captured;
  std::streambuf* const original = std::cout.rdbuf(&captured);
  const int status = readme_example();
  std::cout.rdbuf(original);
  CHECK(status == 0);
  CHECK(captured.str() == "1 UTF-16 unit\noverlong sequence at byte 0\n4 code points\n");
}
