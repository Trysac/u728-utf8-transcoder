// SPDX-License-Identifier: MIT

/// @file
/// @brief Internal: decoders that pass each code point to a sink, and the encoders used as sinks.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>

#include "trysac/utf8_transcoder/encoding_error.hpp"
#include "trysac/utf8_transcoder/on_error.hpp"
#include "utf8_step.hpp"

namespace trysac::utf8_transcoder::detail {

/// @brief Tells whether a code unit or value is a surrogate.
/// @param value the value.
/// @return true for U+D800 to U+DFFF.
[[nodiscard]] constexpr bool is_surrogate(std::uint32_t value) noexcept { return value >= 0xD800U && value <= 0xDFFFU; }

/// @brief Decodes UTF-8 bytes into a sink.
/// @param bytes the input.
/// @param policy what to do with ill-formed input.
/// @param sink callable that receives each code point.
/// @return the first error in strict mode, or std::nullopt.
template <typename Sink>
std::optional<EncodingError> decode_utf8(std::span<const std::byte> bytes, OnError policy, const Sink& sink) {
  std::size_t position = 0;
  while (position < bytes.size()) {
    const auto rest = bytes.subspan(position);
    const std::size_t ascii = ascii_prefix_length(rest);
    for (const std::byte unit : rest.first(ascii)) {
      sink(static_cast<char32_t>(std::to_integer<std::uint32_t>(unit)));
    }
    position += ascii;
    if (position == bytes.size()) {
      break;
    }
    const Step step = decode_step(bytes.subspan(position));
    if (step.status == StepStatus::complete) {
      sink(step.code_point);
    } else if (policy == OnError::Strict) {
      return step_error(ErrorCode::invalid_utf8, step, position);
    } else {
      sink(replacement_character);
    }
    position += step.length;
  }
  return std::nullopt;
}

/// @brief Decodes UTF-16 code units into a sink.
/// @param input the input.
/// @param policy what to do with a lone surrogate.
/// @param sink callable that receives each code point.
/// @return the first error in strict mode, or std::nullopt.
template <typename Sink>
std::optional<EncodingError> decode_utf16(std::u16string_view input, OnError policy, const Sink& sink) {
  std::size_t position = 0;
  while (position < input.size()) {
    const auto unit = static_cast<std::uint32_t>(input.at(position));
    const std::uint32_t next = position + 1 < input.size() ? static_cast<std::uint32_t>(input.at(position + 1)) : 0U;
    if (!is_surrogate(unit)) {
      sink(static_cast<char32_t>(unit));
    } else if (unit < 0xDC00U && next >= 0xDC00U && next <= 0xDFFFU) {
      sink(static_cast<char32_t>(0x10000U + ((unit - 0xD800U) << 10U) + (next - 0xDC00U)));
      ++position;
    } else if (policy == OnError::Strict) {
      return EncodingError(ErrorCode::invalid_utf16, "lone surrogate at unit " + std::to_string(position), position);
    } else {
      sink(replacement_character);
    }
    ++position;
  }
  return std::nullopt;
}

/// @brief Decodes UTF-32 code units into a sink.
/// @param input the input.
/// @param policy what to do with a value that is not a Unicode scalar value.
/// @param sink callable that receives each code point.
/// @return the first error in strict mode, or std::nullopt.
template <typename Sink>
std::optional<EncodingError> decode_utf32(std::u32string_view input, OnError policy, const Sink& sink) {
  std::size_t position = 0;
  for (const char32_t unit : input) {
    const auto value = static_cast<std::uint32_t>(unit);
    if (value <= 0x10FFFFU && !is_surrogate(value)) {
      sink(unit);
    } else if (policy == OnError::Strict) {
      return EncodingError(ErrorCode::invalid_utf32,
                           "value is not a Unicode scalar value at unit " + std::to_string(position), position);
    } else {
      sink(replacement_character);
    }
    ++position;
  }
  return std::nullopt;
}

/// @brief Encodes one code point as UTF-16 and passes each code unit to a callable.
/// @param code_point a Unicode scalar value.
/// @param put callable that receives each code unit.
template <typename Put>
void encode_utf16(char32_t code_point, const Put& put) {
  const auto value = static_cast<std::uint32_t>(code_point);
  if (value < 0x10000U) {
    put(static_cast<char16_t>(value));
    return;
  }
  put(static_cast<char16_t>(0xD7C0U + (value >> 10U)));
  put(static_cast<char16_t>(0xDC00U + (value & 0x3FFU)));
}

}  // namespace trysac::utf8_transcoder::detail
