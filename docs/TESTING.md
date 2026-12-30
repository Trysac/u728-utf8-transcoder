# Testing

The test suite uses Catch2 and lives in `tests/`. Build and run it with:

```bash
cmake -S . -B build -G Ninja -DCMAKE_TOOLCHAIN_FILE=$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake
cmake --build build
ctest --test-dir build
```

The tests use no network and no remote service.

## Test files

- `tests/validate_test.cpp`: valid UTF-8 sequences and the first error offset and `Utf8ErrorKind` for overlong (`C0 80`, `E0 80 80`, `F0 80 80 80`), surrogate (`ED A0 80`), too large (`F4 90 80 80`), truncated (`E2 82`), unexpected byte (`80`, `F5 80 80 80`), and missing continuation bytes.
- `tests/convert_test.cpp`: all six conversion directions for basic text, UTF-8 to UTF-16 for U+20AC, `Result` usage, and errors for invalid UTF-8, lone or invalid UTF-16 surrogates, UTF-32 surrogates and code points above U+10FFFF, replace mode for the three encodings, and the offset and kind of each error.
- `tests/stream_decoder_test.cpp`: every pair of cuts of a valid and of a broken text in both modes, errors reported as soon as the breaking byte arrives, a strict error kept until `finish`, strict errors for incomplete, overlong, surrogate, too-large, and unexpected bytes, replace mode for each error kind using Unicode maximal subparts, and flushing an incomplete sequence from `finish`.
- `tests/bom_test.cpp`: BOM detection for UTF-8, UTF-16LE/BE, and UTF-32LE/BE, `FF FE 00 00` as UTF-32LE, no BOM, and ignoring bytes after the BOM.
- `tests/buffer_test.cpp`: `utf16_length_from_utf8` exact lengths, `convert_into` writing and returning the size, `buffer_too_small` with no write, and invalid UTF-8 propagation in both helpers.
- `tests/encoding_error_test.cpp`: default messages for each `ErrorCode`, custom messages, and `code()`.
- `tests/property_test.cpp`: `validate_utf8`, the UTF-8 conversions and `StreamDecoder` compared with a reference decoder for 100,000 random inputs and mutations of valid text over ten fixed seeds, and every code point from 0 to 0x10FFFF excluding surrogates roundtripping through each pair of encodings.
- `tests/reference_decode.hpp`: the reference decoder, a slow one written from table 3-7 of the Unicode Standard. It shares no code with the library.
- `tests/timing_test.cpp`: prints the time of `utf8_to_utf32` and of the reference decoder for an ASCII text and a mixed text. It checks the decoded text and asserts no time.
- `tests/readme_example_test.cpp`: runs the README example and checks what it prints.
