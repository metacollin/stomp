// How stomp computes and writes numbers. These rules decide the digits in footprint names,
// KiCad files and messages, so they are spelled out here rather than left to a platform's
// printf or std::round, which differ between C libraries in exactly those cases.
#ifndef STOMP_NUM_HPP
#define STOMP_NUM_HPP

#include <cstdint>
#include <string>
#include <string_view>

namespace stomp::num {

/** The shortest digits that read back as x: "0.1", "32", "1e+21", "1.5e-7", "-Infinity",
 *  "NaN". Plain decimals up to 21 digits, an exponent past that; -0 is "0". */
std::string to_string(double x);
std::u16string to_u16string(double x);
/** x with `digits` decimals, rounded from its exact value, ties away from zero. */
std::string to_fixed(double x, int digits);
/** The value of the decimal literal s starts with ("1.5", ".5", "2e3"), or NaN; too large is Infinity. */
double parse_float(std::u16string_view s);
/** x rounded to an integer, halves up (toward +Infinity); -0 stays -0. */
double round(double x);
/** The smaller or larger of a and b: NaN if either is NaN, and -0 below 0. */
double min(double a, double b);
double max(double a, double b);
/** -1, 0 or 1 by the sign of x (-0 and NaN as they are). */
double sign(double x);
/** Whether x counts as given: neither NaN nor 0. */
inline bool truthy(double x) { return x == x && x != 0; }
/** x truncated and wrapped to 32 bits. */
std::int32_t to_int32(double x);
std::uint32_t to_uint32(double x);

}  // namespace stomp::num

#endif  // STOMP_NUM_HPP
