// How stomp computes and writes numbers (num.hpp).
#include "num.hpp"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <limits>
#include <system_error>
#include <vector>

#include <fast_float/fast_float.h>

#include "str.hpp"

namespace stomp::num {

std::string to_string(double x) {
  if (std::isnan(x)) return "NaN";
  if (x == 0) return "0";
  if (std::isinf(x)) return x < 0 ? "-Infinity" : "Infinity";
  char out[40];   // a sign, at most 21 digits and a point, or 17 digits and an exponent
  char* o = out;
  if (x < 0) *o++ = '-';
  const double a = std::fabs(x);
  if (a < 9007199254740992.0 && a == std::trunc(a)) {
    // an integer below 2^53 is written in full
    o = std::to_chars(o, out + sizeof out, static_cast<std::int64_t>(a)).ptr;
    return std::string(out, o);
  }
  // the shortest digits that round-trip, and where the point goes
  char sci[32];
  const char* end = std::to_chars(sci, sci + sizeof sci, a, std::chars_format::scientific).ptr;   // d.ddde+XX
  const char* e = std::find(static_cast<const char*>(sci), end, 'e');
  char digits[24];
  int k = 0;
  digits[k++] = sci[0];
  for (const char* p = sci + 2; p < e; ++p) digits[k++] = *p;
  int exp10 = 0;
  std::from_chars(e + (e[1] == '+' ? 2 : 1), end, exp10);
  const int n = exp10 + 1;
  const auto put = [&](const char* from, int count) { o = std::copy(from, from + count, o); };
  const auto zeros = [&](int count) { o = std::fill_n(o, count, '0'); };
  if (k <= n && n <= 21) {
    put(digits, k);
    zeros(n - k);
  } else if (0 < n && n <= 21) {
    put(digits, n);
    *o++ = '.';
    put(digits + n, k - n);
  } else if (-6 < n && n <= 0) {
    *o++ = '0';
    *o++ = '.';
    zeros(-n);
    put(digits, k);
  } else {
    const int ex = n - 1;
    *o++ = digits[0];
    if (k > 1) {
      *o++ = '.';
      put(digits + 1, k - 1);
    }
    *o++ = 'e';
    *o++ = ex >= 0 ? '+' : '-';
    o = std::to_chars(o, out + sizeof out, ex >= 0 ? ex : -ex).ptr;
  }
  return std::string(out, o);
}

std::u16string to_u16string(double x) { return str::u16(to_string(x)); }

std::string to_fixed(double x, int f) {
  if (std::isnan(x)) return "NaN";
  if (std::fabs(x) >= 1e21) return to_string(x);
  std::string sign;
  if (x < 0) sign = "-";
  x = std::fabs(x);   // -0 too: its digits have no sign
  // The exact decimal value (a double has at most 1074 digits after the point), then
  // round at f digits, ties going up.
  static thread_local std::vector<char> buf(1200);
  const auto r = std::to_chars(buf.data(), buf.data() + buf.size(), x, std::chars_format::fixed, 1100);
  const std::string_view exact(buf.data(), static_cast<std::size_t>(r.ptr - buf.data()));
  const auto dot = exact.find('.');
  std::string digits(exact.substr(0, dot));
  const std::string_view frac = exact.substr(dot + 1);
  digits.append(frac.substr(0, static_cast<std::size_t>(f)));
  if (frac[static_cast<std::size_t>(f)] >= '5') {
    int i = static_cast<int>(digits.size()) - 1;
    for (; i >= 0 && digits[static_cast<std::size_t>(i)] == '9'; --i) digits[static_cast<std::size_t>(i)] = '0';
    if (i < 0) digits.insert(digits.begin(), '1');
    else ++digits[static_cast<std::size_t>(i)];
  }
  if (f == 0) return sign + digits;
  const std::size_t ip = digits.size() - static_cast<std::size_t>(f);
  return sign + digits.substr(0, ip) + "." + digits.substr(ip);
}

double parse_float(std::u16string_view s) {
  // fast_float reads it correctly rounded, as std::from_chars does, but builds everywhere:
  // some C++ libraries have no from_chars for doubles (Apple's has it from macOS 26). Out
  // of range, it still stores Infinity or 0, with the sign.
  double v = 0;
  const auto r = fast_float::from_chars(s.data(), s.data() + s.size(), v);
  if (r.ec == std::errc::invalid_argument) return std::numeric_limits<double>::quiet_NaN();
  return v;
}

double round(double x) {
  const double r = std::ceil(x);
  return r - 0.5 <= x ? r : r - 1.0;
}

double min(double a, double b) {
  if (std::isnan(a) || std::isnan(b)) return std::numeric_limits<double>::quiet_NaN();
  if (a == 0 && b == 0) return std::signbit(a) ? a : b;
  return a < b ? a : b;
}

double max(double a, double b) {
  if (std::isnan(a) || std::isnan(b)) return std::numeric_limits<double>::quiet_NaN();
  if (a == 0 && b == 0) return std::signbit(a) ? b : a;
  return a > b ? a : b;
}

double sign(double x) {
  if (std::isnan(x) || x == 0) return x;
  return x > 0 ? 1.0 : -1.0;
}

std::uint32_t to_uint32(double x) {
  if (!std::isfinite(x)) return 0;
  double t = std::trunc(x);
  t = std::fmod(t, 4294967296.0);
  if (t < 0) t += 4294967296.0;
  return static_cast<std::uint32_t>(t);
}

std::int32_t to_int32(double x) {
  const std::uint32_t u = to_uint32(x);
  return static_cast<std::int32_t>(u);   // two's complement, as C++20 defines it
}

}  // namespace stomp::num
