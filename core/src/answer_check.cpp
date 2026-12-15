#include "quantcore/answer_check.hpp"

#include <cctype>
#include <cmath>

namespace qp {

namespace {

bool startsWith(const std::string& text, std::size_t pos, const char* prefix)
{
    return text.compare(pos, std::char_traits<char>::length(prefix), prefix) == 0;
}

std::string trim(const std::string& text)
{
    std::size_t begin = 0;
    std::size_t end = text.size();
    while (begin < end && std::isspace(static_cast<unsigned char>(text[begin])))
        ++begin;
    while (end > begin && std::isspace(static_cast<unsigned char>(text[end - 1])))
        --end;
    return text.substr(begin, end - begin);
}

// Removes a leading currency or "approximately" sign and trailing units such as "%", "°", "mph".
// Sets *percent when the number was written as a percentage.
std::string stripDecorations(std::string text, bool* percent)
{
    *percent = false;
    text = trim(text);

    // Leading markers: $ £ € ≈ ~
    for (bool changed = true; changed;) {
        changed = false;
        static const char* const prefixes[] = {"$", "\xC2\xA3", "\xE2\x82\xAC", "\xE2\x89\x88", "~"};
        for (const char* p : prefixes) {
            if (startsWith(text, 0, p)) {
                text = trim(text.substr(std::char_traits<char>::length(p)));
                changed = true;
            }
        }
    }

    // Trailing units: letters, "°", "%".
    for (bool changed = true; changed;) {
        changed = false;
        if (!text.empty() && text.back() == '%') {
            *percent = true;
            text.pop_back();
            changed = true;
        } else if (text.size() >= 2 && text.compare(text.size() - 2, 2, "\xC2\xB0") == 0) {
            text.erase(text.size() - 2);
            changed = true;
        } else if (!text.empty() && std::isalpha(static_cast<unsigned char>(text.back()))) {
            while (!text.empty() && std::isalpha(static_cast<unsigned char>(text.back())))
                text.pop_back();
            changed = true;
        }
        text = trim(text);
    }
    return text;
}

struct DecimalShape {
    bool isDecimal = false; // written with a decimal point
    int decimals = 0;       // digits after the point
    int significant = 0;    // significant figures
};

DecimalShape shapeOf(const std::string& text)
{
    DecimalShape shape;
    bool seenPoint = false;
    bool seenNonZero = false;
    for (char c : text) {
        if (c == '.') {
            seenPoint = true;
            shape.isDecimal = true;
        } else if (std::isdigit(static_cast<unsigned char>(c))) {
            if (seenPoint)
                ++shape.decimals;
            if (c != '0')
                seenNonZero = true;
            if (seenNonZero)
                ++shape.significant;
        } else if (c == '/') {
            shape.isDecimal = false;
            return shape;
        }
    }
    return shape;
}

} // namespace

std::optional<Rational> parseNumber(const std::string& raw)
{
    bool percent = false;
    const std::string text = stripDecorations(raw, &percent);
    if (text.empty())
        return std::nullopt;
    // A comma is only a thousands separator when every group after it has three digits.
    std::string digits;
    bool fractional = false;
    std::size_t group = 0;
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '/')
            fractional = false;
        if (text[i] == '.')
            fractional = true;
        if (text[i] == ',') {
            std::size_t run = 0;
            while (i + 1 + run < text.size() && std::isdigit(static_cast<unsigned char>(text[i + 1 + run])))
                ++run;
            if (fractional || group == 0 || group > 3 || run != 3)
                return std::nullopt;
            group = 0;
            continue;
        }
        group = std::isdigit(static_cast<unsigned char>(text[i])) ? group + 1 : 0;
        digits += text[i];
    }
    auto value = Rational::parse(digits);
    if (!value)
        return std::nullopt;
    if (percent)
        *value = *value / Rational(100);
    return value;
}

std::string normalizeAnswerText(const std::string& text)
{
    std::string out;
    bool pendingSpace = false;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(text[i]);
        if (std::isspace(c)) {
            pendingSpace = !out.empty();
            continue;
        }
        if (pendingSpace) {
            out += ' ';
            pendingSpace = false;
        }
        // U+2212 MINUS SIGN reads as a hyphen.
        if (c == 0xE2 && i + 2 < text.size() && static_cast<unsigned char>(text[i + 1]) == 0x88
            && static_cast<unsigned char>(text[i + 2]) == 0x92) {
            out += '-';
            i += 2;
            continue;
        }
        out += static_cast<char>(std::tolower(c));
    }
    while (!out.empty() && out.back() == '.')
        out.pop_back();
    return out;
}

AnswerVerdict checkAnswer(const AnswerKey& key, const std::string& attempt)
{
    const std::string attemptText = normalizeAnswerText(attempt);
    if (attemptText.empty())
        return AnswerVerdict::Wrong;
    const std::optional<Rational> attemptNumber = parseNumber(attempt);

    std::vector<double> targets;
    for (const std::string& accepted : key.accepted) {
        if (normalizeAnswerText(accepted) == attemptText)
            return AnswerVerdict::Correct;
        if (const auto number = parseNumber(accepted)) {
            if (attemptNumber && *attemptNumber == *number)
                return AnswerVerdict::Correct;
            targets.push_back(number->toDouble());
        }
    }
    if (key.value)
        targets.push_back(*key.value);
    if (!attemptNumber || targets.empty())
        return AnswerVerdict::Wrong;

    bool percent = false;
    const DecimalShape shape = shapeOf(stripDecorations(attempt, &percent));
    const double given = attemptNumber->toDouble();
    // A percentage moves the point two places: 16.7% has as many decimals as 0.167.
    const int decimals = shape.decimals + (percent ? 2 : 0);

    bool close = false;
    for (double target : targets) {
        const double error = std::fabs(given - target);
        const double scale = std::max(1.0, std::fabs(target));
        if (error <= 1e-9 * scale)
            return AnswerVerdict::Correct;
        if (shape.isDecimal && error <= 0.5 * std::pow(10.0, -decimals) + 1e-12 * scale) {
            if (shape.significant >= 3)
                return AnswerVerdict::Correct;
            close = true;
        }
        if (target != 0.0 && error <= 0.01 * std::fabs(target))
            close = true;
    }
    return close ? AnswerVerdict::Close : AnswerVerdict::Wrong;
}

} // namespace qp
