// Checks on the Learning Zone notes (quantcore/learn.hpp): structure, ids, links to games, text hygiene,
// glyphs the bundled font has, search, and a set of worked-example answers recomputed independently.

#include "quantcore/learn.hpp"

#include <sstream>
#include <iomanip>
#include <array>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <numeric>
#include <regex>
#include <set>
#include <string>
#include <vector>

#ifndef QUANTPREP_SOURCE_DIR
#error "QUANTPREP_SOURCE_DIR must point at the repository root"
#endif

namespace {

int failures = 0;
int checks = 0;

void check(bool condition, const std::string& what)
{
    ++checks;
    if (!condition) {
        ++failures;
        std::cerr << "FAIL: " << what << "\n";
    }
}

std::string readFile(const std::string& path)
{
    std::ifstream in(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

// Decodes UTF-8; returns false on malformed input.
bool decodeUtf8(const std::string& text, std::vector<std::uint32_t>& out)
{
    out.clear();
    for (std::size_t i = 0; i < text.size();) {
        const auto c = static_cast<unsigned char>(text[i]);
        int extra = 0;
        std::uint32_t cp = 0;
        if (c < 0x80) {
            cp = c;
        } else if ((c & 0xE0) == 0xC0) {
            cp = c & 0x1F;
            extra = 1;
        } else if ((c & 0xF0) == 0xE0) {
            cp = c & 0x0F;
            extra = 2;
        } else if ((c & 0xF8) == 0xF0) {
            cp = c & 0x07;
            extra = 3;
        } else {
            return false;
        }
        for (int k = 1; k <= extra; ++k) {
            if (i + k >= text.size())
                return false;
            const auto d = static_cast<unsigned char>(text[i + k]);
            if ((d & 0xC0) != 0x80)
                return false;
            cp = (cp << 6) | (d & 0x3F);
        }
        out.push_back(cp);
        i += extra + 1;
    }
    return true;
}

// The code points a TrueType font maps to a glyph, from its Windows Unicode BMP (format 4) cmap subtable.
std::set<std::uint32_t> fontCodePoints(const std::string& path)
{
    const std::string d = readFile(path);
    auto u16 = [&](std::size_t at) -> std::uint32_t {
        return at + 1 < d.size() ? (static_cast<unsigned char>(d[at]) << 8) | static_cast<unsigned char>(d[at + 1])
                                 : 0;
    };
    auto u32 = [&](std::size_t at) -> std::uint32_t { return (u16(at) << 16) | u16(at + 2); };
    std::set<std::uint32_t> cps;
    if (d.size() < 12)
        return cps;
    std::size_t cmap = 0;
    for (std::uint32_t t = 0, n = u16(4); t < n; ++t) {
        const std::size_t rec = 12 + 16 * t;
        if (d.compare(rec, 4, "cmap") == 0)
            cmap = u32(rec + 8);
    }
    if (cmap == 0)
        return cps;
    for (std::uint32_t t = 0, n = u16(cmap + 2); t < n; ++t) {
        const std::size_t rec = cmap + 4 + 8 * t;
        if (u16(rec) != 3 || u16(rec + 2) != 1)
            continue;
        const std::size_t sub = cmap + u32(rec + 4);
        if (u16(sub) != 4)
            continue;
        const std::uint32_t segX2 = u16(sub + 6);
        const std::size_t ends = sub + 14, starts = ends + segX2 + 2, deltas = starts + segX2,
                          offsets = deltas + segX2;
        for (std::uint32_t s = 0; s < segX2 / 2; ++s) {
            const std::uint32_t end = u16(ends + 2 * s), start = u16(starts + 2 * s);
            const std::uint32_t delta = u16(deltas + 2 * s), offset = u16(offsets + 2 * s);
            for (std::uint32_t cp = start; cp <= end && cp != 0xFFFF; ++cp) {
                std::uint32_t glyph = 0;
                if (offset == 0) {
                    glyph = (cp + delta) & 0xFFFF;
                } else {
                    glyph = u16(offsets + 2 * s + offset + 2 * (cp - start));
                    if (glyph != 0)
                        glyph = (glyph + delta) & 0xFFFF;
                }
                if (glyph != 0)
                    cps.insert(cp);
            }
        }
    }
    return cps;
}

std::string lower(std::string s)
{
    for (auto& c : s)
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

bool containsWord(const std::string& text, const std::string& word)
{
    const std::string t = lower(text);
    for (std::size_t at = t.find(word); at != std::string::npos; at = t.find(word, at + 1)) {
        const bool before = at == 0 || !std::isalnum(static_cast<unsigned char>(t[at - 1]));
        const std::size_t after = at + word.size();
        const bool afterOk = after >= t.size() || !std::isalnum(static_cast<unsigned char>(t[after]));
        if (before && afterOk)
            return true;
    }
    return false;
}

// Every string the notes show, with where it came from.
std::vector<std::pair<std::string, std::string>> allTexts()
{
    std::vector<std::pair<std::string, std::string>> texts;
    for (const auto& module : qp::learnCurriculum()) {
        texts.push_back({module.id + " title", module.title});
        texts.push_back({module.id + " glyph", module.glyph});
        texts.push_back({module.id + " summary", module.summary});
        for (const auto& lesson : module.lessons) {
            const auto pieces = qp::lessonTexts(lesson);
            for (std::size_t i = 0; i < pieces.size(); ++i)
                texts.push_back({lesson.id + " text " + std::to_string(i), pieces[i]});
            for (const auto& key : lesson.practise)
                texts.push_back({lesson.id + " practise", key});
        }
    }
    return texts;
}

void testStructure()
{
    const auto& course = qp::learnCurriculum();
    check(course.size() == 12, "12 modules (README quotes it)");
    std::set<std::string> ids;
    std::size_t lessons = 0, examples = 0;
    for (const auto& module : course) {
        check(ids.insert(module.id).second, "unique id " + module.id);
        check(!module.title.empty() && !module.glyph.empty() && !module.summary.empty(), module.id + " has text");
        check(!module.lessons.empty(), module.id + " has lessons");
        for (const auto& lesson : module.lessons) {
            ++lessons;
            check(ids.insert(lesson.id).second, "unique id " + lesson.id);
            check(!lesson.title.empty() && !lesson.summary.empty(), lesson.id + " has a title and summary");
            check(lesson.minutes >= 3 && lesson.minutes <= 10, lesson.id + " reading time 3-10 minutes");
            check(!lesson.body.empty(), lesson.id + " has key ideas");
            check(!lesson.examples.empty() && lesson.examples.size() <= 5, lesson.id + " has 1-5 examples");
            check(!lesson.traps.empty() && lesson.traps.size() <= 3, lesson.id + " has 1-3 traps");
            check(!lesson.practise.empty(), lesson.id + " links to a game");
            for (const auto& block : lesson.body)
                check(!block.text.empty(), lesson.id + " block not empty");
            for (std::size_t i = 0; i < lesson.examples.size(); ++i) {
                const auto& e = lesson.examples[i];
                ++examples;
                check(ids.insert(e.id).second, "unique id " + e.id);
                check(e.id == lesson.id + "-e" + std::to_string(i + 1), e.id + " numbered in order");
                check(!e.title.empty() && !e.problem.empty() && !e.solution.empty() && !e.answer.empty(),
                      e.id + " has a title, problem, solution and answer");
            }
            check(qp::findLesson(lesson.id) == &lesson, "findLesson " + lesson.id);
            check(qp::findLessonModule(lesson.id) == &module, "findLessonModule " + lesson.id);
        }
    }
    check(lessons == 57, "57 lessons (README quotes it), found " + std::to_string(lessons));
    check(examples == 216, "216 worked examples (README quotes it), found " + std::to_string(examples));
    check(qp::findLesson("nope") == nullptr && qp::findLessonModule("nope") == nullptr, "unknown lesson");
    const auto order = qp::learnLessonIds();
    check(order.size() == lessons && order.front() == "start-process" && order.back() == "puzzle-integers",
          "lesson ids in course order");
}

void testPractiseLinks()
{
    const std::string catalog = readFile(std::string(QUANTPREP_SOURCE_DIR) + "/app/qml/GameCatalog.qml");
    check(!catalog.empty(), "GameCatalog.qml readable");
    std::set<std::string> keys;
    const std::regex keyPattern("key:\\s*\"([a-z0-9-]+)\"");
    for (auto it = std::sregex_iterator(catalog.begin(), catalog.end(), keyPattern); it != std::sregex_iterator();
         ++it)
        keys.insert((*it)[1]);
    check(keys.count("zetamac") && keys.count("options"), "catalog keys found");
    for (const auto& module : qp::learnCurriculum())
        for (const auto& lesson : module.lessons) {
            std::set<std::string> seen;
            for (const auto& key : lesson.practise) {
                check(keys.count(key) == 1, lesson.id + " practise key '" + key + "' is a game");
                check(seen.insert(key).second, lesson.id + " practise key '" + key + "' listed once");
            }
        }
}

void testTextHygiene()
{
    const std::string fonts = std::string(QUANTPREP_SOURCE_DIR) + "/app/fonts/";
    const auto regular = fontCodePoints(fonts + "DejaVuSans.ttf");
    const auto bold = fontCodePoints(fonts + "DejaVuSans-Bold.ttf");
    check(regular.size() > 3000 && bold.size() > 3000, "font cmaps read");
    check(regular.count(0x2212) && regular.count(0x00B2) && !regular.count(0xE000), "cmap sanity");

    const std::vector<std::string> firms = {"jane street", "optiver", "susquehanna", "citadel", "akuna",
                                            "flow traders", "hudson river", "five rings", "da vinci",
                                            "old mission", "tower research", "squarepoint", "peak6",
                                            "valkyrie"};
    const std::vector<std::string> firmWords = {"sig", "imc", "drw", "hrt", "jump",
                                                "maven", "mako", "xtx", "ctc", "virtu"};

    for (const auto& [where, text] : allTexts()) {
        check(text.find('^') == std::string::npos, where + ": no ^ (use superscripts)");
        check(text.find("**") == std::string::npos, where + ": no **");
        check(text.find("sqrt(") == std::string::npos, where + ": no sqrt(");
        check(text.empty() || (text.front() != ' ' && text.back() != ' ' && text.back() != '\n'),
              where + ": trimmed");
        for (const auto& firm : firms)
            check(lower(text).find(firm) == std::string::npos, where + ": no firm name " + firm);
        for (const auto& firm : firmWords)
            check(!containsWord(text, firm), where + ": no firm name " + firm);

        std::vector<std::uint32_t> cps;
        check(decodeUtf8(text, cps), where + ": valid UTF-8");
        for (const auto cp : cps) {
            if (cp == '\n')
                continue;
            if (cp < 0x80) {
                check(cp >= 0x20 && cp < 0x7F, where + ": printable ASCII");
                continue;
            }
            // Superscript letters are limited to the exponents the notes use (ⁿ is in the superscripts block):
            // ᵇ, ᵈ, ᵏ and ᴺ. Other modifier and subscript letters vary too much in size from font to font.
            const bool allowedLetter = cp == 0x1D47 || cp == 0x1D48 || cp == 0x1D4F || cp == 0x1D3A;
            const bool modifierLetter = (cp >= 0x02B0 && cp <= 0x02FF) || (cp >= 0x1D00 && cp <= 0x1DBF)
                                        || (cp >= 0x2090 && cp <= 0x209C) || cp == 0x2071;
            check(allowedLetter || !modifierLetter,
                  where + ": no other superscript or subscript letters (U+" + std::to_string(cp) + ")");
            check(regular.count(cp) && bold.count(cp),
                  where + ": DejaVu Sans has code point " + std::to_string(cp));
        }
    }

    for (const auto& module : qp::learnCurriculum()) {
        check(module.title.size() <= 40, module.id + " title fits");
        check(module.summary.size() <= 160, module.id + " summary fits");
        for (const auto& lesson : module.lessons) {
            check(lesson.title.size() <= 48, lesson.id + " title fits a phone");
            check(lesson.summary.size() <= 140, lesson.id + " summary fits");
            for (const auto& block : lesson.body) {
                check(block.text.size() <= 600, lesson.id + " block is short enough");
                if (block.type == qp::LearnBlock::Formula || block.type == qp::LearnBlock::Heading)
                    check(block.text.find('\n') == std::string::npos && block.text.size() <= 120,
                          lesson.id + " formula or heading is one short line");
            }
            for (const auto& e : lesson.examples) {
                check(e.title.size() <= 40, e.id + " title fits");
                check(e.problem.size() <= 300, e.id + " problem fits");
                check(e.solution.size() <= 500, e.id + " solution fits");
                check(e.answer.size() <= 48, e.id + " answer fits");
            }
            for (const auto& trap : lesson.traps)
                check(trap.size() <= 200, lesson.id + " trap fits");
        }
    }
}

void testSearch()
{
    check(qp::learnSearch("").empty() && qp::learnSearch("   ").empty(), "empty query finds nothing");
    check(qp::learnSearch("zzqqxx").empty(), "nonsense finds nothing");
    auto first = [](const std::string& q) {
        const auto hits = qp::learnSearch(q);
        return hits.empty() ? std::string() : hits.front().lessonId;
    };
    check(first("kelly") == "bet-kelly", "kelly → bet-kelly first");
    check(first("KELLY") == "bet-kelly", "search ignores case");
    check(first("mississippi") == "count-repeats", "mississippi → count-repeats");
    check(first("monty hall") == "puzzle-logic", "two words → puzzle-logic");
    check(first("bayes") == "prob-bayes", "bayes → prob-bayes");
    check(first("straddle") == "opt-vol", "title match first: straddle rule");
    check(qp::learnSearch("the", 3).size() == 3, "limit respected");
    for (const auto& hit : qp::learnSearch("e")) {
        std::vector<std::uint32_t> cps;
        check(decodeUtf8(hit.snippet, cps), "snippet is valid UTF-8 for " + hit.lessonId);
        check(!hit.snippet.empty() && hit.snippet.size() <= 160, "snippet length for " + hit.lessonId);
    }
    for (const auto& word : {"√", "π", "derangement", "microprice"}) {
        const auto hits = qp::learnSearch(word);
        check(!hits.empty(), std::string("finds ") + word);
        for (const auto& hit : hits) {
            const auto* lesson = qp::findLesson(hit.lessonId);
            check(lesson != nullptr, "hit is a lesson");
        }
    }
}

// ---- Worked-example answers, recomputed independently by brute force or exact arithmetic ----

struct Frac {
    long long n, d;
};

Frac frac(long long n, long long d)
{
    const long long g = std::gcd(n < 0 ? -n : n, d);
    return {n / g, d / g};
}

std::string str(Frac f)
{
    return std::to_string(f.n) + "/" + std::to_string(f.d);
}

std::string withCommas(long long v)
{
    std::string s = std::to_string(v < 0 ? -v : v);
    for (int i = static_cast<int>(s.size()) - 3; i > 0; i -= 3)
        s.insert(static_cast<std::size_t>(i), ",");
    return (v < 0 ? "−" : "") + s;
}

const qp::LearnExample* example(const std::string& id)
{
    for (const auto& module : qp::learnCurriculum())
        for (const auto& lesson : module.lessons)
            for (const auto& e : lesson.examples)
                if (e.id == id)
                    return &e;
    return nullptr;
}

// The example's answer (or, with inSolution, its solution) shows `expected`.
void expectShown(const std::string& id, const std::string& expected, bool inSolution = false)
{
    const auto* e = example(id);
    check(e != nullptr, "example exists: " + id);
    if (!e)
        return;
    const std::string& where = inSolution ? e->solution : e->answer;
    check(where.find(expected) != std::string::npos,
          id + " shows " + expected + " (has \"" + where + "\")");
}

long long countDistinctPermutations(std::string letters)
{
    std::sort(letters.begin(), letters.end());
    long long n = 0;
    do
        ++n;
    while (std::next_permutation(letters.begin(), letters.end()));
    return n;
}

void testWorkedAnswers()
{
    // Mental maths: direct integer arithmetic.
    expectShown("mental-multiply-e1", withCommas(48 * 52));
    expectShown("mental-multiply-e2", withCommas(35 * 35));
    expectShown("mental-multiply-e3", withCommas(23 * 11));
    expectShown("mental-multiply-e4", withCommas(64 * 25));
    expectShown("mental-estimate-e1", withCommas(389 * 211));
    {
        long long p = 1;
        for (int i = 0; i < 37; ++i)
            p *= 2;
        expectShown("mental-powers-e1", withCommas(p), true);
    }

    // Sequences: the stated rule regenerates the shown terms and the answer.
    {
        std::vector<long long> s;
        for (int n = 1; n <= 6; ++n)
            s.push_back(static_cast<long long>(n) * n + 1);
        check(s[4] == 26, "n² + 1 shows 26");
        expectShown("mental-sequences-e1", std::to_string(s[5]));
        long long f = 1;
        for (int n = 1; n <= 6; ++n)
            f *= n;
        expectShown("mental-sequences-e2", std::to_string(f));
        std::vector<long long> fib = {3, 4};
        while (fib.size() < 6)
            fib.push_back(fib[fib.size() - 1] + fib[fib.size() - 2]);
        expectShown("mental-sequences-e3", std::to_string(fib[5]));
    }

    // Counting: enumeration.
    expectShown("count-arrange-e1", std::to_string(countDistinctPermutations("ABCDE")));
    expectShown("count-repeats-e1", withCommas(countDistinctPermutations("MISSISSIPPI")));
    expectShown("count-repeats-e2", std::to_string(countDistinctPermutations("BANANA")));
    {
        long long sols = 0, positive = 0;
        for (int x = 0; x <= 10; ++x)
            for (int y = 0; x + y <= 10; ++y)
                ++sols;
        for (int a = 1; a <= 10; ++a)
            for (int b = 1; b <= 10; ++b)
                for (int c = 1; c <= 10; ++c)
                    if (a + b + c < 10)
                        ++positive;
        expectShown("count-repeats-e3", std::to_string(sols));
        expectShown("count-repeats-e4", std::to_string(positive));
    }
    {
        long long committees = 0;
        for (int mask = 0; mask < (1 << 10); ++mask) {
            int bits = 0;
            for (int m = mask; m != 0; m >>= 1)
                bits += m & 1;
            committees += bits == 3;
        }
        expectShown("count-choose-e1", std::to_string(committees));
    }
    {
        // C(52, 5) by Pascal's rule.
        std::vector<std::vector<long long>> c(53, std::vector<long long>(6, 0));
        for (int n = 0; n <= 52; ++n) {
            c[n][0] = 1;
            for (int k = 1; k <= std::min(n, 5); ++k)
                c[n][k] = c[n - 1][k - 1] + (k <= n - 1 ? c[n - 1][k] : 0);
        }
        expectShown("count-choose-e2", withCommas(c[52][5]));
    }
    {
        int by2or3 = 0, by357 = 0;
        for (int i = 1; i <= 100; ++i)
            by2or3 += (i % 2 == 0 || i % 3 == 0);
        for (int i = 1; i <= 1000; ++i)
            by357 += (i % 3 == 0 || i % 5 == 0 || i % 7 == 0);
        expectShown("count-ie-e1", std::to_string(by2or3));
        expectShown("count-ie-e4", std::to_string(by357));
        std::vector<int> p = {0, 1, 2, 3};
        int deranged = 0, total = 0;
        do {
            ++total;
            bool none = true;
            for (int i = 0; i < 4; ++i)
                none = none && p[i] != i;
            deranged += none;
        } while (std::next_permutation(p.begin(), p.end()));
        expectShown("count-ie-e2", std::to_string(deranged));
        expectShown("count-ie-e3", str(frac(deranged, total)));
    }

    // Probability: dice and cards by enumeration.
    {
        int seven = 0, eight = 0, eightWith3 = 0, anySix = 0, bothSix = 0;
        for (int a = 1; a <= 6; ++a)
            for (int b = 1; b <= 6; ++b) {
                seven += a + b == 7;
                eight += a + b == 8;
                eightWith3 += a + b == 8 && (a == 3 || b == 3);
                anySix += a == 6 || b == 6;
                bothSix += a == 6 && b == 6;
            }
        expectShown("prob-basics-e1", str(frac(seven, 36)));
        expectShown("prob-conditional-e2", str(frac(eightWith3, eight)));
        expectShown("prob-conditional-e4", str(frac(bothSix, anySix)));
        int noSix = 0;
        for (int r = 0; r < 6 * 6 * 6 * 6; ++r) {
            int x = r;
            bool six = false;
            for (int k = 0; k < 4; ++k, x /= 6)
                six = six || x % 6 == 5;
            noSix += !six;
        }
        expectShown("prob-basics-e2", str(frac(1296 - noSix, 1296)));
        int sameSuit = 0, aces = 0, pairs = 0;
        for (int i = 0; i < 52; ++i)
            for (int j = 0; j < 52; ++j)
                if (i != j) {
                    ++pairs;
                    sameSuit += i / 13 == j / 13;
                    aces += i % 13 == 0 && j % 13 == 0;
                }
        expectShown("prob-basics-e3", str(frac(sameSuit, pairs)));
        expectShown("prob-basics-e4", str(frac(aces, pairs)));
    }
    {
        // Bayes by weighted counts over a population of 100,000.
        const long long sick = 1000, healthy = 99000;
        const long long truePos = sick * 99 / 100, falsePos = healthy * 5 / 100;
        expectShown("prob-bayes-e1", str(frac(truePos, truePos + falsePos)));
        // Coins: enumerate (coin, flip outcomes) with equal weights.
        long long twoHeadedHH = 0, allHH = 0;
        for (int coin = 0; coin < 2; ++coin)
            for (int f1 = 0; f1 < 2; ++f1)
                for (int f2 = 0; f2 < 2; ++f2) {
                    const bool h1 = coin == 1 || f1 == 1, h2 = coin == 1 || f2 == 1;
                    if (h1 && h2) {
                        ++allHH;
                        twoHeadedHH += coin == 1;
                    }
                }
        expectShown("prob-bayes-e3", str(frac(twoHeadedHH, allHH)));
    }

    // Expected value.
    {
        int sum = 0, maxSum = 0, minSum = 0;
        for (int a = 1; a <= 6; ++a) {
            sum += a * a;
            for (int b = 1; b <= 6; ++b) {
                maxSum += std::max(a, b);
                minSum += std::min(a, b);
            }
        }
        expectShown("ev-linearity-e2", str(frac(sum, 6)), true);
        expectShown("ev-extremes-e1", str(frac(maxSum, 36)));
        expectShown("ev-extremes-e3", str(frac(minSum, 36)));
        // Empty boxes over all 4⁴ placements.
        long long empty = 0;
        for (int r = 0; r < 256; ++r) {
            int used[4] = {0, 0, 0, 0}, x = r;
            for (int k = 0; k < 4; ++k, x /= 4)
                used[x % 4] = 1;
            empty += 4 - (used[0] + used[1] + used[2] + used[3]);
        }
        expectShown("ev-indicators-e3", str(frac(empty, 256)));
    }
    {
        // Reroll games by backward induction in exact sixths.
        Frac v0 = {21, 6};  // one roll
        auto stepUp = [](Frac cont, long long cost) {
            // value = mean over faces of max(face, cont − cost), cont as n/d
            long long n = 0;
            const long long d = cont.d * 6;
            for (int f = 1; f <= 6; ++f)
                n += std::max(static_cast<long long>(f) * cont.d, cont.n - cost * cont.d);
            return frac(n, d);
        };
        expectShown("ev-stopping-e3", str(stepUp(stepUp(v0, 0), 0)));
        expectShown("ev-stopping-e4", str(stepUp(v0, 1)));
        const Frac one = stepUp(v0, 0);
        check(one.n * 4 == one.d * 17, "one reroll is worth 4.25");
    }
    {
        // Waiting for HH and HT: n × P(first finished at flip n), summed to 200 flips, by tracking the states.
        double hh = 0, ht = 0;
        for (int n = 2; n <= 200; ++n) {
            std::vector<double> state = {1, 0};  // 0: no H pending, 1: last flip H
            std::vector<double> stateT = {1, 0};
            double endHH = 0, endHT = 0;
            for (int k = 1; k <= n; ++k) {
                const double s0 = state[0], s1 = state[1];
                endHH = k == n ? s1 * 0.5 : 0;
                state = {0.5 * s0 + 0.5 * s1, 0.5 * s0};
                const double t0 = stateT[0], t1 = stateT[1];
                endHT = k == n ? t1 * 0.5 : 0;
                stateT = {0.5 * t0, 0.5 * t0 + 0.5 * t1};
            }
            hh += n * endHH;
            ht += n * endHT;
        }
        check(std::abs(hh - 6) < 1e-3, "HH takes 6 flips");
        check(std::abs(ht - 4) < 1e-3, "HT takes 4 flips");
        expectShown("ev-waiting-e2", "6");
        expectShown("ev-waiting-e3", "4");
    }

    // Statistics.
    {
        long long s = 0, s2 = 0;
        for (int f = 1; f <= 6; ++f) {
            s += f;
            s2 += f * f;
        }
        // Var = s2/6 − (s/6)² = (6 s2 − s²) / 36
        expectShown("stats-variance-e1", str(frac(6 * s2 - s * s, 36)));
        int twoOfFour = 0;
        for (int m = 0; m < 16; ++m)
            twoOfFour += ((m & 1) + ((m >> 1) & 1) + ((m >> 2) & 1) + ((m >> 3) & 1)) == 2;
        expectShown("stats-discrete-e1", str(frac(twoOfFour, 16)));
        int oneSix = 0;
        for (int a = 1; a <= 6; ++a)
            for (int b = 1; b <= 6; ++b)
                for (int c = 1; c <= 6; ++c)
                    oneSix += (a == 6) + (b == 6) + (c == 6) == 1;
        expectShown("stats-discrete-e3", str(frac(oneSix, 216)));

        // Binomial tails over 100 tries, from the probabilities of each count built up one try at a time.
        auto tail = [](double p, int from, int to) {
            std::vector<double> dist = {1.0};
            for (int t = 0; t < 100; ++t) {
                std::vector<double> next(dist.size() + 1, 0.0);
                for (std::size_t k = 0; k < dist.size(); ++k) {
                    next[k] += dist[k] * (1 - p);
                    next[k + 1] += dist[k] * p;
                }
                dist = next;
            }
            double sum = 0;
            for (int k = from; k <= to; ++k)
                sum += dist[k];
            return sum;
        };
        check(std::abs(tail(0.5, 60, 100) - 0.0284) < 5e-5, "60 or more heads in 100: 2.84%");
        expectShown("stats-normal-e1", "2.84%", true);
        check(std::abs(tail(0.55, 0, 49) - 0.135) < 5e-4, "49 or fewer wins at 0.55: 13.5%");
        expectShown("bet-risk-e1", "13.5%");
    }

    // Random processes: ruin by iterating the fair and biased walks to convergence.
    {
        auto ruin = [](int start, int target, double p) {
            std::vector<double> v(target + 1, 0.0);
            v[target] = 1;
            for (int it = 0; it < 20000; ++it)
                for (int k = 1; k < target; ++k)
                    v[k] = p * v[k + 1] + (1 - p) * v[k - 1];
            return v[start];
        };
        check(std::abs(ruin(3, 10, 0.5) - 0.3) < 1e-6, "fair ruin 3 of 10");
        check(std::abs(ruin(2, 4, 0.6) - 9.0 / 13) < 1e-6, "biased ruin is 9/13");
        check(std::abs(ruin(5, 20, 0.5) - 0.25) < 1e-6, "fair ruin 5 of 20");
        expectShown("process-ruin-e2", "9/13");
        // Expected first repeat of a die: ∑ P(T > k).
        Frac total = {0, 1};
        long long num = 1, den = 1;
        for (int k = 0; k <= 6; ++k) {
            if (k >= 2) {
                num *= 6 - (k - 1);
                den *= 6;
            }
            total = frac(total.n * den + num * total.d, total.d * den);
        }
        check(total.n == 1223 && total.d == 324, "first repeat 1223/324");
        // Coupon collector for 6 faces: 6 × H6.
        Frac h = {0, 1};
        for (int i = 1; i <= 6; ++i)
            h = frac(h.n * i + h.d, h.d * i);
        check(h.n * 6 * 10 == 147 * h.d, "six faces take 14.7 rolls");
        expectShown("process-coupons-e1", "14.7");
    }

    // Markets and options: fill replays and book walks.
    {
        struct Fill {
            int qty;  // + buy, − sell
            int price;
        };
        auto pnl = [](const std::vector<Fill>& fills, int mark) {
            long long cash = 0, pos = 0;
            for (const auto& f : fills) {
                cash -= static_cast<long long>(f.qty) * f.price;
                pos += f.qty;
            }
            return cash + pos * mark;
        };
        expectShown("mkt-pnl-e1", "+" + std::to_string(pnl({{10, 100}, {-4, 103}}, 101)));
        expectShown("mkt-pnl-e2", std::to_string(pnl({{5, 50}, {5, 52}, {-10, 51}}, 0)));
        expectShown("mkt-pnl-e3", "+" + std::to_string(pnl({{-8, 20}, {3, 18}}, 19)));
        // VWAP in cents.
        auto vwap = [](int qty, std::vector<std::pair<int, int>> asks) {
            long long cost = 0;
            int left = qty;
            for (const auto& [price, size] : asks) {
                const int take = std::min(left, size);
                cost += static_cast<long long>(take) * price;
                left -= take;
            }
            return static_cast<double>(cost) / qty / 100.0;
        };
        check(std::abs(vwap(300, {{10000, 100}, {10050, 400}}) - 100.3333) < 1e-3, "VWAP 100.33");
        check(std::abs(vwap(250, {{1000, 100}, {1010, 200}}) - 10.06) < 1e-9, "VWAP 10.06");
        expectShown("mkt-book-e1", "100.33");
        expectShown("mkt-book-e3", "10.06");
        const double micro = (99.5 * 100 + 100.0 * 300) / 400;
        check(std::abs(micro - 99.875) < 1e-9, "microprice");
        expectShown("mkt-book-e2", "99.875");
        // Parity: label from the sign and size of (C − P) − (S − K).
        const int gap = (7 - 2) - (100 - 98);
        check(gap == 3, "C too dear by 3");
        expectShown("opt-parity-e4", gap > 0 ? "Sell C, buy P, buy stock: +3" : "Buy C");
        expectShown("opt-parity-e1", std::to_string((8 - 5) - (100 - 100)));
    }

    // Puzzles: search and simulation.
    {
        std::vector<bool> open(101, false);
        for (int k = 1; k <= 100; ++k)
            for (int n = k; n <= 100; n += k)
                open[n] = !open[n];
        expectShown("puzzle-logic-e1", std::to_string(std::count(open.begin(), open.end(), true)));
        // Monty Hall by enumerating car, pick and host choice (host choices split evenly).
        double win = 0;
        for (int car = 0; car < 3; ++car)
            for (int pick = 0; pick < 3; ++pick) {
                std::vector<int> hosts;
                for (int h = 0; h < 3; ++h)
                    if (h != car && h != pick)
                        hosts.push_back(h);
                for (const int h : hosts) {
                    const int other = 3 - pick - h;
                    win += (other == car ? 1.0 : 0.0) / 9.0 / hosts.size();
                }
            }
        check(std::abs(win - 2.0 / 3) < 1e-12, "Monty Hall switching wins 2/3");
        // Take-away game: positions losing for the mover.
        std::vector<bool> winning(21, false);
        for (int n = 1; n <= 20; ++n)
            for (int t = 1; t <= 3 && t <= n; ++t)
                winning[n] = winning[n] || !winning[n - t];
        check(!winning[20], "20 stones: second player wins");
        expectShown("puzzle-games-e3", "second");
        check((3 ^ 4 ^ 5) == 2 && (1 ^ 4 ^ 5) == 0, "Nim 3, 4, 5");
        int a = 0, b = 0, count = 0;
        for (int x = 1; x <= 14; ++x)
            for (int y = 1; y <= 9; ++y)
                if (7 * x + 11 * y == 100) {
                    a = x;
                    b = y;
                    ++count;
                }
        check(count == 1, "7a + 11b = 100 has one solution");
        expectShown("puzzle-integers-e1", "a = " + std::to_string(a) + ", b = " + std::to_string(b));
        int found = 0;
        for (int n = 10; n <= 99; ++n) {
            const int t = n / 10, u = n % 10;
            if (n == 4 * (t + u) && std::abs(t - u) == 3)
                found = n;
        }
        expectShown("puzzle-integers-e2", std::to_string(found));
        int bestX = 0;
        for (int x = 1; x <= 100; ++x)
            for (int y = 1; y < x; ++y)
                if (x * x - y * y == 45)
                    bestX = std::max(bestX, x);
        expectShown("puzzle-integers-e4", std::to_string(bestX));
    }
}

}  // namespace

// ---- Poker, recomputed from the cards ----

// Cards are 0..51: rank = c / 4 (0 is a two), suit = c % 4.
int pokerCard(const std::string& code)
{
    return static_cast<int>(std::string("23456789TJQKA").find(code[0]) * 4 + std::string("cdhs").find(code[1]));
}

// A score for exactly five cards; higher wins.
long long scoreFive(const std::array<int, 5>& cards)
{
    std::array<int, 13> count{};
    bool flush = true;
    for (int c : cards) {
        ++count[static_cast<std::size_t>(c / 4)];
        flush = flush && c % 4 == cards[0] % 4;
    }
    // Ranks by how many we hold, then by height.
    std::vector<std::pair<int, int>> groups;
    for (int r = 12; r >= 0; --r)
        if (count[static_cast<std::size_t>(r)] > 0)
            groups.push_back({count[static_cast<std::size_t>(r)], r});
    std::stable_sort(groups.begin(), groups.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
    int straight = -1;
    if (groups.size() == 5) {
        if (groups[0].second - groups[4].second == 4)
            straight = groups[0].second;
        else if (groups[0].second == 12 && groups[1].second == 3)
            straight = 3;
    }
    int kind = 0;
    if (straight >= 0 && flush) kind = 8;
    else if (groups[0].first == 4) kind = 7;
    else if (groups[0].first == 3 && groups[1].first == 2) kind = 6;
    else if (flush) kind = 5;
    else if (straight >= 0) kind = 4;
    else if (groups[0].first == 3) kind = 3;
    else if (groups[0].first == 2 && groups[1].first == 2) kind = 2;
    else if (groups[0].first == 2) kind = 1;
    long long score = kind;
    if (straight >= 0)
        return (score * 15 + straight) * 15 * 15 * 15 * 15;
    for (std::size_t i = 0; i < 5; ++i)
        score = score * 15 + (i < groups.size() ? groups[i].second + 1 : 0);
    return score;
}

long long bestOfSeven(const std::vector<int>& seven)
{
    long long best = -1;
    for (std::size_t skipA = 0; skipA < 7; ++skipA)
        for (std::size_t skipB = skipA + 1; skipB < 7; ++skipB) {
            std::array<int, 5> five{};
            std::size_t n = 0;
            for (std::size_t i = 0; i < 7; ++i)
                if (i != skipA && i != skipB)
                    five[n++] = seven[i];
            best = std::max(best, scoreFive(five));
        }
    return best;
}

std::string percent(double p, int digits = 1)
{
    std::ostringstream out;
    out << std::fixed << std::setprecision(digits) << 100 * p << "%";
    return out.str();
}

// Our share of the pot over every turn and river.
double flopEquity(const std::vector<std::string>& mine, const std::vector<std::string>& theirs,
                  const std::vector<std::string>& flop)
{
    std::vector<int> a, b;
    std::set<int> seen;
    for (const auto& c : mine) a.push_back(pokerCard(c));
    for (const auto& c : theirs) b.push_back(pokerCard(c));
    for (const auto& c : flop) {
        a.push_back(pokerCard(c));
        b.push_back(pokerCard(c));
    }
    seen.insert(a.begin(), a.end());
    seen.insert(b.begin(), b.end());
    double share = 0;
    int total = 0;
    for (int t = 0; t < 52; ++t)
        for (int r = t + 1; r < 52; ++r) {
            if (seen.count(t) || seen.count(r))
                continue;
            auto x = a, y = b;
            x.insert(x.end(), {t, r});
            y.insert(y.end(), {t, r});
            const long long sx = bestOfSeven(x), sy = bestOfSeven(y);
            share += sx > sy ? 1 : sx == sy ? 0.5 : 0;
            ++total;
        }
    check(total == 990, "990 turn and river pairs");
    return share / total;
}

void testPokerAnswers()
{
    // Deals, by listing all 1,326 starting hands.
    int pairs = 0, aces = 0, suited = 0, deals = 0;
    for (int a = 0; a < 52; ++a)
        for (int b = a + 1; b < 52; ++b) {
            ++deals;
            pairs += a / 4 == b / 4;
            aces += a / 4 == 12 && b / 4 == 12;
            suited += a % 4 == b % 4;
        }
    check(deals == 1326, "1,326 starting hands");
    expectShown("poker-hands-e1", str(frac(pairs, deals)));
    expectShown("poker-hands-e2", str(frac(aces, deals)));
    expectShown("poker-hands-e3", str(frac(suited, deals)));

    const auto seven = [](std::initializer_list<const char*> codes) {
        std::vector<int> cards;
        for (const char* c : codes) cards.push_back(pokerCard(c));
        return bestOfSeven(cards);
    };
    check(seven({"As", "Kh", "Ad", "9c", "6s", "4h", "2c"}) > seven({"Ac", "Qs", "Ad", "9c", "6s", "4h", "2c"}),
          "the king kicker wins");

    // Combinations with a blocker, by listing hands from the cards left.
    const auto combos = [](const std::string& ranks, std::initializer_list<const char*> gone) {
        std::set<int> dead;
        for (const char* c : gone) dead.insert(pokerCard(c));
        const int r1 = pokerCard(ranks.substr(0, 1) + "c") / 4, r2 = pokerCard(ranks.substr(1, 1) + "c") / 4;
        int n = 0;
        for (int a = 0; a < 52; ++a)
            for (int b = a + 1; b < 52; ++b)
                if (!dead.count(a) && !dead.count(b)
                    && ((a / 4 == r1 && b / 4 == r2) || (a / 4 == r2 && b / 4 == r1)))
                    ++n;
        return n;
    };
    const int ak = combos("AK", {}), qq = combos("QQ", {});
    expectShown("poker-position-e1", percent(double(ak) / (ak + qq), 0));
    const int akBlocked = combos("AK", {"As", "5s"}), qqBlocked = combos("QQ", {"As", "5s"});
    expectShown("poker-position-e2", str(frac(akBlocked, akBlocked + qqBlocked)));
    int sets = 0;
    for (const char* r : {"KK", "88", "33"})
        sets += combos(r, {"Ks", "8d", "3c", "Kh", "9h"});
    expectShown("poker-ranges-e4", std::to_string(sets) + " ways");

    // Draws, by dealing every turn and river.
    const auto hitBy = [](std::initializer_list<const char*> known, auto made) {
        std::vector<int> cards;
        for (const char* c : known) cards.push_back(pokerCard(c));
        const std::set<int> seen(cards.begin(), cards.end());
        int hit = 0, total = 0;
        for (int t = 0; t < 52; ++t)
            for (int r = t + 1; r < 52; ++r) {
                if (seen.count(t) || seen.count(r))
                    continue;
                ++total;
                hit += made(t) || made(r);
            }
        return double(hit) / total;
    };
    expectShown("poker-outs-e1", percent(hitBy({"Ah", "9h", "Kh", "4h", "2c"}, [](int c) { return c % 4 == 2; })));
    const int jack = pokerCard("Jc") / 4, six = pokerCard("6c") / 4;
    expectShown("poker-outs-e2", percent(hitBy({"9c", "8d", "Th", "7s", "2c"},
                                               [&](int c) { return c / 4 == jack || c / 4 == six; })));
    int outs = 0;
    for (int c = 0; c < 52; ++c) {
        const std::vector<int> have = {pokerCard("9h"), pokerCard("8h"), pokerCard("Th"), pokerCard("7h"),
                                       pokerCard("2c")};
        if (std::find(have.begin(), have.end(), c) != have.end())
            continue;
        outs += c % 4 == 2 || c / 4 == jack || c / 4 == six;
    }
    expectShown("poker-outs-e3", std::to_string(outs) + " outs");
    long long miss = 0, flops = 0;
    for (int a = 0; a < 50; ++a)
        for (int b = a + 1; b < 50; ++b)
            for (int c = b + 1; c < 50; ++c) {
                ++flops;
                miss += a >= 2;  // cards 0 and 1 are the two that match the pair
            }
    expectShown("poker-outs-e4", percent(1 - double(miss) / double(flops)));

    expectShown("poker-equity-e1", percent(flopEquity({"Qh", "Jh"}, {"As", "5s"}, {"Qs", "7s", "2d"})));
    expectShown("poker-equity-e2", percent(flopEquity({"9h", "8h"}, {"As", "Ts"}, {"Th", "7h", "2c"})));
    expectShown("poker-equity-e3", "+" + std::to_string(200 * 40 / 100 - 70));

    // Prices, by finding the chance or fold rate at which the expected value crosses zero.
    const auto breakEven = [](auto ev) {
        double lo = 0, hi = 1;
        for (int i = 0; i < 60; ++i) {
            const double mid = (lo + hi) / 2;
            (ev(mid) < 0 ? lo : hi) = mid;
        }
        return (lo + hi) / 2;
    };
    // Calling c to win w (the pot and their bet).
    const auto callAt = [&](double c, double w) {
        return breakEven([=](double p) { return p * w - (1 - p) * c; });
    };
    expectShown("poker-position-e3", percent(breakEven([](double f) { return f * 3 - (1 - f) * 5; })));
    expectShown("poker-odds-e1", percent(callAt(20, 60), 0));
    check(std::abs(callAt(60, 120) - 1.0 / 3) < 1e-9, "a pot-sized bet needs 1/3");
    expectShown("poker-odds-e2", "1/3");
    expectShown("poker-odds-e3", "+" + std::to_string((35 * 60 - 65 * 20) / 100));
    expectShown("poker-odds-e4", percent(callAt(20, 80), 0));
    expectShown("poker-bluff-e1", percent(breakEven([](double f) { return f * 90 - (1 - f) * 60; }), 0));
    // Fold: win 100. Call: win 160 or lose 60.
    check(std::abs(0.4 * 100 + 0.6 * (0.3 * 160 - 0.7 * 60) - 43.6) < 1e-9, "semi-bluff worth 43.6");
    expectShown("poker-bluff-e2", "+43.6");
    for (int bluffs = 1; bluffs <= 12; ++bluffs)
        if (std::abs(double(bluffs) / (12 + bluffs) - callAt(1, 2)) < 1e-9)
            expectShown("poker-bluff-e3", std::to_string(bluffs) + " combinations");
    check(std::abs((1 - breakEven([](double f) { return f * 100 - (1 - f) * 50; })) - 2.0 / 3) < 1e-9,
          "defend two thirds against half pot");
    expectShown("poker-bluff-e4", "2/3");
    expectShown("poker-ranges-e1", percent(9.0 / 21));
    expectShown("poker-ranges-e2", percent(0.5 * 0.3 / (0.5 * 0.3 + 0.5 * 0.1), 0));
    expectShown("poker-ranges-e3", percent(3.0 / (3 + 12 * 0.25), 0));

    // Later winnings that make the gutshot break even, and the spread of a winning player's results.
    check(std::abs(4 * (30 + 77.5) - 43 * 10.0) < 1e-9, "77.5 more chips break even");
    expectShown("poker-variance-e1", "77.5");
    expectShown("poker-variance-e2", percent(0.5 * std::erfc(500.0 / 900 / std::sqrt(2.0)), 0));
    int lots = 1;
    while (5.0 * lots < 2 * 90 * std::sqrt(double(lots)) - 1e-9)
        ++lots;
    expectShown("poker-variance-e3", withCommas(lots) + " lots", true);

    expectShown("poker-flow-e1", std::to_string(6 + (6 - 2)));
    const std::array<int, 3> stacks = {20, 50, 50};
    int mainPot = 0, side = 0;
    for (int s : stacks) {
        mainPot += std::min(s, 20);
        side += std::max(0, s - 20);
    }
    expectShown("poker-flow-e2", "Main " + std::to_string(mainPot) + ", side " + std::to_string(side));
    expectShown("poker-flow-e3", "+" + std::to_string(mainPot - 20) + ", +" + std::to_string(side - 50) + " and −50");
}

int main()
{
    testStructure();
    testPractiseLinks();
    testTextHygiene();
    testSearch();
    testWorkedAnswers();
    testPokerAnswers();
    // Recompute each correction from the original total.
    expectShown("stats-update-e1", std::to_string((6 * 20 - 13 + 31) / 6));
    expectShown("stats-update-e2", std::to_string((6 * 20 + 34) / 7));
    expectShown("stats-update-e3", std::to_string((6 * 20 - 30) / 5));
    std::string order = "ABCD", leaders, positions;
    do {
        const auto a = order.find('A'), b = order.find('B'), c = order.find('C'), d = order.find('D');
        if (a + 2 == b && a + 1 == c && d + 1 == a)
            leaders += order.front();
        if (b + 1 == c && b + 2 == d && d + 1 == a)
            positions += std::to_string(d + 1);
    } while (std::next_permutation(order.begin(), order.end()));
    check(leaders.size() == 1 && positions.size() == 1, "unique orders for the two position examples");
    expectShown("puzzle-order-e1", leaders);
    expectShown("puzzle-order-e2", positions);
    int x = 6;
    for (int i = 0; i < 3; ++i)
        x = x % 2 ? 2 * x + 2 : x / 2;
    expectShown("puzzle-trace-e1", std::to_string(x));
    x = 10;
    for (int i = 0; i < 20; ++i)
        x += x < 10 ? 2 : -4;
    expectShown("puzzle-trace-e2", std::to_string(x));
    std::cout << checks << " checks, " << failures << " failures\n";
    return failures == 0 ? 0 : 1;
}
