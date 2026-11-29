// The engine's trigonometry and hypot: openlibm's, built into stomp from its sources
// (cmake/Dependencies.cmake), so that every platform and the WebAssembly build compute
// the same numbers. A platform's own sin or cos would differ in the last bit now and
// then, and that can move a tessellated point or a printed digit. Square roots, floors
// and the like are exact everywhere, so those come from <cmath>.
#ifndef STOMP_MATH_HPP
#define STOMP_MATH_HPP

#include <cstddef>

extern "C" {
double stomp_libm_sin(double x);
double stomp_libm_cos(double x);
double stomp_libm_tan(double x);
double stomp_libm_asin(double x);
double stomp_libm_acos(double x);
double stomp_libm_atan2(double y, double x);
double stomp_libm_hypot(double x, double y);
}

namespace stomp::math {

inline double sin(double x) { return stomp_libm_sin(x); }
inline double cos(double x) { return stomp_libm_cos(x); }
inline double tan(double x) { return stomp_libm_tan(x); }
inline double asin(double x) { return stomp_libm_asin(x); }
inline double acos(double x) { return stomp_libm_acos(x); }
inline double atan2(double y, double x) { return stomp_libm_atan2(y, x); }
inline double hypot(double x, double y) { return stomp_libm_hypot(x, y); }
inline double hypot(double x, double y, double z) { return hypot(hypot(x, y), z); }
/** The length of a vector of any size (the language's hypot): pairwise, from the first. */
inline double hypot(const double* v, std::size_t n) {
  double h = 0;
  for (std::size_t i = 0; i < n; ++i) h = hypot(h, v[i]);
  return h;
}

}  // namespace stomp::math

#endif  // STOMP_MATH_HPP
