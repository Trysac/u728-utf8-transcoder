#include "trysac/utf8_transcoder/validate.hpp"

#include <cstddef>
#include <optional>
#include <span>

#include "utf8_step.hpp"

namespace trysac::utf8_transcoder {

std::optional<Utf8ValidationError> validate_utf8(std::span<const std::byte> bytes) noexcept {
  std::size_t position = detail::ascii_prefix_length(bytes);
  while (position < bytes.size()) {
    const detail::Step step = detail::decode_step(bytes.subspan(position));
    if (step.status != detail::StepStatus::complete) {
      return Utf8ValidationError{.offset = position + step.error_offset, .kind = step.kind};
    }
    position += step.length;
    position += detail::ascii_prefix_length(bytes.subspan(position));
  }
  return std::nullopt;
}

}  // namespace trysac::utf8_transcoder
