// SPDX-License-Identifier: MIT

/// @file
/// @brief Byte order mark (BOM) detection.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace trysac::utf8_transcoder {

/// @brief Encodings that have a BOM.
enum class Encoding : std::uint8_t {
  /// UTF-8 (BOM EF BB BF).
  UTF8,
  /// UTF-16 little endian (BOM FF FE).
  UTF16LE,
  /// UTF-16 big endian (BOM FE FF).
  UTF16BE,
  /// UTF-32 little endian (BOM FF FE 00 00).
  UTF32LE,
  /// UTF-32 big endian (BOM 00 00 FE FF).
  UTF32BE,
};

/// @brief Detects the encoding from a byte order mark at the beginning of the bytes.
/// @param bytes the input bytes (at least the first few bytes).
/// @return The encoding if a BOM is found, otherwise std::nullopt.
[[nodiscard]] std::optional<Encoding> detect_bom(std::span<const std::byte> bytes) noexcept;

}  // namespace trysac::utf8_transcoder
