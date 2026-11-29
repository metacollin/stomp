// Text helpers for the engine's UTF-16 strings (str.hpp).
#include "str.hpp"

#include <stomp/stomp.hpp>

#include <algorithm>
#include <cstddef>

namespace stomp::str {

bool is_space(char16_t c) {
  switch (c) {
    case 0x09: case 0x0A: case 0x0B: case 0x0C: case 0x0D: case 0x20: case 0xA0:
    case 0x1680: case 0x2028: case 0x2029: case 0x202F: case 0x205F: case 0x3000: case 0xFEFF:
      return true;
    default:
      return c >= 0x2000 && c <= 0x200A;
  }
}

std::u16string trim(std::u16string_view s) {
  std::size_t a = 0, b = s.size();
  while (a < b && is_space(s[a])) ++a;
  while (b > a && is_space(s[b - 1])) --b;
  return std::u16string(s.substr(a, b - a));
}

namespace {

struct CaseMap {
  char32_t cp;
  unsigned char len;
  char16_t out[3];
};
struct Range {
  char32_t lo, hi;
};
#include "unicase_data.inc"

template <std::size_t N>
const CaseMap* find_map(const CaseMap (&t)[N], char32_t cp) {
  const auto it = std::lower_bound(std::begin(t), std::end(t), cp, [](const CaseMap& m, char32_t c) { return m.cp < c; });
  return it != std::end(t) && it->cp == cp ? it : nullptr;
}

template <std::size_t N>
bool in_ranges(const Range (&t)[N], char32_t cp) {
  const auto it = std::upper_bound(std::begin(t), std::end(t), cp, [](char32_t c, const Range& r) { return c < r.lo; });
  return it != std::begin(t) && std::prev(it)->hi >= cp;
}

// Code points of a UTF-16 string, unpaired surrogates as themselves
char32_t at(std::u16string_view s, std::size_t i, std::size_t& next) {
  const char16_t c = s[i];
  if (c >= 0xD800 && c <= 0xDBFF && i + 1 < s.size() && s[i + 1] >= 0xDC00 && s[i + 1] <= 0xDFFF) {
    next = i + 2;
    return 0x10000 + ((static_cast<char32_t>(c) - 0xD800) << 10) + (s[i + 1] - 0xDC00);
  }
  next = i + 1;
  return c;
}
char32_t before(std::u16string_view s, std::size_t i, std::size_t& prev) {   // the code point ending at i
  const char16_t c = s[i - 1];
  if (c >= 0xDC00 && c <= 0xDFFF && i >= 2 && s[i - 2] >= 0xD800 && s[i - 2] <= 0xDBFF) {
    prev = i - 2;
    return 0x10000 + ((static_cast<char32_t>(s[i - 2]) - 0xD800) << 10) + (c - 0xDC00);
  }
  prev = i - 1;
  return c;
}

// Unicode's Final_Sigma: a capital sigma lowercases to ς after a cased letter and not
// before one, ignoring case-ignorable characters in between.
bool final_sigma(std::u16string_view s, std::size_t start, std::size_t end) {
  bool cased_before = false;
  for (std::size_t i = start; i > 0;) {
    std::size_t p;
    const char32_t cp = before(s, i, p);
    i = p;
    if (in_ranges(kCaseIgnorable, cp)) continue;
    cased_before = in_ranges(kCased, cp);
    break;
  }
  if (!cased_before) return false;
  for (std::size_t i = end; i < s.size();) {
    std::size_t n;
    const char32_t cp = at(s, i, n);
    i = n;
    if (in_ranges(kCaseIgnorable, cp)) continue;
    return !in_ranges(kCased, cp);
  }
  return true;
}

template <std::size_t N>
std::u16string map_case(std::u16string_view s, const CaseMap (&t)[N], bool lower) {
  std::u16string out;
  out.reserve(s.size());
  for (std::size_t i = 0; i < s.size();) {
    std::size_t n;
    const char32_t cp = at(s, i, n);
    if (cp < 0x80) {
      char16_t c = static_cast<char16_t>(cp);
      if (lower && c >= u'A' && c <= u'Z') c = static_cast<char16_t>(c + 32);
      if (!lower && c >= u'a' && c <= u'z') c = static_cast<char16_t>(c - 32);
      out.push_back(c);
    } else if (lower && cp == 0x3A3) {
      out.push_back(final_sigma(s, i, n) ? u'ς' : u'σ');
    } else if (const CaseMap* m = find_map(t, cp)) {
      out.append(m->out, m->len);
    } else {
      out.append(s.substr(i, n - i));
    }
    i = n;
  }
  return out;
}

}  // namespace

std::u16string to_lower(std::u16string_view s) { return map_case(s, kLower, true); }
std::u16string to_upper(std::u16string_view s) { return map_case(s, kUpper, false); }

std::u16string u16(std::string_view ascii) { return std::u16string(ascii.begin(), ascii.end()); }
std::string narrow(std::u16string_view s) { return stomp::to_utf8(s); }

}  // namespace stomp::str
