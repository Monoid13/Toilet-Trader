#include "superscript.hpp"

#include <array>

namespace qp {

namespace {

// Moves `at` past one exponent character and returns its superscript, or "" when it has none.
std::string raised(const std::string& s, std::size_t& at)
{
    static const std::array<const char*, 10> digits = {"⁰", "¹", "²", "³", "⁴", "⁵", "⁶", "⁷", "⁸", "⁹"};
    const char c = s[at];
    const std::string minus = "−";
    if (c >= '0' && c <= '9') {
        ++at;
        return digits[static_cast<std::size_t>(c - '0')];
    }
    if (c == '-' || s.compare(at, minus.size(), minus) == 0) {
        at += c == '-' ? 1 : minus.size();
        return "⁻";
    }
    if (c == '+' || c == 'k' || c == 'n') {
        ++at;
        return c == '+' ? "⁺" : c == 'k' ? "ᵏ" : "ⁿ";
    }
    return "";
}

} // namespace

std::string withSuperscripts(const std::string& text)
{
    std::string out;
    std::size_t i = 0;
    while (i < text.size()) {
        if (text[i] != '^') {
            out += text[i++];
            continue;
        }
        std::size_t at = i + 1;
        const bool bracket = at < text.size() && text[at] == '(';
        std::string power;
        if (bracket) {
            // Up to the matching bracket.
            std::size_t end = at + 1;
            for (int depth = 1; end < text.size() && depth > 0; ++end)
                depth += text[end] == '(' ? 1 : text[end] == ')' ? -1 : 0;
            const std::string inside = text.substr(at + 1, end - at - 2);
            std::size_t k = 0;
            bool all = !inside.empty();
            while (all && k < inside.size()) {
                const std::string r = raised(inside, k);
                all = !r.empty();
                power += r;
            }
            if (!all) {
                if (!out.empty() && out.back() == 'e')
                    out.replace(out.size() - 1, 1, "exp");
                power = "(" + inside + ")";
            }
            at = end;
        } else {
            while (at < text.size()) {
                const std::string r = raised(text, at);
                if (r.empty())
                    break;
                power += r;
            }
        }
        out += power;
        i = at;
    }
    return out;
}

} // namespace qp
