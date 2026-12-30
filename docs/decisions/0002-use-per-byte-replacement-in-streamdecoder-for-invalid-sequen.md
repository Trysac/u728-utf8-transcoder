# Use per-byte replacement in StreamDecoder for invalid sequences

Status: accepted (generated, pending human review)

## Context

The Unicode standard recommends replacing maximal subparts of ill-formed subsequences with a single U+FFFD. However, the acceptance criteria explicitly require that the input bytes F0 80 80 41 produce three U+FFFD characters followed by A, which implies per-byte replacement rather than maximal subpart replacement.

## Decision

Implement the StreamDecoder's Replace mode to output one U+FFFD for each byte of an invalid sequence, consuming the lead byte and any following continuation bytes. This satisfies the acceptance test, though it deviates from the Unicode recommendation.

## Consequences

The library will not follow the Unicode maximal subpart recommendation, which may affect interoperability with tools that do. However, it meets the specification exactly. Documentation notes this deviation.
