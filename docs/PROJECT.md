# Project Record

## Objective

The library addresses invalid Unicode sequences that pass a first check and then become security errors later, and the variation between libraries in how those sequences are replaced. It validates UTF-8 with exact error offsets and kinds, transcodes among UTF-8, UTF-16, and UTF-32, and provides a streaming decoder with strict and Unicode-maximal-subpart replacement behavior.

## Scope

- UTF-8 validation reporting the first error offset and kind: `overlong`, `surrogate`, `too_large`, `truncated`, `unexpected_byte`.
- Conversion in all six directions between UTF-8, UTF-16, and UTF-32.
- Streaming UTF-8 to code point decoding with `OnError::Strict` and `OnError::Replace`.
- Byte order mark detection for UTF-8, UTF-16LE/BE, and UTF-32LE/BE.
- Buffer-oriented helpers `utf16_length_from_utf8` and `convert_into`, the latter reporting `buffer_too_small` without writing beyond the buffer.
- C++20, standard library only; public open-source under the MIT licence.

## Out of scope

- Unicode normalization, case mapping, and letter case conversion.
- Encodings other than UTF-8, UTF-16, and UTF-32.
- SIMD implementations.
- Network access or remote services in the tests.
- Publishing the package to a registry (metadata and dry run may be prepared, but no upload).
