// UTF-8 to code points and back. The grid holds code points; scripts and
// files hold UTF-8.
#pragma once

#include <string>
#include <string_view>

namespace lucerna {

// Each malformed byte becomes U+FFFD, so decoding never fails.
std::u32string decodeUtf8(std::string_view text);

void appendUtf8(std::string &out, char32_t codepoint);

}  // namespace lucerna
