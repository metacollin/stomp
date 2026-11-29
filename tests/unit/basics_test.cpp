// The number rules, text helpers, JSON, encoders and suggester, against expected values
// (tests/unit/vectors/expected.json). The values were recorded from the JavaScript engine
// stomp started as; they are simply stomp's rules now. Plus: the math gives the same
// bits on every platform and in WebAssembly.
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>

#include "check.hpp"
#include "encode.hpp"
#include "json.hpp"
#include "math.hpp"
#include "num.hpp"
#include "str.hpp"
#include "suggest.hpp"

using namespace stomp;

namespace {

const json::Value& vectors() {
  static const json::Value v = [] {
    std::ifstream f(STOMP_TEST_VECTORS, std::ios::binary);
    std::stringstream ss;
    ss << f.rdbuf();
    return json::parse(ss.str());
  }();
  return v;
}
const json::Array& list(const char16_t* key) { return vectors().get(key)->array(); }

double from_bits(const json::Value& v) {
  std::uint64_t b = 0;
  for (char16_t c : v.string()) b = (b << 4) | static_cast<std::uint64_t>(c <= u'9' ? c - u'0' : c - u'a' + 10);
  return std::bit_cast<double>(b);
}
bool same(double a, double b) { return std::bit_cast<std::uint64_t>(a) == std::bit_cast<std::uint64_t>(b) || (std::isnan(a) && std::isnan(b)); }
std::string s8(const json::Value& v) { return str::narrow(v.string()); }

// Count mismatches, show the first few
struct Tally {
  const char* what;
  int bad = 0;
  void miss(const std::string& detail) {
    if (++bad <= 5) std::fprintf(stderr, "  %s: %s\n", what, detail.c_str());
  }
  ~Tally() { if (bad) ::check::fail(__FILE__, __LINE__, std::string(what) + ": " + std::to_string(bad) + " mismatches"); }
};

std::vector<std::uint8_t> bytes_of(std::uint32_t seed, std::size_t n) {
  // the generator the vectors were made with, in doubles (the product rounds)
  std::vector<std::uint8_t> b(n);
  double q = seed;
  for (std::size_t i = 0; i < n; ++i) {
    q = std::fmod(q * 1103515245.0 + 12345.0, 2147483648.0);
    b[i] = static_cast<std::uint8_t>(static_cast<std::uint32_t>(q) & 255);
  }
  return b;
}

}  // namespace

TEST(number_to_string) {
  Tally t{"to_string"};
  for (const auto& r : list(u"to_string")) {
    const double x = from_bits(r.array()[0]);
    const std::string got = num::to_string(x), want = s8(r.array()[1]);
    if (got != want) t.miss(want + " vs " + got);
  }
}

TEST(to_fixed) {
  Tally t{"to_fixed"};
  for (const auto& r : list(u"to_fixed")) {
    const auto& a = r.array();
    const double x = from_bits(a[0]);
    const int d = static_cast<int>(a[1].number());
    const std::string got = num::to_fixed(x, d), want = s8(a[2]);
    if (got != want) t.miss("to_fixed(" + num::to_string(x) + ", " + std::to_string(d) + "): " + want + " vs " + got);
  }
}

TEST(round_min_max_sign) {
  Tally t{"round, min, max, sign"};
  for (const auto& r : list(u"round")) {
    const double x = from_bits(r.array()[0]), want = from_bits(r.array()[1]);
    if (!same(num::round(x), want)) t.miss("round(" + num::to_string(x) + ")");
  }
  for (const auto& r : list(u"min_max_sign")) {
    const auto& a = r.array();
    const double x = from_bits(a[0]), y = from_bits(a[1]);
    if (!same(num::min(x, y), from_bits(a[2])) || !same(num::max(x, y), from_bits(a[3])) || !same(num::sign(x), from_bits(a[4])))
      t.miss("min/max/sign of " + num::to_string(x) + ", " + num::to_string(y));
  }
  for (const auto& r : list(u"int32")) {
    const auto& a = r.array();
    const double x = from_bits(a[0]);
    if (num::to_int32(x) != static_cast<std::int32_t>(a[1].number()) || num::to_uint32(x) != static_cast<std::uint32_t>(a[2].number()))
      t.miss("to_int32 or to_uint32 of " + num::to_string(x));
  }
}

TEST(parse_float) {
  Tally t{"parse_float"};
  for (const auto& r : list(u"parse_float")) {
    const auto& a = r.array();
    if (!same(num::parse_float(a[0].string()), from_bits(a[1]))) t.miss(s8(a[0]));
  }
}

TEST(numbers_read_back) {
  // Every finite double, written with to_string, reads back as itself, through
  // parse_float (the lexer's reader) and through the JSON reader. Random bit patterns
  // cover every exponent, subnormals too; 0 is left out, as -0 is written "0".
  Tally t{"read back"};
  std::uint64_t seed = 99;
  for (int i = 0; i < 200000; ++i) {
    seed = seed * 6364136223846793005ull + 1442695040888963407ull;
    const double x = std::bit_cast<double>(seed);
    if (!std::isfinite(x) || x == 0) continue;
    const std::string s = num::to_string(x);
    if (!same(num::parse_float(str::u16(s)), x)) t.miss("parse_float(" + s + ")");
    if (!same(json::parse(s).number(), x)) t.miss("JSON " + s);
  }
}

TEST(case_mapping_and_trim) {
  Tally t{"case/trim"};
  for (const auto& r : list(u"lower"))
    if (str::to_lower(r.array()[0].string()) != r.array()[1].string()) t.miss("to_lower " + s8(r.array()[0]));
  for (const auto& r : list(u"upper"))
    if (str::to_upper(r.array()[0].string()) != r.array()[1].string()) t.miss("to_upper " + s8(r.array()[0]));
  for (const auto& r : list(u"trim"))
    if (str::trim(r.array()[0].string()) != r.array()[1].string()) t.miss("trim " + s8(r.array()[0]));
}

TEST(encoders) {
  Tally t{"encoders"};
  for (const auto& r : list(u"encoders")) {
    const auto n = static_cast<std::size_t>(r.get(u"n")->number());
    const auto b = bytes_of(static_cast<std::uint32_t>(r.get(u"seed")->number()), n);
    const std::string tag = " (" + std::to_string(n) + " bytes)";
    if (encode::kicad_checksum(b) != s8(*r.get(u"checksum"))) t.miss("checksum" + tag);
    if (encode::kicad_checksum(b, 0) != s8(*r.get(u"checksum_seed0"))) t.miss("checksum seed 0" + tag);
    const auto m = encode::murmur3x64(b, 0x9747b28c);
    std::string mh;
    for (auto x : m) { char h[3]; std::snprintf(h, sizeof h, "%02x", x); mh += h; }
    if (mh != s8(*r.get(u"murmur"))) t.miss("murmur3x64" + tag);
    const auto z = encode::zstd_frame(b);
    if (z.size() != static_cast<std::size_t>(r.get(u"zstd_len")->number()) || encode::kicad_checksum(z) != s8(*r.get(u"zstd_checksum")))
      t.miss("zstd frame" + tag);
    if (!r.get(u"base64")->is_null() && encode::base64(b) != s8(*r.get(u"base64"))) t.miss("base64" + tag);
  }
}

TEST(murmur3_published_value) {
  // SMHasher's verification value for MurmurHash3_x64_128: hash keys {}, {0}, {0,1}, ...
  // with seeds 256 down to 1, then hash the 256 hashes with seed 0
  std::vector<std::uint8_t> key(256), hashes(256 * 16);
  for (std::size_t i = 0; i < 256; ++i) {
    key[i] = static_cast<std::uint8_t>(i);
    const auto h = encode::murmur3x64(std::span(key.data(), i), static_cast<std::uint32_t>(256 - i));
    std::copy(h.begin(), h.end(), hashes.begin() + static_cast<std::ptrdiff_t>(i * 16));
  }
  const auto fin = encode::murmur3x64(hashes, 0);
  const std::uint32_t v = fin[0] | (fin[1] << 8) | (fin[2] << 16) | (static_cast<std::uint32_t>(fin[3]) << 24);
  CHECK_EQ(v, 0x6384BA69u);
}

TEST(suggestions) {
  Tally t{"suggest"};
  for (const auto& r : list(u"levenshtein")) {
    const auto& a = r.array();
    if (levenshtein(a[0].string(), a[1].string()) != static_cast<std::size_t>(a[2].number())) t.miss("levenshtein " + s8(a[0]));
  }
  for (const auto& r : list(u"suggest")) {
    const auto& a = r.array();
    std::vector<std::u16string> c;
    for (const auto& x : a[1].array()) c.push_back(x.string());
    const auto got = suggest(a[0].string(), c);
    const bool ok = a[2].is_null() ? !got : (got && *got == a[2].string());
    if (!ok) t.miss("suggest " + s8(a[0]));
  }
}

TEST(json_round_trip) {
  const std::string text = R"({"a":[1,-0,1e999,-1e999,null,true,"q\"\\\n\u0001\ud800"],"b":{"z":1,"y":2}})";
  const json::Value v = json::parse(text);
  CHECK(std::signbit(v.get(u"a")->array()[1].number()));
  CHECK(std::isinf(v.get(u"a")->array()[2].number()));
  CHECK_EQ(json::write(v), std::string(R"({"a":[1,-0,1e999,-1e999,null,true,"q\"\\\n\u0001\ud800"],"b":{"z":1,"y":2}})"));
  CHECK_EQ(json::canon(v), std::string(R"({"a":[1,-0,Infinity,-Infinity,null,true,"q\"\\\n\u0001\ud800"],"b":{"y":2,"z":1}})"));
}

TEST(math_is_the_same_everywhere) {
  // sin, cos, tan, asin, acos, atan2 and hypot of 20,000 arguments and some edge cases,
  // folded into one hash of their bits. It's the same on every platform and in
  // WebAssembly (ctest runs it in both), or tessellations and printed digits could
  // differ. A new value means the math changed, or a compiler fused a multiply and an
  // add: find out which before updating it.
  std::uint64_t h = 0xcbf29ce484222325ull, seed = 12345;
  const auto rnd = [&] {
    seed = seed * 6364136223846793005ull + 1442695040888963407ull;
    return static_cast<double>(seed >> 11) / 9007199254740992.0;
  };
  const auto mix = [&](double v) {
    const std::uint64_t b = std::isnan(v) ? 0x7ff8000000000000ull : std::bit_cast<std::uint64_t>(v);   // NaN's sign varies
    h = (h ^ b) * 0x100000001b3ull;
  };
  const auto all = [&](double a, double b) {
    mix(math::sin(a));
    mix(math::cos(a));
    mix(math::tan(a));
    mix(math::asin(b));
    mix(math::acos(b));
    mix(math::atan2(a, b));
    mix(math::hypot(a, b));
  };
  for (double x : {0.0, -0.0, 1e-310, 0.5, 1.0, 1.5707963267948966, 3.141592653589793, 1e10, 1e300, -1e300})
    all(x, x == 0 ? -1.0 : 1 / x);
  for (int i = 0; i < 20000; ++i) {
    const double scale = i % 4 == 0 ? 1.6 : i % 4 == 1 ? 7 : i % 4 == 2 ? 1e3 : 1e9;
    const double a = (rnd() * 2 - 1) * scale;   // one statement each: argument order is the compiler's choice
    const double b = rnd() * 2.2 - 1.1;
    all(a, b);
  }
  CHECK_EQ(h, 0xad109c71c314072eull);
}
