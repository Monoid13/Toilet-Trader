#pragma once

#include <string>

namespace qp {

// Internal: writes powers the way they are shown on screen. "(5/6)^12" becomes "(5/6)¹²" and "4^(k+1)" becomes
// "4ᵏ⁺¹". Exponents may hold digits, + − and the letters k and n, with or without brackets; e to anything else
// becomes exp(...). Text without a ^ comes back unchanged.
std::string withSuperscripts(const std::string& text);

} // namespace qp
