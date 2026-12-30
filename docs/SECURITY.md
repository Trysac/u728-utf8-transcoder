# Security

The library is intended for processing untrusted byte sequences. It validates input before transcoding, reports errors through `Result<T, EncodingError>` or `std::optional`, and does not write beyond caller-provided buffers.

## Threat model

### Defended

- Malformed UTF-8: `validate_utf8` detects overlong, surrogate, too-large, truncated, and unexpected-byte sequences, reporting offset and kind. In strict mode, the default, the conversion functions reject malformed UTF-8 with `ErrorCode::invalid_utf8`; `StreamDecoder` in `OnError::Strict` does the same during `push` and reports an incomplete trailing sequence from `finish` as `ErrorCode::incomplete_stream`.
- Malformed UTF-16: lone high surrogates, lone low surrogates, and invalid low surrogates are rejected in strict mode with `ErrorCode::invalid_utf16`.
- Malformed UTF-32: code points above U+10FFFF and surrogate code points are rejected in strict mode with `ErrorCode::invalid_utf32`.
- Buffer overruns in `convert_into`: the UTF-16 length is computed and checked before anything is written. If the span is too small, `ErrorCode::buffer_too_small` is returned and no output element is written.
- BOM detection with short inputs: `detect_bom` inspects at most four bytes and returns `std::nullopt` when no BOM matches.
- Stream chunk boundaries: `StreamDecoder` keeps an incomplete sequence, at most three bytes, across `push` calls. Cutting the input at another place does not change the result, so a chunk boundary cannot hide an invalid sequence.
- Replace mode: ill-formed UTF-8 is not dropped silently; each Unicode maximal subpart is replaced by one U+FFFD, including a trailing incomplete sequence flushed by `finish`.
- Error messages: `EncodingError::what()` returns the supplied message or a fixed default derived from `ErrorCode`; library messages name the kind of error and its offset, not the input bytes.
- The library performs no logging, storage or transmission of its input.
- No global state is used by the library; each `StreamDecoder` owns its buffer and policy.

### Not defended

- Memory exhaustion: conversion and streaming functions allocate output proportional to the input. There is no configurable input or output size limit.
- Other encodings, normalization, case mapping, or locale handling: the library does not process them.
- Lossy replacement: `OnError::Replace` intentionally discards malformed sequences and emits U+FFFD; callers that need exact acceptance must use `OnError::Strict`.
- Constant-time behavior and side-channel resistance are not provided.
- Thread safety for concurrent access to the same `StreamDecoder` object is not provided; separate objects do not share state.
