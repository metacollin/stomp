// Text helpers for the engine's UTF-16 strings.
#ifndef STOMP_STR_HPP
#define STOMP_STR_HPP

#include <string>
#include <string_view>

namespace stomp::str {

/** Whitespace as trim and the lexer see it: Unicode's spaces and line breaks, and the BOM. */
bool is_space(char16_t c);
std::u16string trim(std::u16string_view s);
/** Unicode's full lower- and uppercase mappings, with the final-sigma rule. */
std::u16string to_lower(std::u16string_view s);
std::u16string to_upper(std::u16string_view s);
/** An ASCII literal as UTF-16. */
std::u16string u16(std::string_view ascii);
/** UTF-16 to UTF-8. */
std::string narrow(std::u16string_view s);

}  // namespace stomp::str

#endif  // STOMP_STR_HPP
