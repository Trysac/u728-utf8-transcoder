#include "trysac/utf8_transcoder/convert.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>

#include "transcode.hpp"
#include "trysac/utf8_transcoder/encoding_error.hpp"
#include "trysac/utf8_transcoder/on_error.hpp"
#include "trysac/utf8_transcoder/result.hpp"

namespace trysac::utf8_transcoder {

namespace {

void append(std::u32string& out, char32_t code_point) { out.push_back(code_point); }

void append(std::u16string& out, char32_t code_point) {
  const auto put = [&out](char16_t unit) { out.push_back(unit); };
  detail::encode_utf16(code_point, put);
}

void append(std::string& out, char32_t code_point) {
  const auto value = static_cast<std::uint32_t>(code_point);
  const auto put = [&out](std::uint32_t byte) { out.push_back(static_cast<char>(byte)); };
  const auto put_continuation = [&put, value](std::uint32_t shift) { put(0x80U | ((value >> shift) & 0x3FU)); };
  if (value < 0x80U) {
    put(value);
  } else if (value < 0x800U) {
    put(0xC0U | (value >> 6U));
    put_continuation(0U);
  } else if (value < 0x10000U) {
    put(0xE0U | (value >> 12U));
    put_continuation(6U);
    put_continuation(0U);
  } else {
    put(0xF0U | (value >> 18U));
    put_continuation(12U);
    put_continuation(6U);
    put_continuation(0U);
  }
}

std::optional<EncodingError> decode(std::string_view input, OnError policy, const auto& sink) {
  return detail::decode_utf8(std::as_bytes(std::span<const char>(input)), policy, sink);
}

std::optional<EncodingError> decode(std::u16string_view input, OnError policy, const auto& sink) {
  return detail::decode_utf16(input, policy, sink);
}

std::optional<EncodingError> decode(std::u32string_view input, OnError policy, const auto& sink) {
  return detail::decode_utf32(input, policy, sink);
}

template <typename Out, typename In>
Result<Out, EncodingError> convert(In input, OnError policy) {
  Out out;
  out.reserve(input.size());
  const auto sink = [&out](char32_t code_point) { append(out, code_point); };
  auto error = decode(input, policy, sink);
  if (error.has_value()) {
    return Result<Out, EncodingError>(*std::move(error));
  }
  return Result<Out, EncodingError>(std::move(out));
}

}  // namespace

Result<std::u16string, EncodingError> utf8_to_utf16(std::string_view input, OnError policy) {
  return convert<std::u16string>(input, policy);
}

Result<std::u32string, EncodingError> utf8_to_utf32(std::string_view input, OnError policy) {
  return convert<std::u32string>(input, policy);
}

Result<std::string, EncodingError> utf16_to_utf8(std::u16string_view input, OnError policy) {
  return convert<std::string>(input, policy);
}

Result<std::u32string, EncodingError> utf16_to_utf32(std::u16string_view input, OnError policy) {
  return convert<std::u32string>(input, policy);
}

Result<std::string, EncodingError> utf32_to_utf8(std::u32string_view input, OnError policy) {
  return convert<std::string>(input, policy);
}

Result<std::u16string, EncodingError> utf32_to_utf16(std::u32string_view input, OnError policy) {
  return convert<std::u16string>(input, policy);
}

}  // namespace trysac::utf8_transcoder
