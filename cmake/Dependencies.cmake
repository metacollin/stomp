# stomp's dependencies, fetched by CMake from their repositories at pinned releases:
#
#   PEGTL 3.2.7       the header-only parser library stomp's parser is built on (MIT)
#   fast_float 8.3.3  the header-only reader of decimal numbers (MIT, Apache or Boost
#                     license), correctly rounded like std::from_chars, which some C++
#                     libraries lack for doubles (Apple's has it from macOS 26)
#   openlibm 0.8.8    the sine, cosine, tangent, their inverses and hypot (MIT and BSD
#                     licenses), compiled into stomp so that every platform, and the
#                     WebAssembly build, computes the same numbers
#
# Each is pinned to the commit of its release tag. To build offline, point CMake at
# checkouts of those commits: -DFETCHCONTENT_SOURCE_DIR_PEGTL=DIR,
# -DFETCHCONTENT_SOURCE_DIR_FAST_FLOAT=DIR and -DFETCHCONTENT_SOURCE_DIR_OPENLIBM=DIR.
#
# Installed copies are never used, and the fetched headers are on the include path with
# -I, not -isystem: an -I from CXXFLAGS or CPATH (Homebrew's include folder, say) is
# searched before every -isystem folder, and Homebrew's PEGTL is version 4, a different
# API from the version 3 stomp's parser is written for.
include(FetchContent)
set(FETCHCONTENT_TRY_FIND_PACKAGE_MODE NEVER)

# SOURCE_SUBDIR names a folder that doesn't exist, so CMake fetches the sources and
# leaves their own build scripts alone: stomp uses PEGTL's and fast_float's headers and
# a few of openlibm's files, built below.
FetchContent_Declare(pegtl
  GIT_REPOSITORY https://github.com/taocpp/PEGTL.git
  GIT_TAG        cf639f7f4ee125f68e1ccfba8d99ebc0de57b9fe   # 3.2.7
  SOURCE_SUBDIR  stomp-uses-the-headers-only)
FetchContent_Declare(fast_float
  GIT_REPOSITORY https://github.com/fastfloat/fast_float.git
  GIT_TAG        dbeabeeb3e6791cb96994c2a7a084c36e62ccfb2   # v8.3.3
  SOURCE_SUBDIR  stomp-uses-the-headers-only)
FetchContent_Declare(openlibm
  GIT_REPOSITORY https://github.com/JuliaMath/openlibm.git
  GIT_TAG        5fe399749f9276eaa0b8403e507470da05cbbb3f   # v0.8.8
  SOURCE_SUBDIR  stomp-builds-its-own-selection)
FetchContent_MakeAvailable(pegtl fast_float openlibm)

add_library(stomp_pegtl INTERFACE)
target_include_directories(stomp_pegtl INTERFACE ${pegtl_SOURCE_DIR}/include)
add_library(stomp_fast_float INTERFACE)
target_include_directories(stomp_fast_float INTERFACE ${fast_float_SOURCE_DIR}/include)

# The math stomp needs, from openlibm's sources, built as openlibm builds them: C99, IEEE
# arithmetic with no contraction into fused multiply-adds and no fast-math. Its functions
# get stomp's names (src/libm/openlibm_names.h, read before each file), so they never meet
# the platform's sin or cos, or Emscripten's. src/math.hpp is their C++ side.
set(stomp_libm_files s_sin s_cos s_tan k_sin k_cos k_tan e_rem_pio2 k_rem_pio2 e_asin e_acos s_atan e_atan2 e_hypot)
list(TRANSFORM stomp_libm_files PREPEND ${openlibm_SOURCE_DIR}/src/)
list(TRANSFORM stomp_libm_files APPEND .c)
add_library(stomp_libm OBJECT ${stomp_libm_files})
target_include_directories(stomp_libm PRIVATE ${openlibm_SOURCE_DIR}/include ${openlibm_SOURCE_DIR}/src)
target_compile_definitions(stomp_libm PRIVATE __BSD_VISIBLE)
target_compile_options(stomp_libm PRIVATE
  -include ${PROJECT_SOURCE_DIR}/src/libm/openlibm_names.h
  -ffp-contract=off -fno-fast-math -fno-math-errno -fno-builtin -fno-strict-aliasing -w)
if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
  target_compile_options(stomp_libm PRIVATE -fno-gnu89-inline)
endif()
set_target_properties(stomp_libm PROPERTIES C_STANDARD 99 C_EXTENSIONS ON POSITION_INDEPENDENT_CODE ON
  LINKER_LANGUAGE C)
