#include "trysac/utf8_transcoder/buffer.hpp"

#include <cstddef>
#include <optional>
#include <span>
#include <string_view>
#include <utility>

#include "transcode.hpp"
#include "trysac/utf8_transcoder/encoding_error.hpp"
#include "trysac/utf8_transcoder/on_error.hpp"
#include "trysac/utf8_transcoder/result.hpp"

namespace trysac::utf8_transcoder {

namespace {

/// Decodes strict UTF-8 and passes each UTF-16 code unit to `put`.
std::optional<EncodingError> for_each_utf16_unit(std::span<const std::byte> input, const auto& put) {
  const auto sink = [&put](char32_t code_point) { detail::encode_utf16(code_point, put); };
  return detail::decode_utf8(input, OnError::Strict, sink);
}

Result<std::size_t, EncodingError> utf16_length(std::span<const std::byte> input) {
  std::size_t length = 0;
  auto error = for_each_utf16_unit(input, [&length](char16_t /*unit*/) { ++length; });
  if (error.has_value()) {
    return Result<std::size_t, EncodingError>(*std::move(error));
  }
  return Result<std::size_t, EncodingError>(length);
}

}  // namespace

Result<std::size_t, EncodingError> utf16_length_from_utf8(std::string_view input) {
  return utf16_length(std::as_bytes(std::span<const char>(input)));
}

Result<std::size_t, EncodingError> convert_into(std::span<const std::byte> input, std::span<char16_t> output) {
  // The first pass validates and measures, so the second one writes only when the whole text fits.
  auto length = utf16_length(input);
  if (!length.has_value()) {
    return length;
  }
  if (length.value() > output.size()) {
    return Result<std::size_t, EncodingError>(EncodingError(ErrorCode::buffer_too_small));
  }
  auto next = output.begin();
  static_cast<void>(for_each_utf16_unit(input, [&next](char16_t unit) {
    *next = unit;
    ++next;
  }));
  return length;
}

}  // namespace trysac::utf8_transcoder
