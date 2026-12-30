#include "trysac/utf8_transcoder/stream_decoder.hpp"

#include <cstddef>
#include <memory>
#include <optional>
#include <span>
#include <utility>
#include <vector>

#include "trysac/utf8_transcoder/encoding_error.hpp"
#include "trysac/utf8_transcoder/on_error.hpp"
#include "trysac/utf8_transcoder/result.hpp"
#include "utf8_step.hpp"

namespace trysac::utf8_transcoder {

namespace {
using CodePoints = Result<std::vector<char32_t>, EncodingError>;
}  // namespace

struct StreamDecoder::Impl {
  explicit Impl(OnError on_error) : policy(on_error) {}

  OnError policy;
  /// The start of a sequence that is well formed so far: at most three bytes between two calls.
  std::vector<std::byte> pending;
  /// Offset of the first pending byte from the start of the stream.
  std::size_t offset = 0;
  /// The strict error that ended the stream.
  std::optional<EncodingError> error;
};

StreamDecoder::StreamDecoder(OnError policy) : impl_(std::make_unique<Impl>(policy)) {}
StreamDecoder::~StreamDecoder() = default;
StreamDecoder::StreamDecoder(StreamDecoder&&) noexcept = default;
StreamDecoder& StreamDecoder::operator=(StreamDecoder&&) noexcept = default;

CodePoints StreamDecoder::push(std::span<const std::byte> bytes) {
  if (impl_->error.has_value()) {
    return CodePoints(*impl_->error);
  }
  std::vector<std::byte> input = std::exchange(impl_->pending, {});
  input.insert(input.end(), bytes.begin(), bytes.end());
  std::vector<char32_t> out;
  out.reserve(input.size());
  std::span<const std::byte> rest(input);
  while (!rest.empty()) {
    const detail::Step step = detail::decode_step(rest);
    if (step.status == detail::StepStatus::incomplete) {
      break;
    }
    if (step.status == detail::StepStatus::complete) {
      out.push_back(step.code_point);
    } else if (impl_->policy == OnError::Replace) {
      out.push_back(detail::replacement_character);
    } else {
      impl_->error = detail::step_error(ErrorCode::invalid_utf8, step, impl_->offset);
      return CodePoints(*impl_->error);
    }
    impl_->offset += step.length;
    rest = rest.subspan(step.length);
  }
  impl_->pending.assign(rest.begin(), rest.end());
  return CodePoints(std::move(out));
}

CodePoints StreamDecoder::finish() {
  const Impl ended = std::exchange(*impl_, Impl(impl_->policy));
  if (ended.error.has_value()) {
    return CodePoints(*ended.error);
  }
  std::vector<char32_t> out;
  if (!ended.pending.empty()) {
    if (ended.policy == OnError::Strict) {
      const detail::Step step = detail::decode_step(ended.pending);
      return CodePoints(detail::step_error(ErrorCode::incomplete_stream, step, ended.offset));
    }
    out.push_back(detail::replacement_character);
  }
  return CodePoints(std::move(out));
}

}  // namespace trysac::utf8_transcoder
