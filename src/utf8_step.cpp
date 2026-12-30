#include "utf8_step.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <span>
#include <string>

#include "trysac/utf8_transcoder/encoding_error.hpp"
#include "trysac/utf8_transcoder/validate.hpp"

namespace trysac::utf8_transcoder::detail {

namespace {

constexpr std::uint32_t continuation_min = 0x80U;
constexpr std::uint32_t continuation_max = 0xBFU;

/// One row of table 3-7 of the Unicode Standard (well-formed UTF-8 byte sequences). A length of 0 marks a byte that
/// cannot start a sequence. `kind` is the error when the second byte is a continuation byte outside the range.
struct LeadRule {
  std::size_t length = 0;
  std::uint32_t second_min = continuation_min;
  std::uint32_t second_max = continuation_max;
  Utf8ErrorKind kind = Utf8ErrorKind::unexpected_byte;
};

LeadRule rule_for(std::uint32_t lead) noexcept {
  if (lead < 0x80U) {
    return {.length = 1};
  }
  if (lead < 0xC0U) {
    return {};
  }
  if (lead < 0xC2U) {
    return {.kind = Utf8ErrorKind::overlong};
  }
  if (lead < 0xE0U) {
    return {.length = 2};
  }
  if (lead == 0xE0U) {
    return {.length = 3, .second_min = 0xA0U, .kind = Utf8ErrorKind::overlong};
  }
  if (lead == 0xEDU) {
    return {.length = 3, .second_max = 0x9FU, .kind = Utf8ErrorKind::surrogate};
  }
  if (lead < 0xF0U) {
    return {.length = 3};
  }
  if (lead == 0xF0U) {
    return {.length = 4, .second_min = 0x90U, .kind = Utf8ErrorKind::overlong};
  }
  if (lead < 0xF4U) {
    return {.length = 4};
  }
  if (lead == 0xF4U) {
    return {.length = 4, .second_max = 0x8FU, .kind = Utf8ErrorKind::too_large};
  }
  return {};
}

const char* describe(Utf8ErrorKind kind) noexcept {
  switch (kind) {
    case Utf8ErrorKind::overlong:
      return "overlong sequence";
    case Utf8ErrorKind::surrogate:
      return "surrogate code point";
    case Utf8ErrorKind::too_large:
      return "code point above U+10FFFF";
    case Utf8ErrorKind::truncated:
      return "truncated sequence";
    case Utf8ErrorKind::unexpected_byte:
      return "unexpected byte";
  }
  return "unknown error";
}

}  // namespace

Step decode_step(std::span<const std::byte> bytes) noexcept {
  const auto lead = std::to_integer<std::uint32_t>(bytes.front());
  const LeadRule rule = rule_for(lead);
  if (rule.length == 0) {
    return {.status = StepStatus::invalid, .kind = rule.kind};
  }
  if (rule.length == 1) {
    return {.code_point = static_cast<char32_t>(lead)};
  }
  std::uint32_t value = lead & (0x7FU >> rule.length);
  std::uint32_t low = rule.second_min;
  std::uint32_t high = rule.second_max;
  std::size_t used = 1;
  for (const std::byte next : bytes.subspan(1, std::min(rule.length, bytes.size()) - 1)) {
    const auto unit = std::to_integer<std::uint32_t>(next);
    if (unit < low || unit > high) {
      if (unit >= continuation_min && unit <= continuation_max) {
        return {.status = StepStatus::invalid, .length = used, .kind = rule.kind};
      }
      return {.status = StepStatus::invalid, .length = used, .error_offset = used};
    }
    value = (value << 6U) | (unit & 0x3FU);
    low = continuation_min;
    high = continuation_max;
    ++used;
  }
  if (used < rule.length) {
    return {.status = StepStatus::incomplete, .length = used, .kind = Utf8ErrorKind::truncated};
  }
  return {.code_point = static_cast<char32_t>(value), .length = used};
}

std::size_t ascii_prefix_length(std::span<const std::byte> bytes) noexcept {
  constexpr std::uint64_t high_bits = 0x8080808080808080U;
  std::size_t count = 0;
  while (bytes.size() - count >= sizeof(std::uint64_t)) {
    std::uint64_t block = 0;
    std::memcpy(&block, bytes.subspan(count).data(), sizeof(block));
    if ((block & high_bits) != 0U) {
      break;
    }
    count += sizeof(block);
  }
  for (const std::byte next : bytes.subspan(count)) {
    if ((next & std::byte{0x80}) != std::byte{0}) {
      break;
    }
    ++count;
  }
  return count;
}

EncodingError step_error(ErrorCode code, const Step& step, std::size_t start) {
  const std::size_t offset = start + step.error_offset;
  return EncodingError(code, std::string(describe(step.kind)) + " at byte " + std::to_string(offset), offset);
}

}  // namespace trysac::utf8_transcoder::detail
