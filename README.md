# utf8-transcoder

A C++20 library for validating and transcoding between UTF-8, UTF-16, and UTF-32. It reports the exact offset and kind of the first invalid UTF-8 sequence, offers strict and replace modes for conversions and streaming, detects byte order marks, and provides buffer-oriented conversion helpers. The library has headers and compiled sources and depends only on the C++20 standard library.

## Features

- `validate_utf8` returns the offset and `Utf8ErrorKind` (`overlong`, `surrogate`, `too_large`, `truncated`, `unexpected_byte`) of the first invalid UTF-8 sequence.
- Six conversion functions between UTF-8, UTF-16, and UTF-32, each returning `Result<T, EncodingError>` and taking an `OnError` policy.
- `StreamDecoder` for input that arrives in chunks of any size. In `OnError::Replace` mode, conversions and streams emit one U+FFFD per Unicode maximal subpart of an ill-formed sequence.
- `detect_bom` for UTF-8, UTF-16LE/BE, and UTF-32LE/BE.
- Buffer helpers `utf16_length_from_utf8` and `convert_into`; neither allocates when it succeeds, and `convert_into` checks the output size before writing.
- `EncodingError` with `ErrorCode` values `invalid_utf8`, `invalid_utf16`, `invalid_utf32`, `buffer_too_small`, and `incomplete_stream`.
- Catch2 test suite, including a round trip of every code point and 100,000 random inputs compared with a second decoder.

## Public API

Headers are under `include/trysac/utf8_transcoder/`, namespace `trysac::utf8_transcoder`.

- `Result<T, E>`: a C++20 `std::expected`-like type used by all fallible functions.
- `EncodingError`: derives from `std::runtime_error`; `code()` returns an `ErrorCode`; `offset()` returns the position of the error in code units of the input; `what()` returns the supplied message or a default derived from the code.
- `validate_utf8(std::span<const std::byte>) noexcept -> std::optional<Utf8ValidationError>`: reports `offset` and `kind` of the first error; returns `std::nullopt` for valid input.
- `utf8_to_utf16`, `utf8_to_utf32`, `utf16_to_utf8`, `utf16_to_utf32`, `utf32_to_utf8`, `utf32_to_utf16`: take the input and an `OnError` policy (default `OnError::Strict`) and return `Result<..., EncodingError>`. In strict mode, invalid UTF-8 yields `invalid_utf8`; lone or invalid UTF-16 surrogates yield `invalid_utf16`; UTF-32 code points above U+10FFFF or surrogates yield `invalid_utf32`. In replace mode they never return an error: each UTF-8 maximal subpart, lone UTF-16 surrogate or invalid UTF-32 value becomes one U+FFFD.
- `StreamDecoder(OnError)`: `push(std::span<const std::byte>)` and `finish()` return `Result<std::vector<char32_t>, EncodingError>`. Strict mode reports an invalid sequence from `push` as soon as the byte that breaks it arrives, with the offset from the start of the stream. The error stays until `finish`, which returns it again. A stream that ends inside a sequence gives `incomplete_stream`. Replace mode never returns an error; an incomplete last sequence becomes one U+FFFD in `finish`. `finish` resets the decoder for a new stream.
- `detect_bom(std::span<const std::byte>) noexcept -> std::optional<Encoding>`: checks at most the first four bytes; `FF FE 00 00` is `Encoding::UTF32LE`, not UTF-16LE.
- `utf16_length_from_utf8(std::string_view) -> Result<std::size_t, EncodingError>`: returns the exact UTF-16 code unit count or an encoding error.
- `convert_into(std::span<const std::byte>, std::span<char16_t>) -> Result<std::size_t, EncodingError>`: converts UTF-8 bytes into the provided UTF-16 buffer. If the buffer is too small, returns `buffer_too_small` and writes nothing.

Limits: the library handles only UTF-8, UTF-16, and UTF-32. It does not perform normalization, case mapping, or other encodings, and it has no SIMD path. `validate_utf8` and `detect_bom` are `noexcept`; conversion and streaming functions allocate output proportional to the input.

## Installation

The package is not yet published, so build from the repository. Prerequisites are a C++20 compiler, CMake, Ninja, and vcpkg (for the Catch2 test dependency).

```bash
git clone https://github.com/Trysac/u728-utf8-transcoder.git
cd u728-utf8-transcoder
cmake -S . -B build -G Ninja -DCMAKE_TOOLCHAIN_FILE=$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake
cmake --build build
ctest --test-dir build
```

## Usage

```cpp
#include <iostream>
#include <span>
#include <string_view>

#include <trysac/utf8_transcoder/convert.hpp>
#include <trysac/utf8_transcoder/stream_decoder.hpp>

int main() {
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
```

It prints:

```text
1 UTF-16 unit
overlong sequence at byte 0
4 code points
```

`tests/readme_example_test.cpp` runs the body of this example and checks that output.

## How to verify

Run the build and tests:

```bash
cmake -S . -B build -G Ninja -DCMAKE_TOOLCHAIN_FILE=$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake
cmake --build build
ctest --test-dir build
```

The repository check script is run with:

```bash
cmake -P scripts/check.cmake
```

The tests use no network or remote service. An external UTF-8 conformance suite was not run: the results are compared with the reference decoder in `tests/reference_decode.hpp`.

## Documentation

- Architecture: [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)
- Security: [docs/SECURITY.md](docs/SECURITY.md)
- Testing: [docs/TESTING.md](docs/TESTING.md)

## License

MIT
