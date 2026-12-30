# Architecture

The library is organized as small modules under the namespace `trysac::utf8_transcoder`. Each public header is in `include/trysac/utf8_transcoder/` and its implementation is in `src/`.

## Modules

- **result**: `Result<T, E>`, a C++20 `std::expected`-like type with `has_value()`, `value()`, and `error()`.
- **encoding_error**: `EncodingError`, derived from `std::runtime_error`, with the offset of the error, and the `ErrorCode` enum: `invalid_utf8`, `invalid_utf16`, `invalid_utf32`, `buffer_too_small`, `incomplete_stream`.
- **on_error**: the `OnError` policy (`Strict` or `Replace`) shared by the conversions and the stream decoder.
- **utf8_step** (internal, `src/`): `decode_step` classifies one UTF-8 sequence as complete, invalid or incomplete. Every UTF-8 reader in the library uses it, so all of them find the same errors at the same offsets. `ascii_prefix_length` skips ASCII eight bytes at a time.
- **transcode** (internal, `src/`): templates that decode each encoding and hand every code point to a callback.
- **validate**: `validate_utf8(std::span<const std::byte>)` returns the offset and `Utf8ErrorKind` of the first invalid sequence.
- **convert**: the six conversion functions between UTF-8, UTF-16, and UTF-32. Each decodes to code points and encodes to the target encoding, and follows the `OnError` policy.
- **stream_decoder**: incremental UTF-8 to code point decoder. Replace mode emits one U+FFFD per Unicode maximal subpart of an ill-formed sequence.
- **bom**: `detect_bom` for UTF-8, UTF-16LE/BE, and UTF-32LE/BE; UTF-32 is checked before UTF-16 because `FF FE 00 00` is UTF-32LE.
- **buffer**: `utf16_length_from_utf8` and `convert_into`. Both read the input without allocating when they succeed. `convert_into` first measures the text, then writes it, and returns `buffer_too_small` without modifying the output if it is too small.

## Design decisions

- Byte-oriented inputs use `std::span<const std::byte>` or `std::string_view`; the code uses checked spans and iterators rather than unchecked pointer arithmetic.
- Fallible operations return `Result<T, EncodingError>`; `validate_utf8` and `detect_bom` are `noexcept` and return `std::optional`.
- `StreamDecoder` keeps only a sequence that is well formed so far, at most three bytes, between calls to `push`. An ill-formed sequence is reported or replaced as soon as it is visible, so the result does not depend on where the input is cut.
- No global state; all state is in the decoder object or local to the call.
- Dependencies: C++20 standard library only.
