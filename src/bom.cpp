#include "trysac/utf8_transcoder/bom.hpp"

#include <cstddef>
#include <optional>
#include <span>

namespace trysac::utf8_transcoder {

std::optional<Encoding> detect_bom(std::span<const std::byte> bytes) noexcept {
  // Copy up to the first four bytes into plain variables.
  unsigned b0 = 0;
  unsigned b1 = 0;
  unsigned b2 = 0;
  unsigned b3 = 0;
  std::size_t n = 0;
  for (const std::byte b : bytes) {
    if (n >= 4) {
      break;
    }
    const auto v = std::to_integer<unsigned>(b);
    if (n == 0) {
      b0 = v;
    } else if (n == 1) {
      b1 = v;
    } else if (n == 2) {
      b2 = v;
    } else {
      b3 = v;
    }
    ++n;
  }

  // Check for UTF-32 first because some UTF-16 BOMs are prefixes.
  if (n >= 4 && b0 == 0xFF && b1 == 0xFE && b2 == 0x00 && b3 == 0x00) {
    // UTF-32LE: FF FE 00 00
    return Encoding::UTF32LE;
  }
  if (n >= 4 && b0 == 0x00 && b1 == 0x00 && b2 == 0xFE && b3 == 0xFF) {
    // UTF-32BE: 00 00 FE FF
    return Encoding::UTF32BE;
  }
  if (n >= 3 && b0 == 0xEF && b1 == 0xBB && b2 == 0xBF) {
    // UTF-8: EF BB BF
    return Encoding::UTF8;
  }
  if (n >= 2 && b0 == 0xFF && b1 == 0xFE) {
    // UTF-16LE: FF FE (but not FF FE 00 00 which is UTF-32LE, already checked)
    return Encoding::UTF16LE;
  }
  if (n >= 2 && b0 == 0xFE && b1 == 0xFF) {
    // UTF-16BE: FE FF
    return Encoding::UTF16BE;
  }
  return std::nullopt;
}

}  // namespace trysac::utf8_transcoder
