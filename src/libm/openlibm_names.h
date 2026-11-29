/* Read before each of openlibm's files that stomp builds (cmake/Dependencies.cmake).
 *
 * The functions get stomp's own names, so they never clash with the platform's sin or
 * cos (or Emscripten's), whichever library those come from. openlibm's cdefs-compat.h
 * is replaced by the few macros it defines, with its aliases dropped: where long double
 * is double it would alias sinl to sin by the original name. src/math.hpp declares the
 * functions for C++. */
#ifndef STOMP_OPENLIBM_NAMES_H
#define STOMP_OPENLIBM_NAMES_H

#define _CDEFS_COMPAT_H_
#ifndef __BEGIN_DECLS
#define __BEGIN_DECLS
#define __END_DECLS
#endif
#define openlibm_strong_reference(sym, alias)
#define openlibm_weak_reference(sym, alias)
#define openlibm_warn_references(sym, msg)

#define sin stomp_libm_sin
#define cos stomp_libm_cos
#define tan stomp_libm_tan
#define asin stomp_libm_asin
#define acos stomp_libm_acos
#define atan stomp_libm_atan
#define atan2 stomp_libm_atan2
#define hypot stomp_libm_hypot
#define __kernel_sin stomp_libm_kernel_sin
#define __kernel_cos stomp_libm_kernel_cos
#define __kernel_tan stomp_libm_kernel_tan
#define __kernel_rem_pio2 stomp_libm_kernel_rem_pio2
#define __ieee754_rem_pio2 stomp_libm_rem_pio2

#endif /* STOMP_OPENLIBM_NAMES_H */
