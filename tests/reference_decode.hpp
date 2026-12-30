// SPDX-License-Identifier: MIT
// A slow and simple UTF-8 decoder, written from table 3-7 of the Unicode Standard, to compare the library with.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

struct ReferenceText {
  std::u32string text;      // One U+FFFD for each maximal subpart of an ill-formed sequence.
  bool well_formed = true;  // False when any U+FFFD was written for ill-formed input.
};

struct ReferenceRow {
  std::uint32_t lead_min;
  std::uint32_t lead_max;
  std::uint32_t second_min;
  std::uint32_t second_max;
  std::size_t length;
};

inline constexpr std::array<ReferenceRow, 9> reference_rows = {
    {
        {.lead_min = 0x00, .lead_max = 0x7F, .second_min = 0x00, .second_max = 0x00, .length = 1},
        {.lead_min = 0xC2, .lead_max = 0xDF, .second_min = 0x80, .second_max = 0xBF, .length = 2},
        {.lead_min = 0xE0, .lead_max = 0xE0, .second_min = 0xA0, .second_max = 0xBF, .length = 3},
        {.lead_min = 0xE1, .lead_max = 0xEC, .second_min = 0x80, .second_max = 0xBF, .length = 3},
        {.lead_min = 0xED, .lead_max = 0xED, .second_min = 0x80, .second_max = 0x9F, .length = 3},
        {.lead_min = 0xEE, .lead_max = 0xEF, .second_min = 0x80, .second_max = 0xBF, .length = 3},
        {.lead_min = 0xF0, .lead_max = 0xF0, .second_min = 0x90, .second_max = 0xBF, .length = 4},
        {.lead_min = 0xF1, .lead_max = 0xF3, .second_min = 0x80, .second_max = 0xBF, .length = 4},
        {.lead_min = 0xF4, .lead_max = 0xF4, .second_min = 0x80, .second_max = 0x8F, .length = 4},
    },
};

inline std::uint32_t reference_byte(std::string_view input, std::size_t at) {
  return static_cast<std::uint32_t>(static_cast<unsigned char>(input.at(at)));
}

// Returns the row for a lead byte, or a null pointer when no row accepts it.
inline const ReferenceRow* reference_row(std::uint32_t lead) {
  for (const ReferenceRow& row : reference_rows) {
    if (lead >= row.lead_min && lead <= row.lead_max) {
      return &row;
    }
  }
  return nullptr;
}

inline ReferenceText reference_decode(std::string_view input) {
  ReferenceText out;
  std::size_t at = 0;
  while (at < input.size()) {
    const std::uint32_t lead = reference_byte(input, at);
    const ReferenceRow* const row = reference_row(lead);
    std::size_t matched = 1;
    bool complete = false;
    if (row != nullptr) {
      while (matched < row->length && at + matched < input.size()) {
        const std::uint32_t next = reference_byte(input, at + matched);
        const std::uint32_t low = matched == 1 ? row->second_min : 0x80U;
        const std::uint32_t high = matched == 1 ? row->second_max : 0xBFU;
        if (next < low || next > high) {
          break;
        }
        ++matched;
      }
      complete = matched == row->length;
    }
    if (complete) {
      constexpr std::array<std::uint32_t, 4> lead_base = {0x00U, 0xC0U, 0xE0U, 0xF0U};
      std::uint32_t value = lead - lead_base.at(matched - 1);
      for (std::size_t i = 1; i < matched; ++i) {
        value = (value * 64U) + (reference_byte(input, at + i) - 0x80U);
      }
      out.text.push_back(static_cast<char32_t>(value));
    } else {
      out.text.push_back(U'\uFFFD');
      out.well_formed = false;
    }
    at += matched;
  }
  return out;
}
