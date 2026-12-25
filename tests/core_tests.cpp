#include "quantcore/answer_check.hpp"
#include "quantcore/balloon.hpp"
#include "quantcore/betting.hpp"
#include "quantcore/calendar.hpp"
#include "quantcore/chain.hpp"
#include "quantcore/challenge.hpp"
#include "quantcore/counting.hpp"
#include "quantcore/drill.hpp"
#include "quantcore/eighty.hpp"
#include "quantcore/estimation.hpp"
#include "quantcore/fermi.hpp"
#include "quantcore/etfsim.hpp"
#include "quantcore/market.hpp"
#include "quantcore/matrix.hpp"
#include "quantcore/multitask.hpp"
#include "quantcore/options.hpp"
#include "quantcore/orderbook.hpp"
#include "quantcore/position.hpp"
#include "quantcore/probability.hpp"
#include "quantcore/sequences.hpp"
#include "quantcore/statistics.hpp"
#include "quantcore/arithmetic.hpp"
#include "quantcore/highlights.hpp"
#include "quantcore/leitner.hpp"
#include "quantcore/rational.hpp"
#include "quantcore/workout.hpp"
#include "quantcore/window_layout.hpp"
#include "quantcore/tower.hpp"
#include "quantcore/likelihood.hpp"
#include "quantcore/intervals.hpp"
#include "quantcore/battery.hpp"
#include "quantcore/reflex.hpp"
#include "quantcore/sizeup.hpp"
#include "quantcore/skills.hpp"
#include "quantcore/switching.hpp"
#include "quantcore/wholenumbers.hpp"
#include "quantcore/fairprice.hpp"
#include "quantcore/quantmaths.hpp"
#include "quantcore/mock.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <climits>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <iomanip>
#include <iostream>
#include <map>
#include <numeric>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <tuple>
#include <vector>

namespace {

int failures = 0;
int checks = 0;

void check(bool condition, const std::string& what)
{
    ++checks;
    if (!condition) {
        ++failures;
        std::cerr << "FAIL: " << what << '\n';
    }
}

void testRational()
{
    using qp::Rational;
    check(Rational(2, 4) == Rational(1, 2), "2/4 normalises to 1/2");
    check(Rational(1, -3).num() == -1 && Rational(1, -3).den() == 3, "sign moves to numerator");
    check(Rational::fromScaled(1, 1) + Rational::fromScaled(2, 1) == Rational::fromScaled(3, 1), "0.1 + 0.2 == 0.3");
    check(Rational(3, 8).toString() == "0.375", "3/8 prints as 0.375");
    check(Rational(1, 3).toString() == "1/3", "1/3 prints as fraction");
    check(Rational(-5, 4).toDecimalString() == "-1.25", "negative decimals");
    check(Rational(7).toString() == "7", "integers print plainly");
    check(Rational::fromScaled(5, 2).toString() == "0.05", "leading zeros in fraction part");
    check((Rational(2, 3) * Rational(9, 4)) == Rational(3, 2), "multiplication");
    check((Rational(2, 3) / Rational(4, 9)) == Rational(3, 2), "division");
    check(Rational(1, 3) < Rational(1, 2), "comparison");

    check(Rational::parse("1.25") == Rational(5, 4), "parse decimal");
    check(Rational::parse("-3/4") == Rational(-3, 4), "parse fraction");
    check(Rational::parse(".5") == Rational(1, 2), "parse leading point");
    check(Rational::parse("\xE2\x88\x92" "2") == Rational(-2), "parse unicode minus");
    check(!Rational::parse("abc").has_value(), "reject garbage");
    check(!Rational::parse("1/0").has_value(), "reject zero denominator");
    check(!Rational::parse("").has_value(), "reject empty");
}

void testArithmetic()
{
    qp::Random rng(42);
    qp::ArithmeticGenerator gen;
    for (int i = 0; i < 2000; ++i) {
        const auto p = gen.next(rng);
        check(p.answer >= 0, "zetamac answers are non-negative");
        if (p.operation == '+' || p.operation == '-')
            check(p.answer >= 2 && p.answer <= 200, "add/sub answer range");
        if (p.operation == '*')
            check(p.answer >= 4 && p.answer <= 1200, "mul answer range");
        if (p.operation == '/')
            check(p.answer >= 2 && p.answer <= 100, "div answer range");
    }

    // Zetamac's Harder mode, read back from the text and worked out by counting up or by repeated addition.
    gen.setSettings(qp::harderArithmetic());
    std::map<char, int> perOperation;
    std::string wrong;
    long long smallest[4] = {9999, 9999, 9999, 9999}, largest[4] = {0, 0, 0, 0};
    for (int i = 0; i < 40000; ++i) {
        const auto p = gen.next(rng);
        std::istringstream in(p.text);
        long long x = -1, y = -1;
        std::string sign;
        in >> x >> sign >> y;
        // The two numbers the sum was made from, whichever way round it is asked.
        long long a = x, b = y, answer = 0;
        if (sign == "+") {
            answer = x + y;
        } else if (sign == "\xE2\x88\x92") {
            while (y + answer < x)
                ++answer;
            a = y;
            b = answer;
        } else if (sign == "\xC3\x97") {
            for (long long k = 0; k < x; ++k)
                answer += y;
        } else {
            for (long long total = 0; total < x; total += y)
                ++answer;
            a = y;
            b = answer;
            if (y * answer != x)
                wrong = p.text + " is not whole";
        }
        const bool adds = p.operation == '+' || p.operation == '-';
        if (adds ? a < 50 || a > 999 || b < 50 || b > 999 : a < 6 || a > 19 || b < 12 || b > 99)
            wrong = p.text + " is out of range";
        if (answer != p.answer || p.answer <= 0)
            wrong = p.text + " = " + std::to_string(p.answer);
        ++perOperation[p.operation];
        const std::size_t range = adds ? 0 : 2;
        smallest[range] = std::min(smallest[range], a);
        largest[range] = std::max(largest[range], a);
        smallest[range + 1] = std::min(smallest[range + 1], b);
        largest[range + 1] = std::max(largest[range + 1], b);
    }
    check(wrong.empty(), "harder sums are in range, whole and right: " + wrong);
    check(perOperation.size() == 4 && smallest[0] == 50 && largest[0] == 999 && smallest[1] == 50 && largest[1] == 999
              && smallest[2] == 6 && largest[2] == 19 && smallest[3] == 12 && largest[3] == 99,
          "harder sums use all four operations and the whole of each range");

    // Normal is still the original game: the same draws give the same sums as in version 1.24.
    qp::Random fixed(1240);
    qp::ArithmeticGenerator normal;
    std::uint64_t hash = 14695981039346656037ULL;
    for (int i = 0; i < 1000; ++i) {
        const auto p = normal.next(fixed);
        for (unsigned char c : p.text + "=" + std::to_string(p.answer) + ";") {
            hash ^= c;
            hash *= 1099511628211ULL;
        }
    }
    check(hash == 0x587f17a412931ac2ULL, "Normal's sums are unchanged");

    qp::ArithmeticSettings onlyDivision;
    onlyDivision.addition = onlyDivision.subtraction = onlyDivision.multiplication = false;
    onlyDivision.mulLeftMin = 0;
    gen.setSettings(onlyDivision);
    for (int i = 0; i < 200; ++i)
        check(gen.next(rng).operation == '/', "only division when configured");

    qp::ArithmeticSettings none;
    none.addition = none.subtraction = none.multiplication = none.division = false;
    gen.setSettings(none);
    check(gen.next(rng).operation == '+', "falls back to addition when nothing enabled");
}

void testAnswerCheck()
{
    using qp::AnswerKey;
    using qp::AnswerVerdict;
    using qp::checkAnswer;
    using qp::Rational;

    check(qp::parseNumber("37.5%") == Rational(3, 8), "percentages");
    check(qp::parseNumber("$1,200") == Rational(1200), "currency and thousands separators");
    check(qp::parseNumber("2,598,960") == Rational(2598960), "several separators");
    check(qp::parseNumber("1,500.5/1,000") == Rational(3001, 2000), "thousands in both parts of a fraction");
    check(!qp::parseNumber("1234,567"), "oversize leading group");
    check(!qp::parseNumber("0.1,234"), "no comma after the decimal point");
    check(!qp::parseNumber("1,2").has_value(), "a comma that is not a thousands separator");
    check(qp::parseNumber("7.5\xC2\xB0") == Rational(15, 2), "degree sign");
    check(qp::parseNumber("48 mph") == Rational(48), "trailing unit");
    check(!qp::parseNumber("e").has_value(), "a letter is not a number");
    check(!qp::parseNumber("92 and 108").has_value(), "two numbers are not one");
    check(qp::normalizeAnswerText("  The   Same. ") == "the same", "text normalisation");

    const AnswerKey sixth{{"1/6"}, std::nullopt};
    check(checkAnswer(sixth, "1/6") == AnswerVerdict::Correct, "exact fraction");
    check(checkAnswer(sixth, "2/12") == AnswerVerdict::Correct, "equivalent fraction");
    check(checkAnswer(sixth, "0.167") == AnswerVerdict::Correct, "rounded to three significant figures");
    check(checkAnswer(sixth, "16.7%") == AnswerVerdict::Correct, "rounded percentage");
    check(checkAnswer(sixth, "0.17") == AnswerVerdict::Close, "two significant figures is close");
    check(checkAnswer(sixth, "0.166") == AnswerVerdict::Close, "truncated is close");
    check(checkAnswer(sixth, "1/5") == AnswerVerdict::Wrong, "wrong fraction");
    check(checkAnswer(sixth, "") == AnswerVerdict::Wrong, "empty attempt");

    const AnswerKey half{{"0.5"}, std::nullopt};
    check(checkAnswer(half, "50%") == AnswerVerdict::Correct, "percentage equals decimal");
    check(checkAnswer(half, "1/2") == AnswerVerdict::Correct, "fraction equals decimal");

    const AnswerKey e{{"e"}, 2.718281828459045};
    check(checkAnswer(e, "E") == AnswerVerdict::Correct, "text answers ignore case");
    check(checkAnswer(e, "2.718") == AnswerVerdict::Correct, "rounded irrational");
    check(checkAnswer(e, "2.7") == AnswerVerdict::Close, "coarse irrational");
    check(checkAnswer(e, "3") == AnswerVerdict::Wrong, "far from e");

    const AnswerKey cents{{"0.05", "5 cents"}, std::nullopt};
    check(checkAnswer(cents, "$0.05") == AnswerVerdict::Correct, "dollar sign");
    check(checkAnswer(cents, "5 Cents") == AnswerVerdict::Correct, "alternative spelling");
    check(checkAnswer(cents, "0.10") == AnswerVerdict::Wrong, "intuitive wrong answer");

    const AnswerKey big{{"2496"}, std::nullopt};
    check(checkAnswer(big, "2,496") == AnswerVerdict::Correct, "integer with separator");
    check(checkAnswer(big, "2490") == AnswerVerdict::Close, "near miss on an integer");
    check(checkAnswer(big, "2596") == AnswerVerdict::Wrong, "arithmetic slip");

    const AnswerKey negative{{"-1/6"}, std::nullopt};
    check(checkAnswer(negative, "\xE2\x88\x92" "1/6") == AnswerVerdict::Correct, "unicode minus");
    check(checkAnswer(negative, "-0.167") == AnswerVerdict::Correct, "negative rounded");
}

void testHighlights()
{
    using qp::HighlightSpan;
    using qp::paintSpan;
    using Spans = std::vector<HighlightSpan>;

    Spans s = paintSpan({}, 5, 10, 0);
    check(s == Spans{{5, 10, 0}}, "first span");
    s = paintSpan(s, 10, 14, 0);
    check(s == Spans{{5, 14, 0}}, "adjacent same colour merges");
    s = paintSpan(s, 8, 11, 2);
    check(s == Spans{{5, 8, 0}, {8, 11, 2}, {11, 14, 0}}, "painting splits the span underneath");
    s = paintSpan(s, 0, 20, 1);
    check(s == Spans{{0, 20, 1}}, "painting over everything replaces it");
    s = paintSpan(s, 4, 6, -1);
    check(s == Spans{{0, 4, 1}, {6, 20, 1}}, "erasing cuts a hole");
    s = paintSpan(s, 18, 3, -1);
    check(s == Spans{{0, 3, 1}, {18, 20, 1}}, "reversed range erases too");
    s = paintSpan(s, 3, 3, 2);
    check(s == Spans{{0, 3, 1}, {18, 20, 1}}, "empty paint is ignored");

    const Spans n = qp::normalizeSpans({{2, 9, 0}, {5, 7, 1}, {-4, 1, 3}, {30, 40, 2}, {8, 8, 1}}, 20);
    check(n == Spans{{0, 1, 3}, {2, 5, 0}, {5, 7, 1}, {7, 9, 0}}, "normalise clips, orders and resolves overlaps");
}


void testBalloons()
{
    // Brute-force the optimum and compare with the closed form.
    for (double p : {0.02, 0.05, 0.1, 0.15, 0.2, 0.25, 0.35, 0.5, 0.6}) {
        int best = 0;
        for (int n = 1; n < 500; ++n)
            if (qp::balloonExpectedValue(p, 1, n) > qp::balloonExpectedValue(p, 1, best) + 1e-12)
                best = n;
        check(qp::balloonOptimalPumps(p) == best, "optimal pumps match brute force");
    }
    check(qp::balloonOptimalPumps(0.05) == 19, "green optimum");
    check(qp::balloonOptimalPumps(0.10) == 9, "blue optimum");
    check(qp::balloonOptimalPumps(0.20) == 4, "yellow optimum");
    check(qp::balloonOptimalPumps(0.35) == 2, "red optimum");
    check(std::abs(qp::balloonExpectedValue(0.5, 3, 2) - 1.5) < 1e-12, "expected value formula");

    qp::Random rng(7);
    int safestCount[4] = {};
    for (bool hidden : {false, true}) {
        for (int game = 0; game < 200; ++game) {
            qp::BalloonRound round;
            round.start(rng, hidden);
            int banked = 0;
            int balloons = 0;
            while (!round.finished()) {
                const int target = 1 + game % 6;
                const int before = round.index();
                const auto& t = round.types()[static_cast<std::size_t>(round.currentType())];
                for (int i = 0; i < target && round.index() == before; ++i)
                    if (round.pump(rng) == qp::PumpResult::Popped)
                        check(round.pumps() == 0, "a pop moves to the next balloon");
                if (round.index() == before) {
                    check(round.pot() == target * t.pointsPerPump, "pot grows by points per pump");
                    banked += round.bank();
                }
                ++balloons;
            }
            check(balloons == qp::BalloonRound::kBalloons, "ten balloons a game");
            check(round.score() == banked, "score is the banked total");
            check(round.pump(rng) == qp::PumpResult::Ignored, "no pumps after the game");
            check(round.decisionExpected() <= round.optimalExpected() + 1e-9, "no plan beats the optimum");
            for (std::size_t i = 0; i < round.types().size(); ++i) {
                const double p = round.types()[i].popChance;
                check(p >= 0.10 - 1e-9 && p <= 0.50 + 1e-9, "pop chances stay between 10% and 50%");
            }
            std::vector<double> sorted;
            for (const auto& t : round.types())
                sorted.push_back(t.popChance);
            std::sort(sorted.begin(), sorted.end());
            for (std::size_t k = 0; k < sorted.size(); ++k)
                check(sorted[k] >= 0.10 + 0.10 * k - 1e-9 && sorted[k] <= 0.20 + 0.10 * k + 1e-9,
                      "one colour in each 10-point band");
            std::size_t safest = 0;
            for (std::size_t i = 1; i < round.types().size(); ++i)
                if (round.types()[i].popChance < round.types()[safest].popChance)
                    safest = i;
            ++safestCount[safest];
        }
    }
    for (int c : safestCount)
        check(c > 0, "every colour is sometimes the safest");
}

void testEighty()
{
    qp::Random rng(80);
    for (int paperNo = 0; paperNo < 50; ++paperNo) {
        const auto paper = qp::generateEightyPaper(rng);
        check(paper.size() == 80, "80 questions");
        int perCategory[qp::kEightyCategoryCount] = {};
        for (std::size_t i = 0; i < paper.size(); ++i) {
            const auto& q = paper[i];
            ++perCategory[static_cast<int>(q.category)];
            check(!q.text.empty(), "question has text");
            check(q.answer.isTerminating(), "answers are terminating decimals: " + q.text);
            check(q.answer.decimalPlaces() <= 4, "answers have at most 4 decimals: " + q.text);
            check(q.choices.size() == 5, "five choices: " + q.text);
            check(q.correct >= 0 && q.correct < 5 && q.choices[static_cast<std::size_t>(q.correct)] == q.answer,
                  "the answer is among the choices at the right place: " + q.text);
            for (std::size_t a = 0; a < q.choices.size(); ++a)
                for (std::size_t b = a + 1; b < q.choices.size(); ++b)
                    check(q.choices[a] != q.choices[b], "choices are distinct: " + q.text);
            const auto typed = qp::parseNumber(qp::formatEightyNumber(q.answer));
            check(typed && *typed == q.answer, "formatted answer parses back: " + q.text);
            if (i > 0)
                check(q.text != paper[i - 1].text, "no repeat in a row");
        }
        for (int c : perCategory)
            check(c == 10, "categories spread evenly");
    }
    check(qp::formatEightyNumber(qp::Rational(-25)) == "\xE2\x88\x92" "25", "negatives use the minus sign");
    check(qp::formatEightyNumber(qp::Rational(13, 8)) == "1.625", "decimals print exactly");
}

void testSequences()
{
    qp::Random rng(11);
    for (int i = 0; i < 300; ++i) {
        const auto set = qp::generateSequenceSet(rng, 20);
        check(set.size() == 20, "20 sequence puzzles");
        for (const auto& p : set) {
            check(p.shown.size() >= 6, "at least six terms shown");
            check(!p.rule.empty(), "every puzzle explains its rule");
            check(std::llabs(p.answer) < 100000, "answers stay manageable");
        }
    }
    // A known rule: sum of previous two.
    bool sawFib = false;
    for (int i = 0; i < 500 && !sawFib; ++i) {
        const auto p = qp::generateSequence(rng);
        if (p.rule == "Each term is the sum of the previous two.") {
            const auto n = p.shown.size();
            check(p.answer == p.shown[n - 1] + p.shown[n - 2], "Fibonacci-like answer");
            sawFib = true;
        }
    }
    check(sawFib, "Fibonacci-like puzzles appear");
}

void testProbability()
{
    check(std::abs(qp::choose(52, 5) - 2598960.0) < 0.5, "C(52,5)");
    check(std::abs(qp::expectedTossesForPattern("HH") - 6) < 1e-9, "HH takes 6 tosses");
    check(std::abs(qp::expectedTossesForPattern("HT") - 4) < 1e-9, "HT takes 4 tosses");
    check(std::abs(qp::expectedTossesForPattern("HTH") - 10) < 1e-9, "HTH takes 10 tosses");
    check(std::abs(qp::expectedTossesForPattern("HHH") - 14) < 1e-9, "HHH takes 14 tosses");
    check(std::abs(qp::normalUpperTail(0.0) - 0.5) < 1e-12, "half the normal lies above 0");
    check(std::abs(qp::normalUpperTail(1.96) - 0.025) < 1e-3, "2.5% lies above 1.96");
    check(std::abs(qp::rerollValue(6, 0) - 3.5) < 1e-9, "die is worth 3.5");
    check(std::abs(qp::rerollValue(6, 1) - 4.25) < 1e-9, "one reroll is worth 4.25");
    check(std::abs(qp::rerollValue(6, 2) - 14.0 / 3.0) < 1e-9, "two rerolls are worth 4.67");

    qp::Random rng(5);
    for (int i = 0; i < 200; ++i) {
        const auto set = qp::generateProbabilitySet(rng, 12);
        int estimates = 0;
        for (const auto& q : set)
            estimates += q.estimate ? 1 : 0;
        check(estimates == 6, "half the questions are estimates, half exact");
        for (const auto& q : set) {
            check(!q.text.empty() && !q.explanation.empty(), "question and explanation");
            check(std::isfinite(q.answer), "finite answer: " + q.text);
            if (q.percent)
                check(q.answer >= 0.0 && q.answer <= 100.0, "percentages in range: " + q.text);
            check(q.tight > 0 && q.loose >= q.tight, "tolerances ordered");
            check(qp::gradeEstimate(q, q.answer) == qp::EstimateGrade::Exact, "the answer scores full marks");
            if (q.text.find("100 times. Estimate the chance of at least") != std::string::npos)
                check(q.explanation.find("so about ") != std::string::npos, "the normal estimate is worked out, not just named");
            if (!q.estimate)
                check(q.tight <= 0.11 || !q.percent, "exact percentages must be right to one decimal place");
            check(qp::gradeEstimate(q, q.answer + 0.9 * q.tight) == qp::EstimateGrade::Exact
                      && qp::gradeEstimate(q, q.answer - 0.9 * q.tight) == qp::EstimateGrade::Exact, "inside the tight band scores full marks");
            check(qp::gradeEstimate(q, q.answer + (q.tight + q.loose) / 2) == qp::EstimateGrade::Close, "near misses score half");
            check(qp::gradeEstimate(q, q.answer + q.loose * 1.1 + 1e-6) == qp::EstimateGrade::Wrong, "far misses score nothing");
            if (q.estimate && q.percent)
                check(std::abs(q.tight - std::max(5.0, 0.2 * q.answer)) < 1e-9 && std::abs(q.loose - std::max(10.0, 0.4 * q.answer)) < 1e-9,
                      "estimates are lenient: within 20% (5 points) full marks, 40% (10 points) half");
            if (q.estimate && !q.percent)
                check(std::abs(q.tight - std::max(0.05, 0.1 * std::abs(q.answer))) < 1e-9
                          && std::abs(q.loose - std::max(0.15, 0.25 * std::abs(q.answer))) < 1e-9,
                      "value estimates: within 10% full marks, 25% half");
        }
    }
}

void testMarket()
{
    qp::Random rng(21);
    const int kinds = 7;
    std::vector<double> good(kinds, 0.0), bad(kinds, 0.0), bias(kinds, 0.0), biasSq(kinds, 0.0);
    std::vector<int> games(kinds, 0);
    bool exact = true, rounds = true, valid = true, labels = true;
    for (int g = 0; g < 6000; ++g) {
        qp::MarketGame a, b;
        a.start(rng);
        b.start(rng);
        const int k = static_cast<int>(a.scenario().kind);
        ++games[static_cast<std::size_t>(k)];
        const double z = (a.trueValue() - a.fairValue()) / a.scenario().maxWidth;
        bias[static_cast<std::size_t>(k)] += z;
        biasSq[static_cast<std::size_t>(k)] += z * z;
        valid = valid && !a.quote(rng, 10, 10 + a.scenario().maxWidth + 1) && !a.scenario().fairRule.empty();
        while (!a.finished()) {
            const double f = a.fairValue();
            const double w = a.scenario().maxWidth / 2;
            valid = valid && a.quote(rng, f - w / 2, f + w / 2);
        }
        for (int i = 0; i < a.scenario().items; ++i)
            labels = labels && !a.itemLabel(i).empty();
        while (!b.finished()) {
            const double f = b.fairValue() + 1.5 * b.scenario().maxWidth; // persistently too high
            b.quote(rng, f - b.scenario().tick, f + b.scenario().tick);
        }
        rounds = rounds && static_cast<int>(a.history().size()) == a.scenario().items;
        exact = exact && std::abs(a.fairValue() - a.trueValue()) < 1e-9;
        good[static_cast<std::size_t>(k)] += a.finalPnl();
        bad[static_cast<std::size_t>(static_cast<int>(b.scenario().kind))] += b.finalPnl();
    }
    check(valid, "fair quotes accepted, too wide refused, every game explains fair value");
    check(rounds && exact && labels, "one round per item; fair value exact once all is revealed; items labelled");
    for (int k = 0; k < kinds; ++k) {
        const auto i = static_cast<std::size_t>(k);
        check(games[i] > 400, "every market kind comes up: " + std::to_string(k));
        if (games[i] == 0)
            continue;
        // (true − fair at the start) / max width averages to about 0: within 0.05, or four standard errors.
        const double mean = bias[i] / games[i];
        const double se = std::sqrt(std::max(0.0, biasSq[i] / games[i] - mean * mean) / games[i]);
        check(std::abs(mean) < std::max(0.05, 4 * se), "fair value is unbiased at the start: kind " + std::to_string(k));
        check(good[i] / games[i] > 0, "quoting around fair value makes money: kind " + std::to_string(k));
    }
    double badTotal = 0;
    for (double v : bad)
        badTotal += v;
    check(badTotal / 6000 < -2.0, "quoting off fair value loses on average");
    for (int k = 0; k < kinds; ++k)
        check(bad[static_cast<std::size_t>(k)] < 0, "quoting off fair value loses: kind " + std::to_string(k));
}

void testEtfSim()
{
    qp::Random rng(9);
    qp::EtfSim sim;
    sim.start(rng);
    check(sim.trade(qp::EtfSim::kEtf, true), "can buy the ETF");
    for (int i = 0; i < qp::EtfSim::kStocks; ++i)
        check(sim.trade(i, false), "can sell a stock");
    for (int i = 0; i < qp::EtfSim::kStocks; ++i)
        check(sim.delta(i) == 0, "ETF against the basket is hedged");
    for (int i = 0; i < 20; ++i)
        sim.trade(0, true);
    check(sim.position(0) == qp::EtfSim::kPositionLimit, "position limit holds");

    // An arbitrageur that only trades when the ETF is clear of the basket should make money.
    double total = 0.0;
    for (int run = 0; run < 100; ++run) {
        qp::EtfSim s;
        s.start(rng);
        for (int t = 0; t < 480; ++t) {
            s.tick(rng);
            const auto etf = s.quote(qp::EtfSim::kEtf);
            const auto basket = s.basket();
            if (etf.ask < basket.bid && s.position(qp::EtfSim::kEtf) < qp::EtfSim::kPositionLimit) {
                s.trade(qp::EtfSim::kEtf, true);
                for (int i = 0; i < qp::EtfSim::kStocks; ++i)
                    s.trade(i, false);
            } else if (etf.bid > basket.ask && s.position(qp::EtfSim::kEtf) > -qp::EtfSim::kPositionLimit) {
                s.trade(qp::EtfSim::kEtf, false);
                for (int i = 0; i < qp::EtfSim::kStocks; ++i)
                    s.trade(i, true);
            }
            check(s.quote(0).bid < s.quote(0).ask && s.quote(qp::EtfSim::kEtf).bid < s.quote(qp::EtfSim::kEtf).ask, "quotes are not crossed");
        }
        for (int i = 0; i < qp::EtfSim::kStocks; ++i)
            check(s.delta(i) == 0, "the arbitrageur stays hedged");
        total += s.pnlIfClosed();
    }
    check(total / 100 > 0, "arbitrage pays on average");
    std::cout << "etf arb average $" << total / 100 << "\n";
}

void testOptions()
{
    qp::Random rng(2027);
    for (int c = 0; c < qp::kOptionsCategoryCount; ++c) {
        const auto category = static_cast<qp::OptionsCategory>(c);
        for (int i = 0; i < 300; ++i) {
            const auto q = qp::generateOptionsQuestion(rng, category);
            check(q.category == category && q.tier == qp::optionsCategoryTier(category), "options question category");
            check(!q.text.empty() && !q.explanation.empty(), "options question has text and working: " + q.text);
            check(q.choices.size() == 5, "five options choices: " + q.text);
            check(q.correct >= 0 && q.correct < 5 && q.choices[static_cast<std::size_t>(q.correct)] == q.answer,
                  "options answer among the choices: " + q.text);
            for (std::size_t a = 0; a < q.choices.size(); ++a)
                for (std::size_t b = a + 1; b < q.choices.size(); ++b)
                    check(q.choices[a] != q.choices[b], "options choices are distinct: " + q.text);
        }
    }
    // Recompute answers from the question text, and check the grammar of "a"/"an" before numbers.
    {
        const auto numberAfter = [](const std::string& text, const std::string& key) {
            const std::size_t at = text.find(key);
            return at == std::string::npos ? -1 : std::atoi(text.c_str() + at + key.size());
        };
        int recomputed = 0;
        for (int i = 0; i < 3000; ++i) {
            const auto q = qp::generateOptionsQuestion(rng, static_cast<qp::OptionsCategory>(i % qp::kOptionsCategoryCount));
            for (const char* bad : {" a 8", "A 8", " a at", " a in", " a out", " an 1", " an 2", " an 3", " an 4", " an 5",
                                    " an 6", " an 7", " an 9"})
                check(q.text.find(bad) == std::string::npos, "options article before a word: " + q.text);
            const std::size_t strikeAt = q.text.find("-strike ");
            if (q.text.rfind("You are long ", 0) == 0 && strikeAt != std::string::npos) {
                const std::size_t start = q.text.rfind(' ', strikeAt) + 1;
                const int strike = std::atoi(q.text.c_str() + start);
                const int spot = numberAfter(q.text, "the stock is at ");
                const bool isCall = q.text.compare(strikeAt + 8, 4, "call") == 0;
                const double payoff = isCall ? qp::callPayoff(spot, strike) : qp::putPayoff(spot, strike);
                check(q.answer == qp::formatOptionsNumber(payoff), "long option payoff recomputed: " + q.text);
                ++recomputed;
            }
            if (q.text.find("straddle: the call for") != std::string::npos && q.text.find("What is your profit?") != std::string::npos) {
                const int strike = numberAfter(q.text, "You buy the ");
                const double call = std::atof(q.text.c_str() + q.text.find("the call for ") + 13);
                const double put = std::atof(q.text.c_str() + q.text.find("the put for ") + 12);
                const int spot = numberAfter(q.text, "the stock is at ");
                check(q.answer == qp::formatOptionsNumber(std::abs(spot - strike) - call - put), "straddle profit recomputed: " + q.text);
                ++recomputed;
            }
            if (q.text.find("expires in the money?") != std::string::npos) {
                const double answer = std::atof(q.answer.c_str());
                for (const std::string& c : q.choices)
                    check(c == q.answer || std::abs(std::atof(c.c_str()) - answer) >= 8,
                          "no near-equal choice for a rough delta question: " + q.text);
            }
        }
        check(recomputed > 50, "options answers recomputed");
    }

    for (int p = 0; p < 50; ++p) {
        const auto paper = qp::generateOptionsPaper(rng);
        check(paper.size() == 20, "20 options questions");
        for (std::size_t i = 0; i < paper.size(); ++i)
            check(paper[i].tier == (i < 6 ? 1 : i < 14 ? 2 : 3), "options paper gets harder in tiers");
    }

    check(qp::callPayoff(110, 100) == 10 && qp::callPayoff(90, 100) == 0, "call payoff");
    check(qp::putPayoff(90, 100) == 10 && qp::putPayoff(110, 100) == 0, "put payoff");
    for (double s : {80.0, 100.0, 125.0})
        check(std::abs(qp::bsCall(s, 100, 0.3, 0.5) - qp::bsPut(s, 100, 0.3, 0.5) - (s - 100)) < 1e-9,
              "Black-Scholes prices satisfy put-call parity");
    for (double sigma : {0.1, 0.2, 0.3, 0.5})
        for (double t : {1.0 / 52, 1.0 / 12, 0.25, 1.0}) {
            if (sigma * std::sqrt(t) > 0.3)
                continue;
            const double exact = qp::bsCall(100, 100, sigma, t) + qp::bsPut(100, 100, sigma, t);
            check(std::abs(qp::straddleApprox(100, sigma, t) / exact - 1) < 0.02, "straddle rule within 2%");
        }
    for (double s : {60.0, 100.0, 150.0}) {
        const double d = qp::bsCallDelta(s, 100, 0.25, 0.5);
        check(d > 0 && d < 1, "call delta between 0 and 1");
    }
    check(std::abs(qp::bsCallDelta(100, 100, 0.1, 1.0 / 12) - 0.5) < 0.02, "at-the-money delta about 0.5");
    check(qp::formatOptionsNumber(-2.5) == "\xE2\x88\x92" "2.5", "options numbers use the minus sign");
    check(qp::formatOptionsNumber(7.0) == "7" && qp::formatOptionsNumber(0.35) == "0.35" && qp::formatOptionsNumber(-0.001) == "0",
          "options numbers drop trailing zeros");
}

void testBetting()
{
    check(std::abs(qp::kellyFraction(0.6, 1) - 0.2) < 1e-12, "Kelly at 60% even money is 20%");
    check(qp::kellyFraction(0.4, 1) == 0 && qp::kellyFraction(0.2, 3) == 0, "no Kelly stake without an edge");
    check(std::abs(qp::kellyFraction(0.3, 3) - (0.9 - 0.7) / 3) < 1e-12, "Kelly is edge over odds");
    for (double p : {0.3, 0.55, 0.7})
        for (double b : {0.8, 1.0, 3.0}) {
            const double f = qp::kellyFraction(p, b);
            if (f <= 0)
                continue;
            const double best = qp::expectedLogGrowth(p, b, f);
            for (double g = 0; g <= 0.6; g += 0.005)
                check(qp::expectedLogGrowth(p, b, g) <= best + 1e-12, "Kelly maximises expected log growth");
        }
    {
        const double f = qp::kellyFraction(0.53, 1);
        const double ratio = qp::expectedLogGrowth(0.53, 1, f / 2) / qp::expectedLogGrowth(0.53, 1, f);
        check(std::abs(ratio - 0.75) < 0.01, "half Kelly earns about 3/4 of the growth");
        check(qp::expectedLogGrowth(0.53, 1, 2 * f) < 0.01 * qp::expectedLogGrowth(0.53, 1, f) &&
              qp::expectedLogGrowth(0.53, 1, 2.2 * f) < 0, "twice Kelly earns nothing; more loses");
    }
    check(qp::betPayoutText(1) == "even money" && qp::betPayoutText(1.5) == "3 to 2" && qp::betPayoutText(0.8) == "4 to 5"
              && qp::betPayoutText(9) == "9 to 1", "payout wording");

    qp::Random rng(1000);
    for (int tier = 1; tier <= 3; ++tier)
        for (int i = 0; i < 2000; ++i) {
            const auto o = qp::generateBetOffer(rng, tier);
            check(o.tier == tier && o.p > 0 && o.p < 1 && !o.text.empty() && !o.working.empty(), "bet offer is well formed");
            const double edge = qp::betEdge(o.p, o.payout);
            const double f = qp::kellyFraction(o.p, o.payout);
            check(std::abs(edge) >= 0.02 - 1e-9 && std::abs(edge) <= 0.20 + 1e-9, "bet edges are small: " + o.text);
            check(f == 0 || (f >= 0.03 - 1e-9 && f <= 0.40 + 1e-9), "Kelly fractions between 3% and 40%: " + o.text);
        }
    // The simulated events win as often as the stated chance says.
    for (int tier = 2; tier <= 3; ++tier)
        for (int i = 0; i < 40; ++i) {
            const auto o = qp::generateBetOffer(rng, tier);
            int wins = 0;
            const int trials = 20000;
            for (int t = 0; t < trials; ++t)
                wins += qp::drawBetOutcome(o, rng) ? 1 : 0;
            check(std::abs(static_cast<double>(wins) / trials - o.p) < 0.015, "exact chance matches simulation: " + o.text);
        }

    for (int g = 0; g < 200; ++g) {
        qp::BettingGame kelly, idle;
        qp::Random a(g), b(g);
        kelly.start(a);
        idle.start(b);
        check(kelly.offers().size() == 20, "20 offers");
        int good = 0;
        for (const auto& o : kelly.offers())
            good += qp::kellyFraction(o.p, o.payout) > 0 ? 1 : 0;
        check(good >= 10 && good <= 13, "at least 10 favourable offers");
        for (std::size_t i = 0; i < kelly.offers().size(); ++i)
            for (std::size_t j = i + 1; j < kelly.offers().size(); ++j)
                check(kelly.offers()[i].text != kelly.offers()[j].text || kelly.offers()[i].payout != kelly.offers()[j].payout,
                      "no offer twice in a game: " + kelly.offers()[i].text);
        while (!kelly.finished()) {
            kelly.bet(qp::kellyFraction(kelly.offer().p, kelly.offer().payout), a);
            idle.bet(0, b);
        }
        check(kelly.round() == 20 && kelly.history().size() == 20, "20 rounds");
        check(std::abs(kelly.efficiency() - 100) < 1e-9, "always Kelly is 100% efficient");
        check(std::abs(kelly.bankroll() - kelly.kellyBankroll()) < 1e-6, "Kelly's bankroll tracks the Kelly bettor");
        check(idle.efficiency() == 0 && idle.bankroll() == 1000, "passing everything is 0% and keeps the bankroll");
        check(idle.passedGood() == good && idle.tookBad() == 0, "passes counted");
    }
    qp::BettingGame wild;
    wild.start(rng);
    while (!wild.finished()) {
        wild.bet(0.9, rng); // clamped to 50%
        check(wild.bankroll() > 0, "the bankroll never hits zero");
    }
    check(wild.history().front().fraction == qp::BettingGame::kMaxFraction, "stakes are capped at half the bankroll");
    check(wild.efficiency() < 0 && wild.overbets() > 0, "betting half every time destroys growth");
}

void testMultitask()
{
    qp::Random rng(180);
    for (int level = 1; level <= 3; ++level) {
        int trueCount = 0;
        for (int i = 0; i < 1000; ++i) {
            const auto e = qp::generateMtEquation(rng, level, 0);
            const int value = e.op == '+' ? e.a + e.b : e.op == '-' ? e.a - e.b : e.a * e.b;
            check(e.isTrue == (value == e.shown), "equation truth matches its sum: " + e.text);
            check(e.shown >= 0 && value >= 0, "equations stay non-negative: " + e.text);
            check(!e.text.empty() && e.text.find(" = " + std::to_string(e.shown)) != std::string::npos, "equation text shows the result");
            trueCount += e.isTrue ? 1 : 0;
        }
        check(trueCount > 420 && trueCount < 580, "about half the equations are true");
    }

    const double dt = 0.05;
    // Levels and gauges.
    {
        qp::Random r(1);
        qp::MultitaskSim sim;
        sim.start(r, 180);
        check(sim.level() == 1 && sim.gauges().size() == 2, "level 1 with two gauges");
        while (sim.time() < 59.9)
            sim.step(dt, r);
        check(sim.level() == 1 && !sim.alertVisible(), "still level 1 before a minute");
        while (sim.time() < 61)
            sim.step(dt, r);
        check(sim.level() == 2 && sim.gauges().size() == 3, "level 2 after a minute, with three gauges");
        while (sim.time() < 119.9)
            sim.step(dt, r);
        check(sim.alertMiss() + sim.alertHits() + sim.alertFalse() == 0, "no alerts before level 3");
        while (sim.time() < 121)
            sim.step(dt, r);
        check(sim.level() == 3, "level 3 after two minutes");
        while (!sim.finished())
            sim.step(dt, r);
        check(std::abs(sim.time() - 180) < 1e-9, "the simulation stops at its duration");
        check(sim.score() < 0 && sim.mathMissed() > 20 && sim.mathCorrect() == 0, "an idle player loses points");
        check(sim.inBandPercent() < 80, "untended gauges drift out of their band");
        check(sim.buckets().size() == 12, "one bucket per 15 seconds");
        double total = 0;
        for (const auto& b : sim.buckets())
            total += b.mathPoints - b.gaugePenalty + b.alertPoints;
        check(std::abs(total - sim.score()) < 1e-6, "buckets add up to the score");
    }

    // A scripted player who answers right, fixes gauges at once and taps only the target letter.
    for (int seed = 0; seed < 10; ++seed) {
        qp::Random a(seed), b(seed);
        qp::MultitaskSim good, idle;
        good.start(a, 180);
        idle.start(b, 180);
        while (!good.finished()) {
            good.step(dt, a);
            if (good.time() - good.equation().shownAt >= 1.5)
                good.answer(good.equation().isTrue, a);
            for (int i = 0; i < static_cast<int>(good.gauges().size()); ++i)
                if (good.gauges()[static_cast<std::size_t>(i)].outOfBand)
                    good.tapGauge(i);
            if (good.alertVisible() && good.alertLetter() == good.targetLetter())
                good.tapAlert();
        }
        while (!idle.finished())
            idle.step(dt, b);
        check(good.mathWrong() == 0 && good.mathMissed() == 0 && good.mathCorrect() > 100, "the scripted player gets every equation");
        check(good.alertFalse() == 0 && good.alertMiss() == 0 && good.wastedTaps() == 0, "the scripted player makes no slips");
        check(good.inBandPercent() > 95, "tended gauges stay in band");
        check(good.score() > 0 && good.score() > idle.score(), "the scripted player beats the idle one");
    }

    // Wasted taps and false alarms cost points.
    {
        qp::Random r(3);
        qp::MultitaskSim sim;
        sim.start(r, 180);
        const double before = sim.score();
        check(!sim.tapGauge(0) && sim.wastedTaps() == 1 && sim.score() == before + qp::kMtWastedTap, "tapping an in-band gauge is wasted");
        check(!sim.tapAlert() && sim.alertFalse() == 0, "tapping ALERT with nothing showing does nothing");
    }

    // Gauges need tending more often at each level, but never so often that nothing else gets done: a player
    // who fixes them at once taps a gauge every 1.5 to 6 seconds on average across the gauges.
    {
        double fixes[3] = {0, 0, 0};
        const int games = 40;
        for (int g = 0; g < games; ++g) {
            qp::Random r(500 + g);
            qp::MultitaskSim sim;
            sim.start(r, 180);
            while (!sim.finished()) {
                sim.step(1.0 / 30, r);
                for (int i = 0; i < static_cast<int>(sim.gauges().size()); ++i)
                    if (sim.gauges()[static_cast<std::size_t>(i)].outOfBand && sim.tapGauge(i))
                        fixes[sim.level() - 1] += 1;
            }
        }
        for (double& f : fixes)
            f /= games; // per minute
        check(fixes[0] < fixes[1] && fixes[1] < fixes[2], "gauges drift faster at each level");
        check(fixes[0] > 6 && fixes[2] < 40, "gauge drift is neither idle nor frantic");
    }

    // Same seed, same steps, same game.
    {
        qp::Random a(42), b(42);
        qp::MultitaskSim x, y;
        x.start(a, 180);
        y.start(b, 180);
        while (!x.finished()) {
            x.step(1.0 / 30, a);
            y.step(1.0 / 30, b);
            if (x.time() - x.equation().shownAt > 2) {
                x.answer(true, a);
                y.answer(true, b);
            }
        }
        check(x.score() == y.score() && x.equation().text == y.equation().text && x.mathCorrect() == y.mathCorrect(),
              "the simulation is reproducible");
    }
}

// Replays "1. Limit BUY 1,500 @ 25.41", "2. Market SELL 700" or "3. Cancel 500 of the bid @ 25.40" on `book`.
// False when the text does not parse or a cancel names a level (or more size) that the book does not have.
bool replayBookEvent(qp::OrderBook& book, const std::string& event)
{
    std::string text = event.substr(event.find(". ") + 2);
    const auto number = [](const std::string& s) {
        std::string digits;
        for (char c : s)
            if (std::isdigit(static_cast<unsigned char>(c)))
                digits += c;
        return std::atoi(digits.c_str());
    };
    const std::size_t at = text.find(" @ ");
    const int price = at == std::string::npos ? 0 : number(text.substr(at + 3));
    if (text.rfind("Market ", 0) == 0) {
        const bool buy = text.find("BUY") != std::string::npos;
        book = qp::applyMarket(book, buy ? qp::Side::Buy : qp::Side::Sell, number(text.substr(text.find(' ', 7))));
        return true;
    }
    if (text.rfind("Limit ", 0) == 0 && at != std::string::npos) {
        const bool buy = text.find("BUY") != std::string::npos;
        const std::size_t sizeAt = text.find(' ', 6);
        book = qp::applyLimit(book, buy ? qp::Side::Buy : qp::Side::Sell, price, number(text.substr(sizeAt, at - sizeAt)));
        return true;
    }
    if (text.rfind("Cancel ", 0) == 0 && at != std::string::npos) {
        const bool bid = text.find("of the bid") != std::string::npos;
        const int quantity = number(text.substr(7, text.find(" of the") - 7));
        const auto& levels = bid ? book.bids : book.asks;
        bool found = false;
        for (const auto& l : levels)
            found = found || (l.price == price && l.size >= quantity);
        if (!found)
            return false;
        book = qp::applyCancel(book, bid ? qp::Side::Buy : qp::Side::Sell, price, quantity);
        return true;
    }
    return false;
}

std::string withThousands(int n)
{
    std::string s = std::to_string(n);
    for (int i = static_cast<int>(s.size()) - 3; i > 0; i -= 3)
        s.insert(static_cast<std::size_t>(i), ",");
    return s;
}

void testOrderBook()
{
    qp::OrderBook book;
    book.bids = {{2540, 600}, {2539, 300}, {2538, 500}};
    book.asks = {{2542, 200}, {2543, 300}, {2544, 400}};
    check(book.valid() && book.spread() == 2 && book.mid() == 2541, "book spread and mid");

    const qp::SweepResult r = qp::sweep(book, qp::Side::Buy, 600);
    check(r.fills.size() == 3 && r.fills[0].price == 2542 && r.fills[0].size == 200 && r.fills[1].size == 300
              && r.fills[2].price == 2544 && r.fills[2].size == 100 && r.filled == 600,
          "a market buy sweeps the asks from the best outward");
    check(std::abs(r.vwap - (2542.0 * 200 + 2543.0 * 300 + 2544.0 * 100) / 600) < 1e-9 && r.lastPrice == 2544, "sweep VWAP and last price");

    const qp::OrderBook m = qp::applyMarket(book, qp::Side::Buy, 200);
    check(m.bestAsk() == 2543 && m.asks.size() == 2 && m.valid(), "a market buy for the best ask size removes the level");

    std::vector<qp::Fill> fills;
    const qp::OrderBook l = qp::applyLimit(book, qp::Side::Buy, 2543, 600, &fills);
    check(fills.size() == 2 && fills[0].size == 200 && fills[1].size == 300, "a marketable limit trades first");
    check(l.bestBid() == 2543 && l.bids.front().size == 100 && l.bestAsk() == 2544 && l.valid(), "the rest of a marketable limit rests");
    const qp::OrderBook joined = qp::applyLimit(book, qp::Side::Sell, 2542, 300);
    check(joined.asks.front().size == 500 && joined.bestAsk() == 2542, "a limit at the best ask joins it");

    const qp::OrderBook c = qp::applyCancel(book, qp::Side::Buy, 2540, 600);
    check(c.bestBid() == 2539 && c.bids.size() == 2, "cancelling a whole level removes it");
    check(qp::applyCancel(book, qp::Side::Sell, 2543, 100).asks[1].size == 200, "a partial cancel shrinks the level");

    check(std::abs(qp::microprice(book) - 2541.5) < 1e-9, "microprice leans to the side with less size");
    check(std::abs(qp::topImbalance(book) - 0.75) < 1e-12, "top-of-book imbalance");

    const std::vector<qp::TapePrint> tape = {{2542, 300, true}, {2540, 100, false}, {2542, 200, true}, {2541, 400, false}};
    check(std::abs(qp::tapeVwap(tape) - (2542.0 * 500 + 2540.0 * 100 + 2541.0 * 400) / 1000) < 1e-9, "tape VWAP");
    check(qp::formatCents(2541) == "25.41" && qp::formatCents(1000) == "10.00" && qp::formatCents(5) == "0.05", "cents format as dollars");
    check(qp::formatPrice(2541.5, 3) == "25.415" && qp::formatPrice(2540.25, 4) == "25.4025" && qp::formatPrice(-150, 2) == "\xE2\x88\x92" "1.50",
          "prices with fixed decimals");
    check(qp::describeBook(book) == "Asks 25.44\xC3\x97" "400, 25.43\xC3\x97" "300, 25.42\xC3\x97" "200 | Bids 25.40\xC3\x97" "600, 25.39\xC3\x97"
                                    "300, 25.38\xC3\x97" "500",
          "describe a book");

    qp::Random rng(2028);
    for (int cat = 0; cat < qp::kBookCategoryCount; ++cat) {
        const auto category = static_cast<qp::BookCategory>(cat);
        for (int i = 0; i < 300; ++i) {
            const auto q = qp::generateBookQuestion(rng, category);
            check(q.category == category && q.tier == qp::bookCategoryTier(category), "book question category");
            check(!q.text.empty() && !q.explanation.empty(), "book question has text and working: " + q.text);
            check(q.choices.size() == 5, "five book choices: " + q.text);
            check(q.correct >= 0 && q.correct < 5 && q.choices[static_cast<std::size_t>(q.correct)] == q.answer,
                  "book answer among the choices: " + q.text);
            for (std::size_t a = 0; a < q.choices.size(); ++a)
                for (std::size_t b = a + 1; b < q.choices.size(); ++b)
                    check(q.choices[a] != q.choices[b], "book choices are distinct: " + q.text);
            check(q.book.valid() && q.book.bids.size() == 4 && q.book.asks.size() == 4, "the book shown is valid: " + q.text);
            // The sweep templates that start "A market BUY/SELL order for N lots", and every slippage one.
            if ((category == qp::BookCategory::Sweep && q.variant <= 5) || category == qp::BookCategory::Slippage) {
                const std::size_t at = q.text.find(category == qp::BookCategory::Sweep ? "order for " : "You ");
                const std::string rest = q.text.substr(at);
                const std::size_t digits = rest.find_first_of("0123456789");
                std::string number;
                for (std::size_t k = digits; k < rest.size() && (std::isdigit(static_cast<unsigned char>(rest[k])) || rest[k] == ','); ++k)
                    if (rest[k] != ',')
                        number += rest[k];
                const int qty = std::atoi(number.c_str());
                const bool buy = q.text.find("BUY") != std::string::npos || q.text.rfind("You buy", 0) == 0;
                int depth = 0, top = 0;
                const auto& levels = buy ? q.book.asks : q.book.bids;
                for (std::size_t k = 0; k < levels.size(); ++k) {
                    depth += levels[k].size;
                    if (k < 3)
                        top += levels[k].size;
                }
                check(qty > levels[0].size && qty < depth && qty < top, "a sweep crosses levels but stays in the top three: " + q.text);
            }
            if (category == qp::BookCategory::Tape)
                check(q.tape.size() >= 5 && q.tape.size() <= 6, "five or six prints on the tape");
            if (category == qp::BookCategory::MultiEvent) {
                check(q.events.size() >= 2 && q.events.size() <= 3, "two or three events");
                // Small screens show three levels a side: the events must play out on those alone.
                qp::OrderBook shown = q.book;
                shown.bids.resize(3);
                shown.asks.resize(3);
                bool ok = true;
                for (const std::string& e : q.events)
                    ok = ok && replayBookEvent(shown, e) && shown.valid();
                check(ok, "order sequence playable on the top three levels: " + q.events.back());
                if (ok) {
                    std::string expected;
                    if (q.text.find("the mid price") != std::string::npos)
                        expected = qp::formatPrice(shown.mid(), shown.spread() % 2 == 0 ? 2 : 3);
                    else if (q.text.find("size at the best bid") != std::string::npos)
                        expected = withThousands(shown.bids.front().size) + " lots";
                    else if (q.text.find("size at the best ask") != std::string::npos)
                        expected = withThousands(shown.asks.front().size) + " lots";
                    else if (q.text.find("spread") != std::string::npos)
                        expected = std::to_string(shown.spread()) + "\xC2\xA2";
                    else if (q.text.find("best bid") != std::string::npos)
                        expected = qp::formatCents(shown.bestBid());
                    else
                        expected = qp::formatCents(shown.bestAsk());
                    check(q.answer == expected, "order sequence answer from the top three levels: " + q.text);
                }
            }
        }
    }

    // Random order flow keeps the book valid.
    for (int i = 0; i < 2000; ++i) {
        qp::OrderBook b = qp::generateBookQuestion(rng, qp::BookCategory::MultiEvent).book;
        for (int step = 0; step < 3; ++step) {
            const qp::Side side = rng.chance(0.5) ? qp::Side::Buy : qp::Side::Sell;
            const auto& opp = side == qp::Side::Buy ? b.asks : b.bids;
            const auto& own = side == qp::Side::Buy ? b.bids : b.asks;
            switch (rng.uniformInt(0, 2)) {
            case 0: { // limit, sometimes marketable
                const int p = opp.front().price + (side == qp::Side::Buy ? 1 : -1) * rng.uniformInt(-3, 1);
                b = qp::applyLimit(b, side, p, 100 * rng.uniformInt(1, 20));
                break;
            }
            case 1: {
                int depth = 0;
                for (const auto& l : opp)
                    depth += l.size;
                if (depth > 100)
                    b = qp::applyMarket(b, side, 100 * rng.uniformInt(1, depth / 100 - 1));
                break;
            }
            default:
                if (own.size() > 1) {
                    const auto& l = own[static_cast<std::size_t>(rng.uniformInt(0, static_cast<int>(own.size()) - 1))];
                    b = qp::applyCancel(b, side, l.price, 100 * rng.uniformInt(1, l.size / 100));
                }
            }
            if (b.bids.empty() || b.asks.empty())
                break;
            check(b.valid(), "random order flow keeps the book valid");
        }
    }

    for (int p = 0; p < 50; ++p) {
        const auto paper = qp::generateBookPaper(rng);
        check(paper.size() == 20, "20 order book questions");
        for (std::size_t i = 0; i < paper.size(); ++i) {
            check(paper[i].tier == (i < 6 ? 1 : i < 14 ? 2 : 3), "order book paper gets harder in tiers");
            check(i == 0 || paper[i].tier >= paper[i - 1].tier, "order book tiers never go down");
        }
    }
}

void testFermi()
{
    const auto parsed = [](const char* text, double expected) {
        const auto v = qp::parseQuantity(text);
        return v.has_value() && std::abs(*v - expected) <= 1e-9 * expected;
    };
    check(parsed("2.5M", 2.5e6) && parsed("40k", 4e4) && parsed("40K", 4e4) && parsed("1,200", 1200) && parsed("3B", 3e9)
              && parsed("1.5T", 1.5e12) && parsed("0.95", 0.95) && parsed(" 7 ", 7) && parsed("2.5m", 2.5e6) && parsed("6t", 6e12),
          "parse quantities with suffixes");
    for (const char* bad : {"", "k", "-3", "0", "2.5MM", "abc", "1.2.3", "0.0", "M5", "1 000", " "})
        check(!qp::parseQuantity(bad).has_value(), std::string("reject quantity '") + bad + "'");

    check(qp::formatQuantity(1234567) == "1.23M" && qp::formatQuantity(999) == "999" && qp::formatQuantity(9.81) == "9.81"
              && qp::formatQuantity(1e12) == "1T" && qp::formatQuantity(42.195) == "42.2" && qp::formatQuantity(0.0123) == "0.0123"
              && qp::formatQuantity(999950) == "1M" && qp::formatQuantity(384400) == "384k" && qp::formatQuantity(2.5e9) == "2.5B"
              && qp::formatQuantity(1000) == "1k" && qp::formatQuantity(99.96) == "100",
          "format quantities to three significant figures");
    check(qp::formatFull(331449281) == "331,449,281" && qp::formatFull(9.80665) == "9.80665" && qp::formatFull(42.195) == "42.195"
              && qp::formatFull(5.0) == "5" && qp::formatFull(9461000000000) == "9,461,000,000,000",
          "format quantities in full");

    const auto points = [](double bid, double ask, double truth) { return qp::scoreFermiQuote(bid, ask, truth).points; };
    check(points(1, 2, 1.5) == 90 && points(1, 3, 2) == 84 && points(1, 10, 5) == 67 && points(1, 100, 50) == 33, "Fermi points for hits");
    check(points(1, 1000, 50) == 0, "a market 1,000 wide scores nothing");
    const auto exact = qp::scoreFermiQuote(5, 5, 5);
    check(exact.points == 100 && exact.hit && exact.quoted, "a zero-width hit scores 100");
    const auto above = qp::scoreFermiQuote(1, 2, 4);
    check(above.points == 0 && !above.hit && std::abs(above.missDecades - std::log10(2.0)) < 1e-12, "missing by a factor of 2 scores 0");
    check(points(1, 2, 2.2) == 76, "missing by 10% still scores 76");
    check(points(1, 2, 2.4) == 64 && points(1, 2, 3) == 31, "missing by 20% scores 64, by 50% scores 31");
    check(points(1, 2, 8) == 0, "missing by a factor of 4 scores nothing");
    check(qp::scoreFermiQuote(2, 4, 2).hit && qp::scoreFermiQuote(2, 4, 4).hit, "the bid and the ask count as inside");
    for (double w : {1.5, 2.0, 4.0, 10.0})
        check(points(10 / w, 10 * w, 10) <= points(10 / std::sqrt(w), 10 * std::sqrt(w), 10), "widening a hit never helps");

    // Properness: with log10(truth) ~ N(0, 0.3), quoting the 10th-90th percentiles (the 80% range, as alpha = 0.2)
    // beats narrower and wider ranges.
    {
        qp::Random r(42);
        const double sd = 0.3;
        double p1090 = 0, p2575 = 0, p0595 = 0;
        const int samples = 20000;
        for (int i = 0; i < samples; ++i) {
            const double truth = std::pow(10.0, r.normal(0, sd));
            const auto pen = [&](double z) { return qp::scoreFermiQuote(std::pow(10.0, -z * sd), std::pow(10.0, z * sd), truth).penalty; };
            p1090 += pen(1.2816);
            p2575 += pen(0.6745);
            p0595 += pen(1.6449);
        }
        check(p1090 < p2575 && p1090 < p0595, "the 80% range minimises the expected penalty");
    }

    qp::Random rng(99);
    for (int tier = 1; tier <= 3; ++tier)
        for (int i = 0; i < 1000; ++i) {
            const auto q = qp::generateFermiComputed(rng, tier);
            check(std::isfinite(q.truth) && q.truth > 0 && q.truth < 1e15, "computed Fermi truth in range: " + q.prompt);
            check(!q.explanation.empty() && !q.prompt.empty() && !q.category.empty() && q.computed && q.tier == tier,
                  "computed Fermi question complete: " + q.prompt);
        }
    check(qp::fermiChoose(49, 6) == 13983816, "C(49, 6)");
    check(std::abs(qp::fermiChoose(40, 20) / 137846528820.0 - 1) < 1e-9, "C(40, 20)");
    check(qp::fermiFactorial(15) == 1307674368000.0, "15!");
    check(std::abs(qp::couponCollector(6) - 14.7) < 1e-9, "coupon collector for a die");
    {
        bool sawCoin = false;
        for (int i = 0; i < 3000 && !sawCoin; ++i) {
            const auto q = qp::generateFermiComputed(rng, 3);
            if (q.prompt == "Expected tosses of a fair coin until 10 heads in a row") {
                check(q.truth == 2046, "ten heads in a row take 2,046 tosses on average");
                sawCoin = true;
            }
        }
        check(sawCoin, "the coin-run question comes up");
    }

    const auto& facts = qp::fermiFacts();
    check(facts.size() == 44, "44 Fermi facts");
    for (std::size_t i = 0; i < facts.size(); ++i) {
        check(facts[i].truth > 0 && !facts[i].unit.empty() && !facts[i].category.empty() && !facts[i].computed, "Fermi fact complete: " + facts[i].prompt);
        for (std::size_t j = i + 1; j < facts.size(); ++j)
            check(facts[i].prompt != facts[j].prompt, "Fermi fact prompts are unique");
    }
    const auto factTruth = [&](const std::string& start) {
        for (const auto& f : facts)
            if (f.prompt.rfind(start, 0) == 0)
                return f.truth;
        return -1.0;
    };
    check(factTruth("Height of Mount Everest") == 8849 && factTruth("Speed of light") == 299792 && factTruth("Keys on a standard") == 88,
          "Fermi fact spot checks");

    for (int p = 0; p < 200; ++p) {
        const auto paper = qp::generateFermiPaper(rng);
        check(paper.size() == 10, "ten Fermi questions");
        const int tiers[10] = {1, 0, 1, 0, 2, 2, 0, 3, 0, 3};
        for (std::size_t i = 0; i < paper.size(); ++i)
            check(paper[i].computed == (tiers[i] != 0) && paper[i].tier == tiers[i], "Fermi paper order");
        check(paper[1].prompt != paper[3].prompt && paper[1].prompt != paper[6].prompt && paper[1].prompt != paper[8].prompt
                  && paper[3].prompt != paper[6].prompt && paper[3].prompt != paper[8].prompt && paper[6].prompt != paper[8].prompt,
              "four different facts");
    }

    {
        qp::Random r(5);
        qp::FermiGame g;
        check(!g.quote(1, 2), "no quotes before the start");
        g.start(r);
        check(!g.quote(0, 5) && !g.quote(5, 4) && !g.quote(-1, 2) && !g.quote(std::nan(""), 2) && g.round() == 0, "invalid quotes do not count");
        g.timeout();
        check(g.round() == 1 && g.total() == 0 && g.hits() == 0 && g.quotedCount() == 0 && !g.history()[0].score.quoted, "a timeout scores 0");
        while (!g.finished())
            g.quote(g.current().truth / 1.5, g.current().truth * 1.5);
        g.timeout();
        check(g.round() == 10 && g.hits() == 9 && g.quotedCount() == 9, "ten rounds, then nothing more");
        int sum = 0;
        for (const auto& round : g.history())
            sum += round.score.points;
        check(g.total() == sum, "total is the sum of the points");
        check(std::abs(g.medianWidthFactor() - 2.25) < 1e-9, "median width");
    }
    {
        qp::Random r(6);
        qp::FermiGame g;
        g.start(r);
        while (!g.finished()) {
            const double t = g.current().truth;
            check(g.quote(t / 1.5, t * 1.5), "quote accepted");
            const int pts = g.history().back().score.points;
            check(pts == 88, "a 1.5x market either side scores 88");
        }
        check(g.hits() == 10 && g.total() == 880, "always inside");
    }
}

void testRandom()
{
    {
        qp::Random r(5489);
        std::uint64_t v = 0;
        for (int i = 0; i < 10000; ++i)
            v = r.next();
        check(v == 9981545732273789042ULL, "mt19937_64 10,000th output");
    }
    qp::Random r(1);
    check(r.uniformInt(3, 3) == 3, "single-value range");
    bool swappedOk = true;
    for (int i = 0; i < 1000; ++i) {
        const int v = r.uniformInt(9, 4);
        swappedOk = swappedOk && v >= 4 && v <= 9;
    }
    check(swappedOk, "swapped bounds are allowed");
    int buckets[6] = {0, 0, 0, 0, 0, 0};
    for (int i = 0; i < 60000; ++i) {
        const int v = r.uniformInt(0, 5);
        if (v >= 0 && v <= 5)
            ++buckets[v];
    }
    bool even = true;
    for (int b : buckets)
        even = even && b >= 9000 && b <= 11000;
    check(even, "uniformInt is roughly uniform");
    bool fullRange = true;
    for (int i = 0; i < 1000; ++i) {
        r.uniformInt(INT_MIN, INT_MAX);
        r.uniformLong(LLONG_MIN, LLONG_MAX);
        const long long n = r.uniformLong(LLONG_MIN, LLONG_MIN + 2);
        fullRange = fullRange && n >= LLONG_MIN && n <= LLONG_MIN + 2;
        const int m = r.uniformInt(INT_MAX - 1, INT_MAX);
        fullRange = fullRange && m >= INT_MAX - 1;
    }
    check(fullRange, "extreme ranges");
    bool unitOk = true;
    double sum = 0.0;
    for (int i = 0; i < 10000; ++i) {
        const double u = r.uniformReal();
        unitOk = unitOk && u >= 0.0 && u < 1.0;
        sum += u;
    }
    check(unitOk && std::abs(sum / 10000 - 0.5) < 0.02, "uniformReal in [0, 1)");
    double nsum = 0.0, nsq = 0.0;
    for (int i = 0; i < 20000; ++i) {
        const double z = r.normal(2.0, 3.0);
        nsum += z;
        nsq += z * z;
    }
    const double mean = nsum / 20000, var = nsq / 20000 - mean * mean;
    check(std::abs(mean - 2.0) < 0.1 && std::abs(std::sqrt(var) - 3.0) < 0.1, "normal mean and spread");
    check(r.normal(4.0, 0.0) == 4.0, "zero spread gives the mean");
    std::vector<int> items(50);
    for (int i = 0; i < 50; ++i)
        items[static_cast<std::size_t>(i)] = i;
    r.shuffle(items.begin(), items.end());
    std::vector<int> sorted = items;
    std::sort(sorted.begin(), sorted.end());
    bool perm = true;
    for (int i = 0; i < 50; ++i)
        perm = perm && sorted[static_cast<std::size_t>(i)] == i;
    check(perm, "shuffle is a permutation");

    qp::Random a(77), b(77);
    bool same = true;
    for (int i = 0; i < 200; ++i) {
        same = same && a.next() == b.next() && a.uniformInt(-5, 100) == b.uniformInt(-5, 100)
               && a.uniformLong(0, 1000000000000LL) == b.uniformLong(0, 1000000000000LL)
               && a.uniformReal(-2, 2) == b.uniformReal(-2, 2) && a.normal(0, 1) == b.normal(0, 1)
               && a.chance(0.3) == b.chance(0.3) && a.pick(items) == b.pick(items);
        std::vector<int> x = items, y = items;
        a.shuffle(x.begin(), x.end());
        b.shuffle(y.begin(), y.end());
        same = same && x == y;
    }
    check(same, "same seed, same draws");
}

void testCalendar()
{
    check(qp::dayNumber(1970, 1, 1) == 0, "epoch is day 0");
    check(qp::dayNumber(1969, 12, 31) == -1, "the day before is -1");
    check(qp::dayNumber(2000, 3, 1) == 11017, "2000-03-01");
    check(qp::dayNumber(2024, 2, 29) == 19782, "2024-02-29");
    check(qp::dayNumber(2026, 12, 11) == 20798, "2026-12-11");
    check(qp::dayNumber(2027, 1, 1) == 20819, "2027-01-01");
    bool roundTrip = true;
    for (int d = -1000; d <= 40000; ++d) {
        const auto parsed = qp::parseIsoDate(qp::isoDate(d));
        roundTrip = roundTrip && parsed && *parsed == d;
    }
    check(roundTrip, "isoDate and parseIsoDate round trip");
    check(qp::isoDate(20798) == "2026-12-11", "isoDate format");
    for (const char* bad : {"2026-02-30", "2023-02-29", "2026-13-01", "2026-1-01", "", "2026-12-11T10:00", "abcd-ef-gh",
                            "2026-00-10", "2026-12-00", "2026/12/11"})
        check(!qp::parseIsoDate(bad).has_value(), std::string("reject date ") + bad);
    check(qp::parseIsoDate("2024-02-29") == 19782, "leap day parses");
    check(qp::parseIsoDate("2000-02-29").has_value() && !qp::parseIsoDate("1900-02-29").has_value(), "century leap years");
    check(qp::weekday(20798) == 5, "2026-12-11 is a Friday");
    check(qp::weekday(-1) == 3, "1969-12-31 was a Wednesday");
    check(qp::weekday(0) == 4, "1970-01-01 was a Thursday");
}

void testStreak()
{
    const int t = 20798;
    auto s = qp::computeStreak({}, t);
    check(s.current == 0 && s.best == 0 && s.days == 0 && !s.doneToday, "no days, no streak");
    s = qp::computeStreak({t}, t);
    check(s.current == 1 && s.best == 1 && s.days == 1 && s.doneToday, "today only");
    s = qp::computeStreak({t - 1, t - 2}, t);
    check(s.current == 2 && !s.doneToday, "a streak lasts until the end of today");
    s = qp::computeStreak({t - 2}, t);
    check(s.current == 0 && s.best == 1, "a missed day breaks the streak");
    s = qp::computeStreak({t, t, t - 1}, t);
    check(s.current == 2 && s.days == 2, "repeats count once");
    s = qp::computeStreak({t + 3}, t);
    check(s.current == 0 && s.days == 0 && s.best == 0, "future days are ignored");
    s = qp::computeStreak({t - 10, t - 9, t - 8, t - 7, t - 6, t - 1, t}, t);
    check(s.current == 2 && s.best == 5 && s.days == 7 && s.doneToday, "best run kept");
}

void testLeitner()
{
    const int t = 20798;
    check(qp::leitnerInterval(1) == 1 && qp::leitnerInterval(2) == 3 && qp::leitnerInterval(3) == 7
              && qp::leitnerInterval(4) == 0 && qp::leitnerInterval(0) == 0,
          "intervals 1, 3, 7");
    qp::LeitnerState s = qp::leitnerNew(t);
    check(s.box == 1 && s.due == t + 1 && s.created == t && s.lastSeen == t, "a new card is due tomorrow");
    check(!qp::leitnerDue(s, t) && qp::leitnerDue(s, t + 1) && qp::leitnerDue(s, t + 5), "due from its day on");
    qp::leitnerReview(s, qp::ReviewOutcome::Correct, t + 1);
    check(s.box == 2 && s.due == t + 4 && s.reviews == 1 && s.lastSeen == t + 1, "right: box 2, back in 3 days");
    qp::leitnerReview(s, qp::ReviewOutcome::Correct, t + 4);
    check(s.box == 3 && s.due == t + 11, "right again: box 3, back in 7 days");
    qp::LeitnerState wrong = s;
    qp::leitnerReview(s, qp::ReviewOutcome::Correct, t + 11);
    check(s.box == qp::kLeitnerRetired && !qp::leitnerDue(s, t + 1000), "right from box 3: retired");
    qp::leitnerReview(wrong, qp::ReviewOutcome::Wrong, t + 11);
    check(wrong.box == 1 && wrong.due == t + 12 && wrong.lapses == 1, "wrong: back to box 1");
    qp::LeitnerState close = qp::leitnerNew(t);
    qp::leitnerReview(close, qp::ReviewOutcome::Correct, t + 1);
    qp::leitnerReview(close, qp::ReviewOutcome::Close, t + 4);
    check(close.box == 2 && close.due == t + 7 && close.lapses == 0, "close keeps the box");
    qp::leitnerRelapse(s, t + 20);
    check(s.box == 1 && s.due == t + 21 && s.lapses == 1, "a retired card missed again comes back");
    qp::LeitnerState fresh = qp::leitnerNew(t);
    qp::leitnerRelapse(fresh, t);
    check(fresh.lapses == 0 && fresh.box == 1, "relapse from box 1 is no lapse");

    std::vector<qp::LeitnerState> cards(6);
    cards[0] = {1, t, t - 5, t - 5, 0, 0};
    cards[1] = {2, t - 2, t - 9, t - 3, 0, 1};
    cards[2] = {1, t - 2, t - 4, t - 3, 0, 1};
    cards[3] = {3, t + 1, t - 20, t - 6, 0, 2};
    cards[4] = {4, 0, t - 30, t - 10, 0, 3};
    cards[5] = {1, t - 2, t - 4, t - 3, 0, 1};
    const auto queue = qp::leitnerQueue(cards, t, 10);
    check(queue == std::vector<std::size_t>({2, 5, 1, 0}), "queue: most overdue, then lower box, older, index");
    check(qp::leitnerQueue(cards, t, 2) == std::vector<std::size_t>({2, 5}), "queue limit");
    check(qp::leitnerEvict(cards, 6).empty(), "nothing to evict under the cap");
    cards.push_back({4, 0, t - 1, t - 12, 0, 3});
    const auto evict = qp::leitnerEvict(cards, 4);
    check(evict == std::vector<std::size_t>({6, 4, 3}), "evict retired (least recently seen) then oldest");
}

bool validChoice(const qp::DrillItem& d)
{
    if (d.choices.size() != 5 || d.correct < 0 || d.correct >= 5 || d.prompt.empty())
        return false;
    std::set<std::string> distinct(d.choices.begin(), d.choices.end());
    return distinct.size() == 5 && d.choices[static_cast<std::size_t>(d.correct)] == d.answer;
}

void testDrill()
{
    qp::DrillItem c;
    c.kind = qp::DrillKind::Choice;
    c.choices = {"a", "b", "c", "d", "e"};
    c.correct = 2;
    check(qp::gradeChoice(c, 2) == qp::DrillGrade::Correct && qp::gradeChoice(c, 1) == qp::DrillGrade::Wrong
              && qp::gradeChoice(c, 5) == qp::DrillGrade::Wrong && qp::gradeChoice(c, -1) == qp::DrillGrade::Wrong,
          "gradeChoice");
    check(qp::gradeTyped(c, "2") == qp::DrillGrade::Wrong, "typing is wrong for a choice question");

    qp::DrillItem n;
    n.kind = qp::DrillKind::Integer;
    n.value = -7;
    check(qp::gradeTyped(n, "\xE2\x88\x92" "7") == qp::DrillGrade::Correct && qp::gradeTyped(n, "-7") == qp::DrillGrade::Correct,
          "both minus signs");
    check(qp::gradeTyped(n, "7") == qp::DrillGrade::Wrong && qp::gradeTyped(n, "-7.5") == qp::DrillGrade::Wrong, "integers exact");
    n.value = 7;
    check(qp::gradeTyped(n, "7.0") == qp::DrillGrade::Correct, "7.0 is 7");
    check(qp::gradeTyped(n, "") == qp::DrillGrade::Wrong && qp::gradeTyped(n, "abc") == qp::DrillGrade::Wrong, "empty and garbage");

    qp::DrillItem e;
    e.kind = qp::DrillKind::Estimate;
    e.value = 40;
    e.tight = 2;
    e.loose = 5;
    e.percent = true;
    check(qp::gradeTyped(e, "41.5") == qp::DrillGrade::Correct && qp::gradeTyped(e, "38") == qp::DrillGrade::Correct, "within tight");
    check(qp::gradeTyped(e, "44") == qp::DrillGrade::Close && qp::gradeTyped(e, "35") == qp::DrillGrade::Close, "within loose");
    check(qp::gradeTyped(e, "41%") == qp::DrillGrade::Correct && qp::gradeTyped(e, "44 %") == qp::DrillGrade::Close
              && qp::gradeTyped(e, "0.4") == qp::DrillGrade::Wrong,
          "a typed % sign keeps a percentage in percent");
    check(qp::gradeTyped(e, "46") == qp::DrillGrade::Wrong && qp::gradeTyped(e, "") == qp::DrillGrade::Wrong, "beyond loose");
    check(qp::drillPoints(qp::DrillGrade::Correct) == 1.0 && qp::drillPoints(qp::DrillGrade::Close) == 0.5
              && qp::drillPoints(qp::DrillGrade::Wrong) == 0.0 && qp::drillPoints(qp::DrillGrade::Skipped) == 0.0,
          "points");
    check(qp::formatDrillNumber(-0.5) == "\xE2\x88\x92" "0.5", "negative numbers");
    check(qp::formatDrillNumber(12.345) == "12.35" && qp::formatDrillNumber(150) == "150" && qp::formatDrillNumber(0.125) == "0.125"
              && qp::formatDrillNumber(123.45) == "123.5" && qp::formatDrillNumber(-0.0001) == "0",
          "decimals by size");

    qp::Random rng(2026);
    bool ok = true;
    qp::ArithmeticGenerator gen;
    for (int i = 0; i < 300; ++i) {
        const auto d = qp::drillFromArithmetic(gen.next(rng));
        ok = ok && d.kind == qp::DrillKind::Integer && !d.prompt.empty() && d.game == "zetamac"
             && qp::gradeTyped(d, d.answer) == qp::DrillGrade::Correct;
    }
    check(ok, "arithmetic drills");
    ok = true;
    for (int i = 0; i < 300; ++i) {
        const auto d = qp::drillFromEighty(qp::generateEightyQuestion(rng, static_cast<qp::EightyCategory>(i % qp::kEightyCategoryCount)));
        ok = ok && validChoice(d) && d.game == "eighty" && !d.topic.empty();
    }
    check(ok, "80 in 8 drills");
    ok = true;
    for (int i = 0; i < 300; ++i) {
        const auto d = qp::drillFromSequence(qp::generateSequence(rng));
        ok = ok && d.kind == qp::DrillKind::Integer && d.prompt.size() > 3 && d.prompt.substr(d.prompt.size() - 1) == "?"
             && qp::gradeTyped(d, d.answer) == qp::DrillGrade::Correct && !d.explanation.empty();
    }
    check(ok, "sequence drills");
    ok = true;
    for (int i = 0; i < 300; ++i) {
        const auto q = qp::generateProbabilityQuestion(rng, i);
        const auto d = qp::drillFromProbability(q);
        std::string typed = d.answer;
        if (d.percent)
            typed.pop_back();
        ok = ok && d.kind == qp::DrillKind::Estimate && !d.prompt.empty() && d.loose >= d.tight && d.tight >= 0
             && d.percent == (d.answer.back() == '%') && qp::gradeTyped(d, typed) == qp::DrillGrade::Correct;
    }
    check(ok, "probability drills");
    ok = true;
    for (int i = 0; i < 300; ++i) {
        const auto d = qp::drillFromOptions(qp::generateOptionsQuestion(rng, static_cast<qp::OptionsCategory>(i % qp::kOptionsCategoryCount)));
        ok = ok && validChoice(d) && !d.explanation.empty();
    }
    check(ok, "options drills");
    ok = true;
    for (int i = 0; i < 300; ++i) {
        const auto d = qp::drillFromBook(qp::generateBookQuestion(rng, static_cast<qp::BookCategory>(i % qp::kBookCategoryCount)));
        ok = ok && validChoice(d) && d.hasBook && d.book.valid();
    }
    check(ok, "order book drills");
    ok = true;
    for (int i = 0; i < 300; ++i) {
        const qp::FermiQuestion q = i % 2 == 0 ? qp::fermiFacts()[static_cast<std::size_t>(i / 2) % qp::fermiFacts().size()]
                                               : qp::generateFermiComputed(rng, 1 + i % 3);
        const auto d = qp::drillFromFermi(rng, q);
        ok = ok && validChoice(d) && d.explanation.find("Truth: ") != std::string::npos;
    }
    check(ok, "Fermi drills");

    qp::Random br(9);
    qp::BookQuestion b1 = qp::generateBookQuestion(br, qp::BookCategory::SpreadMid);
    qp::BookQuestion b2 = b1;
    b2.book.bids[0].size += 100;
    const auto k1 = qp::drillKey(qp::drillFromBook(b1));
    check(k1 == qp::drillKey(qp::drillFromBook(b1)) && k1.size() == 16, "drillKey is stable");
    check(k1 != qp::drillKey(qp::drillFromBook(b2)), "same text, different book, different key");
    qp::DrillItem k;
    k.game = "eighty";
    k.prompt = "12 \xC3\x97 7";
    check(qp::drillKey(k) == qp::drillKey(k) && qp::drillKey(k) != qp::drillKey(n), "keys differ by question");
}

void testWorkout()
{
    const auto a = qp::generateWorkout(20798);
    const auto b = qp::generateWorkout(20798);
    bool same = a.size() == b.size();
    for (std::size_t i = 0; same && i < a.size(); ++i)
        same = a[i].prompt == b[i].prompt && a[i].choices == b[i].choices && a[i].answer == b[i].answer
               && a[i].correct == b[i].correct;
    check(same, "a date gives the same workout");
    const auto c = qp::generateWorkout(20799);
    bool differs = false;
    for (std::size_t i = 0; i < a.size() && i < c.size(); ++i)
        differs = differs || a[i].prompt != c[i].prompt;
    check(differs, "the next day differs");
    check(qp::workoutLength() == 30 && a.size() == 30, "30 questions");

    const std::vector<int> counts = {10, 4, 4, 3, 3, 3, 3};
    const auto& sections = qp::workoutSections();
    check(sections.size() == counts.size(), "seven sections");
    std::size_t at = 0;
    bool layout = true;
    for (std::size_t s = 0; s < sections.size(); ++s) {
        layout = layout && sections[s].count == counts[s];
        for (int i = 0; i < counts[s] && at < a.size(); ++i, ++at)
            layout = layout && a[at].section == sections[s].name && a[at].game == sections[s].game;
    }
    check(layout, "sections in order, with their counts");

    auto tierOf = [](const qp::DrillItem& d) {
        for (int c2 = 0; c2 < qp::kOptionsCategoryCount && d.game == "options"; ++c2)
            if (d.topic == qp::optionsCategoryName(static_cast<qp::OptionsCategory>(c2)))
                return qp::optionsCategoryTier(static_cast<qp::OptionsCategory>(c2));
        for (int c2 = 0; c2 < qp::kBookCategoryCount && d.game == "orderbook"; ++c2)
            if (d.topic == qp::bookCategoryName(static_cast<qp::BookCategory>(c2)))
                return qp::bookCategoryTier(static_cast<qp::BookCategory>(c2));
        return 0;
    };
    auto valid = [&](const std::vector<qp::DrillItem>& w) {
        if (w.size() != 30)
            return false;
        std::vector<int> optionTiers, bookTiers;
        for (const qp::DrillItem& d : w) {
            if (d.prompt.empty())
                return false;
            switch (d.kind) {
            case qp::DrillKind::Choice:
                if (!validChoice(d))
                    return false;
                break;
            case qp::DrillKind::Integer:
                if (d.value != std::floor(d.value) || qp::gradeTyped(d, d.answer) != qp::DrillGrade::Correct)
                    return false;
                break;
            case qp::DrillKind::Estimate:
                if (!(d.loose >= d.tight && d.tight >= 0))
                    return false;
                break;
            }
            if (d.game == "options")
                optionTiers.push_back(tierOf(d));
            if (d.game == "orderbook")
                bookTiers.push_back(tierOf(d));
            if (d.game == "fermi" && std::find(d.choices.begin(), d.choices.end(), d.answer) == d.choices.end())
                return false;
        }
        return optionTiers == std::vector<int>({1, 2, 3}) && bookTiers == std::vector<int>({1, 2, 3});
    };
    bool allValid = true;
    for (int day = 20798; day < 20798 + 120; ++day)
        allValid = allValid && valid(qp::generateWorkout(day));
    check(allValid, "120 days of valid workouts");
    bool distinctSections = true;
    for (int day = 20798; day < 20798 + 120; ++day) {
        std::set<std::string> rules, prompts;
        for (const qp::DrillItem& d : qp::generateWorkout(day)) {
            if (d.game == "sequences")
                distinctSections = distinctSections && rules.insert(d.explanation).second;
            if (d.game == "probability")
                distinctSections = distinctSections && prompts.insert(d.prompt).second;
        }
        distinctSections = distinctSections && rules.size() == 4 && prompts.size() == 3;
    }
    check(distinctSections, "a workout's four sequences have different rules and its probability questions differ");
    qp::Random rng(31);
    bool practice = true;
    for (int i = 0; i < 20; ++i)
        practice = practice && valid(qp::generateWorkout(rng));
    check(practice, "practice workouts are valid");
    std::set<std::uint64_t> seeds;
    for (int s = 0; s < 7; ++s)
        seeds.insert(qp::workoutSeed(20798, s));
    check(seeds.size() == 7, "a seed per section");
    check(qp::workoutSeed(20798, 0) != qp::workoutSeed(20799, 0), "seeds change with the date");

    // The same workout with every compiler and standard library: a fingerprint of a few days' questions,
    // taken from a GCC/libstdc++ build and checked against Clang/libc++. A change here means the questions
    // changed (or a draw depends on something unspecified, such as the order function arguments are
    // evaluated in).
    std::uint64_t hash = 14695981039346656037ULL;
    const auto mix = [&hash](const std::string& text) {
        for (unsigned char c : text) {
            hash ^= c;
            hash *= 1099511628211ULL;
        }
        hash ^= 0x1f;
        hash *= 1099511628211ULL;
    };
    for (int day : {-1, 0, 20798, 20799, 21000}) {
        for (const qp::DrillItem& d : qp::generateWorkout(day)) {
            mix(qp::drillKey(d));
            mix(d.answer);
            for (const std::string& c : d.choices)
                mix(c);
        }
    }
    qp::Random practiceRng(12345);
    for (const qp::DrillItem& d : qp::generateWorkout(practiceRng))
        mix(qp::drillKey(d) + d.answer);
    if (hash != 0xfe27f0e674a6de1aULL)
        std::cout << "workout fingerprint " << std::hex << hash << std::dec << "\n";
    check(hash == 0xfe27f0e674a6de1aULL, "workouts are the same on every platform");
}

// ---- Round 6: varied question templates ----

// Evaluates the arithmetic the 80-in-8 questions show: numbers (with a/b fraction literals), × ÷ + −,
// parentheses, ² ³ and √. Returns nothing when the text is not a pure expression.
class ExprEval {
public:
    explicit ExprEval(const std::string& utf8)
    {
        for (std::size_t i = 0; i < utf8.size();) {
            auto at = [&](const char* m) { return utf8.compare(i, std::string(m).size(), m) == 0; };
            if (at("\xC3\x97")) { s_ += '*'; i += 2; }
            else if (at("\xC3\xB7")) { s_ += ':'; i += 2; }
            else if (at("\xE2\x88\x92")) { s_ += '-'; i += 3; }
            else if (at("\xC2\xB2")) { s_ += 'S'; i += 2; }
            else if (at("\xC2\xB3")) { s_ += 'C'; i += 2; }
            else if (at("\xE2\x88\x9A")) { s_ += 'R'; i += 3; }
            else if (utf8[i] == ' ') { ++i; }
            else { s_ += utf8[i]; ++i; }
        }
    }
    std::optional<qp::Rational> value()
    {
        ok_ = true;
        pos_ = 0;
        const qp::Rational v = expr();
        if (!ok_ || pos_ != s_.size())
            return std::nullopt;
        return v;
    }

private:
    char peek() const { return pos_ < s_.size() ? s_[pos_] : '\0'; }
    qp::Rational expr()
    {
        qp::Rational v = term();
        while (peek() == '+' || peek() == '-') {
            const char op = s_[pos_++];
            const qp::Rational r = term();
            v = op == '+' ? v + r : v - r;
        }
        return v;
    }
    qp::Rational term()
    {
        qp::Rational v = factor();
        while (peek() == '*' || peek() == ':') {
            const char op = s_[pos_++];
            const qp::Rational r = factor();
            if (op == ':' && r == qp::Rational(0)) {
                ok_ = false;
                return v;
            }
            v = op == '*' ? v * r : v / r;
        }
        return v;
    }
    qp::Rational factor()
    {
        if (peek() == '-') {
            ++pos_;
            return -factor();
        }
        if (peek() == 'R') {
            ++pos_;
            // A square root of a perfect square, or of a decimal one: √0.0144 = 0.12.
            const qp::Rational m = factor();
            const auto isqrt = [](long long v) {
                long long k = 0;
                while ((k + 1) * (k + 1) <= v)
                    ++k;
                return k * k == v ? k : -1;
            };
            const long long top = isqrt(m.num()), bottom = isqrt(m.den());
            if (top < 0 || bottom < 0) {
                ok_ = false;
                return qp::Rational(0);
            }
            return qp::Rational(top, bottom);
        }
        qp::Rational v = primary();
        while (peek() == 'S' || peek() == 'C') {
            const char p = s_[pos_++];
            v = p == 'S' ? v * v : v * v * v;
        }
        return v;
    }
    qp::Rational primary()
    {
        if (peek() == '(') {
            ++pos_;
            const qp::Rational v = expr();
            if (peek() != ')')
                ok_ = false;
            else
                ++pos_;
            return v;
        }
        std::string digits;
        while (std::isdigit(static_cast<unsigned char>(peek())) || peek() == '.')
            digits += s_[pos_++];
        auto v = qp::Rational::parse(digits);
        if (!v) {
            ok_ = false;
            return qp::Rational(0);
        }
        if (peek() == '/') {
            ++pos_;
            std::string den;
            while (std::isdigit(static_cast<unsigned char>(peek())))
                den += s_[pos_++];
            auto d = qp::Rational::parse(den);
            if (!d || *d == qp::Rational(0)) {
                ok_ = false;
                return qp::Rational(0);
            }
            return *v / *d;
        }
        return *v;
    }
    std::string s_;
    std::size_t pos_ = 0;
    bool ok_ = true;
};

std::optional<qp::Rational> evalText(const std::string& text)
{
    return ExprEval(text).value();
}

// The answer an 80-in-8 question's text implies, worked out independently.
std::optional<qp::Rational> eightyExpected(const qp::EightyQuestion& q)
{
    const std::string& t = q.text;
    auto split = [&](const std::string& sep) -> std::pair<std::string, std::string> {
        const std::size_t at = t.find(sep);
        if (at == std::string::npos)
            return {"", ""};
        return {t.substr(0, at), t.substr(at + sep.size())};
    };
    if (q.category == qp::EightyCategory::Percentages) {
        const qp::Rational hundred(100);
        switch (q.variant) {
        case 0:
        case 4: {
            auto [r, b] = split("% of ");
            auto rv = evalText(r), bv = evalText(b);
            if (rv && bv)
                return *rv * *bv / hundred;
            return std::nullopt;
        }
        case 1: {
            const bool up = t.find(" increased by ") != std::string::npos;
            auto [b, r] = split(up ? " increased by " : " decreased by ");
            if (r.empty() || r.back() != '%')
                return std::nullopt;
            auto bv = evalText(b), rv = evalText(r.substr(0, r.size() - 1));
            if (bv && rv)
                return *bv * (up ? hundred + *rv : hundred - *rv) / hundred;
            return std::nullopt;
        }
        case 2: {
            auto [p, b] = split(" is what % of ");
            if (b.empty() || b.back() != '?')
                return std::nullopt;
            auto pv = evalText(p), bv = evalText(b.substr(0, b.size() - 1));
            if (pv && bv)
                return *pv * hundred / *bv;
            return std::nullopt;
        }
        case 3: {
            auto [r, p] = split("% of what is ");
            if (p.empty() || p.back() != '?')
                return std::nullopt;
            auto rv = evalText(r), pv = evalText(p.substr(0, p.size() - 1));
            if (rv && pv)
                return *pv * hundred / *rv;
            return std::nullopt;
        }
        case 6: {
            auto [from, to] = split(" to ");
            const std::string lead = "Percentage change from ";
            if (from.compare(0, lead.size(), lead) != 0)
                return std::nullopt;
            auto fv = evalText(from.substr(lead.size())), tv = evalText(to);
            if (fv && tv)
                return (*tv - *fv) * hundred / *fv;
            return std::nullopt;
        }
        default: {
            const std::size_t first = t.find("% of ");
            const std::size_t second = t.find("% of ", first + 5);
            if (first == std::string::npos || second == std::string::npos)
                return std::nullopt;
            auto r1 = evalText(t.substr(0, first));
            auto r2 = evalText(t.substr(first + 5, second - first - 5));
            auto b = evalText(t.substr(second + 5));
            if (r1 && r2 && b)
                return *r1 * *r2 * *b / qp::Rational(10000);
            return std::nullopt;
        }
        }
    }
    const std::string decimalSuffix = " as a decimal";
    if (t.size() > decimalSuffix.size() && t.compare(t.size() - decimalSuffix.size(), decimalSuffix.size(), decimalSuffix) == 0)
        return evalText(t.substr(0, t.size() - decimalSuffix.size()));
    return evalText(t);
}

void testEightyVariants()
{
    qp::Random rng(806);
    check(evalText("3/4 + 0.5") == qp::Rational(5, 4) && evalText("12 \xC3\xB7 3/4") == qp::Rational(16)
              && evalText("\xE2\x88\x9A" "144") == qp::Rational(12) && evalText("(7 \xE2\x88\x92 9) \xC3\x97 3") == qp::Rational(-6)
              && evalText("2 \xE2\x88\x92 3 \xC3\x97 4") == qp::Rational(-10) && evalText("5\xC2\xB3") == qp::Rational(125)
              && evalText("\xE2\x88\x9A" "0.0144") == qp::Rational(3, 25),
          "the test evaluator works");
    for (int c = 0; c < qp::kEightyCategoryCount; ++c) {
        const auto category = static_cast<qp::EightyCategory>(c);
        for (int v = 0; v < qp::eightyVariantCount(category); ++v) {
            bool valid = true, recomputed = true, nonNegative = true;
            std::string example;
            for (int i = 0; i < 300; ++i) {
                const qp::EightyQuestion q = qp::generateEightyQuestion(rng, category, v);
                bool ok = q.variant == v && q.category == category && q.choices.size() == 5 && q.correct >= 0
                          && q.correct < 5 && q.choices[static_cast<std::size_t>(q.correct)] == q.answer
                          && q.answer.isTerminating() && q.answer.decimalPlaces() <= 4;
                for (std::size_t a = 0; ok && a < q.choices.size(); ++a)
                    for (std::size_t b = a + 1; b < q.choices.size(); ++b)
                        ok = ok && q.choices[a] != q.choices[b];
                const auto expected = eightyExpected(q);
                if (!ok)
                    valid = false;
                if (!expected || *expected != q.answer) {
                    recomputed = false;
                    example = q.text;
                }
                if ((category == qp::EightyCategory::Fractions || category == qp::EightyCategory::Squares)
                    && q.answer < qp::Rational(0))
                    nonNegative = false;
            }
            const std::string name = std::string(qp::eightyCategoryName(category)) + " v" + std::to_string(v);
            check(valid, "80 in 8 template is well formed: " + name);
            check(recomputed, "80 in 8 answer matches its text: " + name + " " + example);
            check(nonNegative, "fractions and squares are not negative: " + name);
        }
    }
    std::vector<std::vector<int>> seen(qp::kEightyCategoryCount);
    for (int c = 0; c < qp::kEightyCategoryCount; ++c)
        seen[static_cast<std::size_t>(c)].assign(static_cast<std::size_t>(qp::eightyVariantCount(static_cast<qp::EightyCategory>(c))), 0);
    bool spread = true, distinct = true, even = true;
    for (int paperNo = 0; paperNo < 50; ++paperNo) {
        const auto paper = qp::generateEightyPaper(rng);
        std::set<std::string> texts;
        std::vector<std::vector<int>> perPaper = seen;
        for (auto& row : perPaper)
            std::fill(row.begin(), row.end(), 0);
        std::vector<int> perCategory(qp::kEightyCategoryCount, 0);
        for (const auto& q : paper) {
            const auto c = static_cast<std::size_t>(q.category);
            ++perCategory[c];
            ++perPaper[c][static_cast<std::size_t>(q.variant)];
            ++seen[c][static_cast<std::size_t>(q.variant)];
            distinct = distinct && texts.insert(q.text).second;
        }
        for (std::size_t c = 0; c < perPaper.size(); ++c) {
            const int k = static_cast<int>(perPaper[c].size());
            const int limit = (10 + k - 1) / k;
            even = even && perCategory[c] == 10;
            for (int n : perPaper[c])
                spread = spread && n <= limit;
        }
    }
    bool everyVariant = true;
    for (const auto& row : seen)
        for (int n : row)
            everyVariant = everyVariant && n > 0;
    check(spread, "80 in 8 templates take turns within a paper");
    check(distinct, "no question repeats within an 80 in 8 paper");
    check(even, "still ten questions per category");
    check(everyVariant, "every 80 in 8 template comes up");
}

long long testDigitSum(long long v)
{
    long long sum = 0;
    for (long long x = std::llabs(v); x > 0; x /= 10)
        sum += x % 10;
    return sum;
}

void testSequenceKinds()
{
    qp::Random rng(2525);
    // Build a prime list independently of the sequence generator's lookup table.
    std::vector<long long> primes;
    for (int x = 2; x <= 100; ++x) {
        bool prime = true;
        for (int d = 2; d * d <= x; ++d)
            if (x % d == 0)
                prime = false;
        if (prime)
            primes.push_back(x);
    }
    check(qp::sequenceKindCount() == 30, "30 sequence rules");
    for (int kind = 0; kind < qp::sequenceKindCount(); ++kind) {
        bool ok = true, rule = true;
        for (int i = 0; i < 200; ++i) {
            const qp::SequencePuzzle p = qp::generateSequence(rng, kind);
            const auto& s = p.shown;
            const std::size_t n = s.size();
            bool good = p.kind == kind && n >= 6 && std::llabs(p.answer) < 100000;
            for (std::size_t k = 0; k < n; ++k)
                good = good && std::llabs(s[k]) < 100000 && (k == 0 || s[k] != s[k - 1]);
            rule = rule && !p.rule.empty();
            if (good) {
                const long long last = s.back(), diff = last - s[n - 2];
                const long long prevDiff = s[n - 2] - s[n - 3];
                switch (kind) {
                case 0: case 10: case 25:
                    good = p.answer - last == 2 * diff - prevDiff;
                    break;
                case 1: case 14: case 19:
                    good = (p.answer - last) * prevDiff == diff * diff;
                    break;
                case 2: good = p.answer == last + s[n - 2]; break;
                case 3: good = p.answer == 2 * s[n - 2] - s[n - 4]; break;
                case 4: good = p.answer - last == s[1] - s[0]; break;
                case 6: {
                    if (p.rule.find("primes") != std::string::npos) {
                        auto it = std::find(primes.begin(), primes.end(), diff);
                        good = it != primes.end() && ++it != primes.end() && p.answer == last + *it;
                    } else {
                        good = (p.answer - last) * prevDiff == diff * diff;
                    }
                    break;
                }
                case 7: good = p.answer == last + s[n - 2] + s[n - 3]; break;
                case 8: good = (p.answer - 1) == static_cast<long long>(n) * last; break;
                case 9: good = p.answer * s[n - 4] == s[n - 2] * s[n - 2]; break;
                case 11: good = p.answer - last == s[n - 2] + s[2] - s[1] - s[0]; break;
                case 12: good = s[0] != 0 && s[1] % s[0] == 0 && p.answer == s[n - 1] * (s[1] / s[0]); break;
                case 13: good = s[1] != 0 && s[0] % s[1] == 0 && p.answer * (s[0] / s[1]) == s[n - 1]; break;
                case 15: {
                    good = false;
                    for (std::size_t start = 0; start + n < primes.size(); ++start) {
                        for (int m : {1, 2}) {
                            const long long offset = s.front() - m * primes[start];
                            bool fits = true;
                            for (std::size_t j = 1; j < n; ++j)
                                fits = fits && s[j] == m * primes[start + j] + offset;
                            good = good || (fits && p.answer == m * primes[start + n] + offset);
                        }
                    }
                    break;
                }
                case 16: good = p.answer == s[n - 1] * static_cast<long long>(n + 1); break;
                case 18: good = p.answer == s[n - 1] + testDigitSum(s[n - 1]); break;
                case 21: good = p.answer == 2 * s[n - 1] + s[n - 2]; break;
                case 20: good = p.answer == 6 * s[n - 2]; break;
                case 22: {
                    bool factors = false;
                    for (long long m = 1; m < 50 && !factors; ++m)
                        factors = m * (m + 1) * (m + 2) == p.answer && (m - 1) * m * (m + 1) == last;
                    good = factors;
                    break;
                }
                case 5: case 17: case 23: {
                    // Shifted powers, sums of successive squares and constant third differences are all at most cubic.
                    std::vector<long long> d(s.begin(), s.end());
                    d.push_back(p.answer);
                    for (int level = 0; level < 4; ++level)
                        for (std::size_t k = 0; k + 1 < d.size() - static_cast<std::size_t>(level); ++k)
                            d[k] = d[k + 1] - d[k];
                    for (std::size_t k = 0; k + 4 < d.size(); ++k)
                        good = good && d[k] == 0;
                    break;
                }
                case 24: good = p.answer == (s[n - 1] % 2 == 0 ? s[n - 1] / 2 : 3 * s[n - 1] + 1); break;
                case 26: good = p.answer - s[n - 1] == s[n - 2] - s[n - 3] && s[n - 1] - s[n - 2] == s[n - 3] - s[n - 4]
                                && (s[1] - s[0]) * (s[2] - s[1]) < 0; break;
                case 27: {
                    long long sum = 0;
                    for (long long v : s)
                        sum += v;
                    good = p.answer == sum;
                    break;
                }
                case 28: {
                    // For a(n) = n bⁿ, the characteristic polynomial is (x - b)².
                    const long long base = s[0] == 2 || s[0] == 8 ? 2 : 3;
                    good = p.answer == 2 * base * last - base * base * s[n - 2];
                    break;
                }
                case 29: good = p.answer == s[n - 1] + 2 * s[n - 2]; break;
                default: good = false; break;
                }
            }
            ok = ok && good;
        }
        check(ok, "sequence rule gives usable puzzles with the right answer: kind " + std::to_string(kind));
        check(rule, "sequence rule is explained: kind " + std::to_string(kind));
    }
    std::set<int> seenKinds;
    bool distinct = true;
    for (int i = 0; i < 300; ++i) {
        const auto set = qp::generateSequenceSet(rng, 20);
        std::set<int> kinds;
        for (const auto& p : set) {
            distinct = distinct && kinds.insert(p.kind).second;
            seenKinds.insert(p.kind);
        }
    }
    check(distinct, "no rule twice in a set of 20");
    check(static_cast<int>(seenKinds.size()) == qp::sequenceKindCount(), "every rule comes up");
}

std::vector<long long> intsIn(const std::string& text)
{
    std::vector<long long> out;
    long long v = 0;
    bool in = false;
    for (char c : text) {
        if (c >= '0' && c <= '9') {
            v = v * 10 + (c - '0');
            in = true;
        } else if (in) {
            out.push_back(v);
            v = 0;
            in = false;
        }
    }
    if (in)
        out.push_back(v);
    return out;
}

bool has(const std::string& text, const std::string& part)
{
    return text.find(part) != std::string::npos;
}

// The interview questions (kinds 40 to 51), each worked out again by listing cases, stepping through the process or
// integrating, from nothing but the numbers in the text.
double interviewAnswer(const qp::ProbabilityQuestion& q, qp::Random& sim)
{
    const auto n = intsIn(q.text);
    const auto N = [&](std::size_t i) { return static_cast<int>(n.at(i)); };
    switch (q.kind) {
    case 40: {
        int hit = 0;
        for (int a = 1; a <= N(0); ++a)
            for (int b = 1; b <= N(0); ++b)
                for (int c = 1; c <= N(0); ++c)
                    hit += std::max({a, b, c}) == N(1) ? 1 : 0;
        return 100.0 * hit / (N(0) * N(0) * N(0));
    }
    case 41: {
        const std::function<long long(int, int)> rising = [&](int last, int left) -> long long {
            long long ways = left == 0 ? 1 : 0;
            for (int f = last + 1; left > 0 && f <= N(0); ++f)
                ways += rising(f, left - 1);
            return ways;
        };
        return 100.0 * static_cast<double>(rising(0, N(1))) / std::pow(N(0), N(1));
    }
    case 42: {
        double p = 0;
        for (int i = 0; i < 60000; ++i) {
            const double x = (i + 0.5) / 1000;
            p += (std::min(60.0, x + N(1)) - std::max(0.0, x - N(1))) / 60 / 60000;
        }
        return 100 * p;
    }
    case 43: {
        double e = 0;
        const bool marks = has(q.text, "marked");
        const double length = N(marks ? 1 : 0);
        for (int i = 0; i < 100000; ++i) {
            const double x = (i + 0.5) / 100000;
            e += marks ? std::pow(1 - x, N(0)) : has(q.text, "longer") ? std::max(x, 1 - x) : std::min(x, 1 - x);
        }
        return length * e / 100000;
    }
    case 44: {
        int red = 0, both = 0;
        for (int card = 0; card < N(0) + N(1); ++card)
            for (int side = 0; side < 2; ++side) {
                const bool twoRed = card < N(0);
                if (!twoRed && side == 1)
                    continue; // showing blue
                ++red;
                both += twoRed ? 1 : 0;
            }
        return 100.0 * both / red;
    }
    case 45: {
        const int sides = N(0), held = N(2);
        double change = 0;
        for (int f = 1; f <= sides; ++f)
            change += f == 1 ? -held : f;
        return change / sides;
    }
    case 46: {
        // First-step equations round the ring, iterated until they settle.
        std::vector<double> e(static_cast<std::size_t>(N(0)), 0.0);
        for (int sweep = 0; sweep < 4000; ++sweep)
            for (std::size_t i = 1; i < e.size(); ++i)
                e[i] = 1 + (e[i - 1] + e[(i + 1) % e.size()]) / 2;
        return e[static_cast<std::size_t>(N(1))];
    }
    case 47: {
        double weight = 0, total = 0, p = 1.0 / N(0);
        for (int k = 1; k < 200; ++k) {
            weight += p;
            total += k * p;
            p *= (N(0) / 2.0 - 1) / N(0);
        }
        return total / weight;
    }
    case 48: {
        const int seats = N(0);
        const int after = has(q.text, "last passenger but one") ? 1 : has(q.text, "last passenger") ? 0 : N(1);
        const int who = seats - 1 - after;
        int own = 0;
        const int trials = 40000;
        std::vector<int> freeSeats;
        for (int t = 0; t < trials; ++t) {
            // Seats still free, in any order; passenger i's own seat is i.
            freeSeats.resize(static_cast<std::size_t>(seats));
            for (int i = 0; i < seats; ++i)
                freeSeats[static_cast<std::size_t>(i)] = i;
            for (int i = 0; i <= who; ++i) {
                auto at = std::find(freeSeats.begin(), freeSeats.end(), i);
                if (i == who)
                    own += at != freeSeats.end() ? 1 : 0;
                if (i == 0 || at == freeSeats.end())
                    at = freeSeats.begin() + sim.uniformInt(0, static_cast<int>(freeSeats.size()) - 1);
                *at = freeSeats.back();
                freeSeats.pop_back();
            }
        }
        return 100.0 * own / trials;
    }
    case 49: {
        int wanted = 0;
        for (int card = 0; card < 52; ++card) {
            const int rank = card % 13, suit = card / 13; // ranks: 0 ace .. 10 J, 11 Q, 12 K; suits 0, 1 red
            wanted += has(q.text, "black ace") ? rank == 0 && suit > 1 : has(q.text, "picture") ? rank >= 10
                      : has(q.text, "red card") ? suit < 2 : has(q.text, "red king") ? rank == 12 && suit < 2 : suit == 3;
        }
        // Sum over i of the chance that the first i cards are all unwanted.
        double e = 0, none = 1;
        for (int i = 0; none > 0; ++i) {
            e += none;
            none *= static_cast<double>(52 - wanted - i) / (52 - i);
        }
        return e;
    }
    case 50: {
        const int all = N(0), part = has(q.text, "first roll and") ? 1 : N(1);
        double sx = 0, sy = 0, sxx = 0, syy = 0, sxy = 0;
        const int trials = 40000;
        for (int t = 0; t < trials; ++t) {
            double x = 0, y = 0;
            for (int i = 0; i < all; ++i) {
                const int f = sim.uniformInt(1, 6);
                x += i < part ? f : 0;
                y += f;
            }
            sx += x; sy += y; sxx += x * x; syy += y * y; sxy += x * y;
        }
        return (sxy / trials - sx * sy / trials / trials)
               / std::sqrt((sxx / trials - sx * sx / trials / trials) * (syy / trials - sy * sy / trials / trials));
    }
    default: {
        const std::function<double(int, int)> win = [&](int mine, int theirs) -> double {
            return mine == 0 ? 1 : theirs == 0 ? 0 : (win(mine - 1, theirs) + win(mine, theirs - 1)) / 2;
        };
        return 100 * win(N(0), N(1));
    }
    }
}

void testInterviewQuestions()
{
    qp::Random rng(909), sim(31);
    for (int kind = 40; kind < 52; ++kind) {
        const bool sampled = kind == 48 || kind == 50;
        bool ok = true;
        std::set<std::string> texts;
        for (int i = 0; ok && i < (sampled ? 8 : 60); ++i) {
            const auto q = qp::generateProbabilityQuestion(rng, kind);
            const double truth = interviewAnswer(q, sim);
            texts.insert(q.text);
            ok = std::abs(truth - q.answer) < (kind == 48 ? 1.2 : kind == 50 ? 0.02 : 0.005);
            if (!ok)
                std::cerr << q.text << " = " << q.answer << ", reworked " << truth << "\n";
        }
        check(ok, "interview question reworked from its text: kind " + std::to_string(kind));
        check(texts.size() >= (sampled ? 4u : 5u), "interview question varies: kind " + std::to_string(kind));
    }
}

void testProbabilityKinds()
{
    // Lenient estimates: a few concrete cases.
    {
        auto pq = [](double truth) {
            qp::ProbabilityQuestion q;
            q.answer = truth;
            q.percent = true;
            q.tight = std::max(5.0, 0.2 * truth);
            q.loose = std::max(10.0, 0.4 * truth);
            return q;
        };
        qp::Random r(1);
        // Find real estimate questions to be sure the generator uses these bands.
        bool bands = true;
        for (int i = 0; i < 400; ++i) {
            const auto q = qp::generateProbabilityQuestion(r, 20 + i % 20);
            const auto ref = pq(q.answer);
            if (q.percent)
                bands = bands && std::abs(q.tight - ref.tight) < 1e-9 && std::abs(q.loose - ref.loose) < 1e-9;
        }
        check(bands, "estimate questions use the lenient bands");
        const auto fifty = pq(50), eighty = pq(80), two = pq(2);
        check(qp::gradeEstimate(fifty, 40) == qp::EstimateGrade::Exact && qp::gradeEstimate(fifty, 60) == qp::EstimateGrade::Exact
                  && qp::gradeEstimate(fifty, 35) == qp::EstimateGrade::Close && qp::gradeEstimate(fifty, 25) == qp::EstimateGrade::Wrong,
              "truth 50%: 40 and 60 full marks, 35 half, 25 nothing");
        check(qp::gradeEstimate(eighty, 66) == qp::EstimateGrade::Exact, "truth 80%: 66 full marks");
        check(qp::gradeEstimate(two, 7) == qp::EstimateGrade::Exact && qp::gradeEstimate(two, 12) == qp::EstimateGrade::Close
                  && qp::gradeEstimate(two, 13) == qp::EstimateGrade::Wrong,
              "truth 2%: 7 full marks, 12 half, 13 nothing");
        qp::ProbabilityQuestion v;
        v.answer = 21.7;
        v.tight = std::max(0.05, 0.1 * 21.7);
        v.loose = std::max(0.15, 0.25 * 21.7);
        check(qp::gradeEstimate(v, 19.6) == qp::EstimateGrade::Exact && qp::gradeEstimate(v, 16.5) == qp::EstimateGrade::Close
                  && qp::gradeEstimate(v, 15) == qp::EstimateGrade::Wrong,
              "value 21.7: 19.6 full marks, 16.5 half, 15 nothing");
        // The Daily Workout grades with the question's own bands.
        bool drill = false;
        for (int i = 0; i < 200 && !drill; ++i) {
            const auto q = qp::generateProbabilityQuestion(r, 20 + i % 20);
            if (!q.percent || q.answer < 30)
                continue;
            const auto d = qp::drillFromProbability(q);
            drill = qp::gradeTyped(d, qp::formatDrillNumber(q.answer * 1.15)) == qp::DrillGrade::Correct
                    && qp::gradeTyped(d, qp::formatDrillNumber(q.answer * 0.7)) == qp::DrillGrade::Close;
        }
        check(drill, "workout estimates are graded leniently too");
    }

    qp::Random rng(4040);
    check(qp::probabilityKindCount() == 52, "52 probability kinds");
    for (int kind = 0; kind < qp::probabilityKindCount(); ++kind) {
        bool ok = true;
        for (int i = 0; i < 200; ++i) {
            const auto q = qp::generateProbabilityQuestion(rng, kind);
            ok = ok && q.kind == kind && q.estimate == (kind >= 20 && kind < 40) && !has(q.explanation, "^") && std::isfinite(q.answer) && !q.text.empty()
                 && !q.explanation.empty() && !q.topic.empty() && (!q.percent || (q.answer >= 0 && q.answer <= 100))
                 && q.tight > 0 && q.loose >= q.tight
                 && qp::gradeEstimate(q, q.answer) == qp::EstimateGrade::Exact
                 && qp::gradeEstimate(q, q.answer + (q.tight + q.loose) / 2) == qp::EstimateGrade::Close
                 && qp::gradeEstimate(q, q.answer + q.loose * 1.1 + 1) == qp::EstimateGrade::Wrong;
            const auto n = intsIn(q.text);
            switch (kind) {
            case 10: {
                int ways = 0;
                for (int a = 1; a <= 6; ++a)
                    for (int b = 1; b <= 6; ++b)
                        for (int c = 1; c <= 6; ++c)
                            ways += a + b + c == n.back() ? 1 : 0;
                ok = ok && std::abs(q.answer - ways / 2.16) < 1e-9;
                break;
            }
            case 12:
                if (has(q.text, "both are red"))
                    ok = ok && std::abs(q.answer - 100.0 * n[0] * (n[0] - 1) / ((n[0] + n[1]) * (n[0] + n[1] - 1))) < 1e-9;
                break;
            case 13:
                ok = ok && std::abs(q.answer - (n[0] + 1.0) * (2.0 * n[0] + 1) / 6) < 1e-9;
                break;
            case 14:
                ok = ok && std::abs(q.answer - static_cast<double>(n[0]) / (n[0] - n[1] + 1)) < 1e-9;
                break;
            case 33:
                ok = ok && std::abs(q.answer - n[0] * (n[0] - 1) / 2.0 / n[1]) < 1e-9;
                break;
            case 36: {
                const double w = std::pow(2.0, static_cast<double>(n[1]));
                ok = ok && std::abs(q.answer - 100.0 * w / (w + n[0] - 1)) < 1e-9;
                break;
            }
            default:
                break;
            }
        }
        check(ok, "probability kind is well formed and checks out: " + std::to_string(kind));
    }

    // Monte Carlo checks of some exact and estimate kinds, within 1.5 percentage points.
    auto simulate = [&](const qp::ProbabilityQuestion& q) -> double {
        const auto n = intsIn(q.text);
        qp::Random sim(77);
        const int trials = 20000;
        int hits = 0, counted = 0;
        for (int t = 0; t < trials; ++t) {
            switch (q.kind) {
            case 11: {
                const int a = sim.uniformInt(1, 6);
                const int b = sim.uniformInt(1, 6);
                if (a + b >= n[0]) {
                    ++counted;
                    hits += a == b ? 1 : 0;
                }
                break;
            }
            case 12: {
                std::vector<int> urn;
                for (long long i = 0; i < n[0]; ++i)
                    urn.push_back(1);
                for (long long i = 0; i < n[1]; ++i)
                    urn.push_back(0);
                sim.shuffle(urn.begin(), urn.end());
                ++counted;
                const bool bothRed = urn[0] == 1 && urn[1] == 1;
                const bool same = urn[0] == urn[1];
                hits += has(q.text, "both are red") ? bothRed : has(q.text, "one of each") ? !same : same;
                break;
            }
            case 15: {
                if (!has(q.text, "Given at least one"))
                    return -1;
                int heads = 0;
                for (long long i = 0; i < n[0]; ++i)
                    heads += sim.chance(0.5) ? 1 : 0;
                if (heads > 0) {
                    ++counted;
                    hits += heads == n[0] ? 1 : 0;
                }
                break;
            }
            case 16:
            case 38: {
                std::vector<int> deck(52);
                for (int i = 0; i < 52; ++i)
                    deck[static_cast<std::size_t>(i)] = i;
                sim.shuffle(deck.begin(), deck.end());
                const int k = static_cast<int>(n[0]);
                bool all = true;
                std::set<int> ranks;
                for (int i = 0; i < k; ++i) {
                    const int card = deck[static_cast<std::size_t>(i)];
                    const int rank = card % 13, suit = card / 13;
                    if (q.kind == 38)
                        all = all && ranks.insert(rank).second;
                    else if (has(q.text, "hearts"))
                        all = all && suit == 0;
                    else if (has(q.text, "red"))
                        all = all && suit < 2;
                    else
                        all = all && rank != 0;
                }
                ++counted;
                hits += all ? 1 : 0;
                break;
            }
            case 34: {
                int run = 0;
                bool got = false;
                for (long long i = 0; i < n[0]; ++i) {
                    run = sim.chance(0.5) ? run + 1 : 0;
                    got = got || run >= n[1];
                }
                ++counted;
                hits += got ? 1 : 0;
                break;
            }
            default:
                return -1;
            }
        }
        return counted > 0 ? 100.0 * hits / counted : -1;
    };
    for (int kind : {11, 12, 15, 16, 34, 38}) {
        bool ok = true, ran = false;
        for (int i = 0; i < 6; ++i) {
            const auto q = qp::generateProbabilityQuestion(rng, kind);
            const double est = simulate(q);
            if (est < 0)
                continue;
            ran = true;
            ok = ok && std::abs(est - q.answer) < 1.5;
        }
        check(ran && ok, "simulation agrees with the answer: kind " + std::to_string(kind));
    }

    testInterviewQuestions();

    std::set<int> all;
    bool distinct = true, halves = true;
    for (int i = 0; i < 500; ++i) {
        const auto set = qp::generateProbabilitySet(rng, 12);
        std::set<int> kinds;
        int estimates = 0;
        for (const auto& q : set) {
            distinct = distinct && kinds.insert(q.kind).second;
            all.insert(q.kind);
            estimates += q.estimate ? 1 : 0;
        }
        halves = halves && estimates == 6 && set.size() == 12;
    }
    check(distinct, "no probability kind twice in a set");
    check(halves, "six exact and six estimates");
    check(static_cast<int>(all.size()) == 52, "every probability kind comes up");
}

// The numbers in a text, in order: "−" (U+2212) before a digit makes it negative; "100-strike" reads 100.
std::vector<double> numsIn(const std::string& text)
{
    std::vector<double> out;
    for (std::size_t i = 0; i < text.size();) {
        bool negative = false;
        std::size_t j = i;
        if (text.compare(i, 3, "\xE2\x88\x92") == 0 && i + 3 < text.size() && std::isdigit(static_cast<unsigned char>(text[i + 3]))) {
            negative = true;
            j = i + 3;
        }
        if (std::isdigit(static_cast<unsigned char>(text[j]))) {
            std::size_t k = j;
            while (k < text.size() && (std::isdigit(static_cast<unsigned char>(text[k]))
                                       || (text[k] == '.' && k + 1 < text.size() && std::isdigit(static_cast<unsigned char>(text[k + 1])))))
                ++k;
            const double v = std::atof(text.substr(j, k - j).c_str());
            out.push_back(negative ? -v : v);
            i = k;
        } else {
            ++i;
        }
    }
    return out;
}

void testOptionsVariants()
{
    qp::Random rng(6060);
    const auto fmt = [](double v) { return qp::formatOptionsNumber(v); };
    const auto clamp = [](double v, double lo, double hi) { return std::min(hi, std::max(lo, v)); };
    for (int c = 0; c < qp::kOptionsCategoryCount; ++c) {
        const auto category = static_cast<qp::OptionsCategory>(c);
        for (int v = 0; v < qp::optionsVariantCount(category); ++v) {
            bool ok = true, recomputed = true;
            std::string example;
            for (int i = 0; i < 200; ++i) {
                const auto q = qp::generateOptionsQuestion(rng, category, v);
                bool good = q.variant == v && q.category == category && q.tier == qp::optionsCategoryTier(category)
                            && q.choices.size() == 5 && q.correct >= 0 && q.correct < 5
                            && q.choices[static_cast<std::size_t>(q.correct)] == q.answer && !q.text.empty() && !q.explanation.empty();
                for (std::size_t a = 0; a < q.choices.size(); ++a)
                    for (std::size_t b = a + 1; b < q.choices.size(); ++b)
                        good = good && q.choices[a] != q.choices[b];
                ok = ok && good;
                const auto x = numsIn(q.text);
                std::optional<double> expected;
                if (category == qp::OptionsCategory::Payoff && v == 4) // bought B, K call for c, stock S
                    expected = (x[3] - x[0]) - qp::callPayoff(x[3], x[1]) + x[2];
                if (category == qp::OptionsCategory::Payoff && v == 5) // bought B, K put for p, stock S
                    expected = (x[3] - x[0]) + qp::putPayoff(x[3], x[1]) - x[2];
                if (category == qp::OptionsCategory::Spreads && v < 16 && v % 4 == 3) {
                    // strikes and prices: legs (k1, p1, k2, p2), then the stock
                    const double low = std::min(x[0], x[2]), high = std::max(x[0], x[2]);
                    const double net = std::abs(x[1] - x[3]), w = high - low, s0 = x[4];
                    const int structure = v / 4;
                    const double inside = structure == 0 || structure == 2 ? clamp(s0 - low, 0, w) : clamp(high - s0, 0, w);
                    expected = structure < 2 ? inside - net : net - inside;
                }
                if (category == qp::OptionsCategory::Spreads && v == 18) // K−w, K, K+w, cost c, stock S
                    expected = std::max(0.0, (x[2] - x[1]) - std::abs(x[4] - x[1])) - x[3];
                if (category == qp::OptionsCategory::Straddles && v == 6) // K, call, put, stock
                    expected = x[1] + x[2] - std::abs(x[3] - x[0]);
                if (category == qp::OptionsCategory::StraddleRule && v == 2) // spot, vol
                    expected = x[0] * x[1] / 1600.0;
                if (category == qp::OptionsCategory::Delta && v == 5) // delta, gamma, move
                    expected = x[0] + x[1] * x[2];
                if (category == qp::OptionsCategory::Delta && v == 7)
                    expected = 2 * x[0] - 1;
                if (category == qp::OptionsCategory::Delta && v == 8) // count, d1, d2
                    expected = x[0] * (x[2] - x[1]);
                if (expected && fmt(*expected) != q.answer) {
                    recomputed = false;
                    example = q.text + " -> " + q.answer + " vs " + fmt(*expected);
                }
            }
            const std::string name = std::string(qp::optionsCategoryName(category)) + " v" + std::to_string(v);
            check(ok, "options template is well formed: " + name);
            check(recomputed, "options answer recomputed from its text: " + name + " " + example);
        }
    }
    bool tiers = true, distinctTemplates = true, distinctTexts = true;
    for (int p = 0; p < 50; ++p) {
        const auto paper = qp::generateOptionsPaper(rng);
        std::set<std::pair<int, int>> templates;
        std::set<std::string> texts;
        for (std::size_t i = 0; i < paper.size(); ++i) {
            tiers = tiers && paper[i].tier == (i < 6 ? 1 : i < 14 ? 2 : 3);
            distinctTemplates = distinctTemplates && templates.insert({static_cast<int>(paper[i].category), paper[i].variant}).second;
            distinctTexts = distinctTexts && texts.insert(paper[i].text).second;
        }
        tiers = tiers && paper.size() == 20;
    }
    check(tiers, "options papers keep their 6/8/6 tiers");
    check(distinctTemplates, "no options template twice in a paper");
    check(distinctTexts, "no options question twice in a paper");
}

// The number of lots in "... order for 1,200 lots" or "You buy 1,200 lots".
int lotsAfter(const std::string& text, const std::string& key)
{
    const std::size_t at = text.find(key);
    if (at == std::string::npos)
        return -1;
    std::string digits;
    for (std::size_t k = at + key.size(); k < text.size() && (std::isdigit(static_cast<unsigned char>(text[k])) || text[k] == ','); ++k)
        if (text[k] != ',')
            digits += text[k];
    return std::atoi(digits.c_str());
}

std::string oneDecimal(double v, const std::string& suffix)
{
    const long long r = std::llround(v * 10);
    return (r < 0 ? "\xE2\x88\x92" : "") + std::to_string(std::llabs(r) / 10) + "." + std::to_string(std::llabs(r) % 10) + suffix;
}

void testBookVariants()
{
    qp::Random rng(5050);
    for (int c = 0; c < qp::kBookCategoryCount; ++c) {
        const auto category = static_cast<qp::BookCategory>(c);
        for (int v = 0; v < qp::bookVariantCount(category); ++v) {
            bool ok = true, recomputed = true;
            std::string example;
            for (int i = 0; i < 200; ++i) {
                const auto q = qp::generateBookQuestion(rng, category, v);
                bool good = q.variant == v && q.category == category && q.tier == qp::bookCategoryTier(category) && q.book.valid()
                            && q.book.bids.size() == 4 && q.book.asks.size() == 4 && q.choices.size() == 5 && q.correct >= 0
                            && q.correct < 5 && q.choices[static_cast<std::size_t>(q.correct)] == q.answer && !q.explanation.empty();
                for (std::size_t a = 0; a < q.choices.size(); ++a)
                    for (std::size_t b = a + 1; b < q.choices.size(); ++b)
                        good = good && q.choices[a] != q.choices[b];
                ok = ok && good;
                std::optional<std::string> expected;
                const qp::OrderBook& b = q.book;
                const bool buy = q.text.find("BUY") != std::string::npos || q.text.rfind("You buy", 0) == 0;
                switch (category) {
                case qp::BookCategory::SpreadMid:
                    if (v == 4) {
                        const bool bids = q.text.find("bid") != std::string::npos;
                        expected = qp::formatCents((bids ? b.bids : b.asks)[1].price);
                    } else if (v == 5) {
                        const bool bids = q.text.find("bid at") != std::string::npos;
                        const auto& l = bids ? b.bids : b.asks;
                        expected = withThousands(l[0].size + l[1].size + l[2].size) + " lots";
                    } else if (v == 7) {
                        expected = oneDecimal(b.spread() / 2.0, "\xC2\xA2");
                    }
                    break;
                case qp::BookCategory::SingleEvent:
                    if (v >= 5) {
                        qp::OrderBook after = b;
                        good = q.events.size() == 1 && replayBookEvent(after, q.events[0]) && after.valid();
                        ok = ok && good;
                        if (!good)
                            break;
                        if (q.text.find("the mid price") != std::string::npos)
                            expected = qp::formatPrice(after.mid(), after.spread() % 2 == 0 ? 2 : 3);
                        else if (q.text.find("size at the best bid") != std::string::npos)
                            expected = withThousands(after.bids.front().size) + " lots";
                        else if (q.text.find("size at the best ask") != std::string::npos)
                            expected = withThousands(after.asks.front().size) + " lots";
                        else if (q.text.find("spread") != std::string::npos)
                            expected = std::to_string(after.spread()) + "\xC2\xA2";
                        else if (q.text.find("best bid") != std::string::npos)
                            expected = qp::formatCents(after.bestBid());
                        else
                            expected = qp::formatCents(after.bestAsk());
                    }
                    break;
                case qp::BookCategory::Sweep:
                    if (v == 4) {
                        const int qty = lotsAfter(q.text, "order for ");
                        const auto r = qp::sweep(b, buy ? qp::Side::Buy : qp::Side::Sell, qty);
                        const auto& l = buy ? b.asks : b.bids;
                        expected = withThousands(l[r.fills.size() - 1].size - r.fills.back().size) + " lots";
                    } else if (v == 6) {
                        const auto& l = buy ? b.asks : b.bids;
                        int total = 0;
                        for (const auto& level : l)
                            if (q.text.find(qp::formatCents(level.price) + " on any fill") != std::string::npos) {
                                for (const auto& upto : l) {
                                    total += upto.size;
                                    if (upto.price == level.price)
                                        break;
                                }
                            }
                        expected = withThousands(total) + " lots";
                    }
                    break;
                case qp::BookCategory::Microprice:
                    if (v == 3) {
                        qp::OrderBook after = b;
                        if (q.events.size() == 1 && replayBookEvent(after, q.events[0])) {
                            const double mp = qp::microprice(after);
                            expected = qp::formatPrice(mp, std::abs(mp * 10 - std::round(mp * 10)) < 1e-6 ? 3 : 4);
                        }
                    }
                    break;
                case qp::BookCategory::Tape: {
                    int buys = 0, volume = 0, up = 0;
                    std::vector<qp::TapePrint> bPrints;
                    for (std::size_t k = 0; k < q.tape.size(); ++k) {
                        volume += q.tape[k].size;
                        if (q.tape[k].buyerInitiated) {
                            buys += q.tape[k].size;
                            bPrints.push_back(q.tape[k]);
                        }
                        up += k > 0 && q.tape[k].price > q.tape[k - 1].price ? 1 : 0;
                    }
                    if (v == 3 && buys * 100 % volume == 0)
                        expected = std::to_string(buys * 100 / volume) + "%";
                    if (v == 4)
                        expected = qp::formatPrice(qp::tapeVwap(bPrints), 3);
                    if (v == 5)
                        expected = std::to_string(up);
                    break;
                }
                case qp::BookCategory::Slippage:
                    if (v == 4) {
                        const int qty = lotsAfter(q.text, q.text.rfind("You buy", 0) == 0 ? "You buy " : "You sell ");
                        const auto r = qp::sweep(b, buy ? qp::Side::Buy : qp::Side::Sell, qty);
                        expected = oneDecimal(2 * std::abs(r.vwap - b.mid()), "\xC2\xA2");
                    }
                    break;
                default:
                    break;
                }
                if (expected && *expected != q.answer) {
                    recomputed = false;
                    example = q.text + " -> " + q.answer + " vs " + *expected;
                }
            }
            const std::string name = std::string(qp::bookCategoryName(category)) + " v" + std::to_string(v);
            check(ok, "order book template is well formed: " + name);
            check(recomputed, "order book answer recomputed: " + name + " " + example);
        }
    }
    bool tiers = true, distinctTemplates = true;
    for (int p = 0; p < 50; ++p) {
        const auto paper = qp::generateBookPaper(rng);
        std::set<std::pair<int, int>> templates;
        for (std::size_t i = 0; i < paper.size(); ++i) {
            tiers = tiers && paper[i].tier == (i < 6 ? 1 : i < 14 ? 2 : 3);
            distinctTemplates = distinctTemplates && templates.insert({static_cast<int>(paper[i].category), paper[i].variant}).second;
        }
        tiers = tiers && paper.size() == 20;
    }
    check(tiers, "order book papers keep their 6/8/6 tiers");
    check(distinctTemplates, "no order book template twice in a paper");
}

// A VWAP that lands exactly between two 3-decimal labels (196.4275) shows one rounding as the answer; the other
// rounding must never be a wrong choice, or two choices would be right.
void testBookHalfwayChoices()
{
    qp::Random rng(4242);
    const auto value = [](std::string s) {
        std::string t;
        for (char c : s)
            if ((c >= '0' && c <= '9') || c == '.')
                t += c;
        return std::stod(t);
    };
    int halfway = 0;
    bool ok = true;
    for (int i = 0; i < 6000; ++i) {
        const bool tape = i % 2 == 1;
        const auto q = tape ? qp::generateBookQuestion(rng, qp::BookCategory::Tape, i % 4 == 1 ? 0 : 4)
                            : qp::generateBookQuestion(rng, qp::BookCategory::Sweep, 0);
        double exact = 0.0; // dollars
        if (!tape) {
            const std::size_t from = q.text.find("for ") + 4;
            const int qty = static_cast<int>(value(q.text.substr(from, q.text.find(" lots") - from)));
            const auto side = q.text.find("BUY") != std::string::npos ? qp::Side::Buy : qp::Side::Sell;
            exact = qp::sweep(q.book, side, qty).vwap / 100.0;
        } else if (i % 4 == 1) {
            exact = qp::tapeVwap(q.tape) / 100.0;
        } else {
            std::vector<qp::TapePrint> buys;
            for (const auto& t : q.tape)
                if (t.buyerInitiated)
                    buys.push_back(t);
            exact = qp::tapeVwap(buys) / 100.0;
        }
        const double scaled = exact * 1000.0;
        if (std::fabs(scaled - std::floor(scaled) - 0.5) < 1e-6)
            ++halfway;
        for (std::size_t k = 0; k < q.choices.size(); ++k)
            if (static_cast<int>(k) != q.correct && std::fabs(value(q.choices[k]) - exact) < 0.0005 + 1e-7)
                ok = false;
        if (std::fabs(value(q.answer) - exact) > 0.0005 + 1e-7)
            ok = false;
    }
    check(halfway > 0, "order book: some VWAPs land halfway between two labels");
    check(ok, "order book: no wrong choice is the other rounding of a halfway VWAP");
}

void testFermiKinds()
{
    qp::Random rng(3030);
    check(qp::fermiComputedKindCount(1) == 10 && qp::fermiComputedKindCount(2) == 11 && qp::fermiComputedKindCount(3) == 12,
          "10, 11 and 12 computed Fermi kinds");
    bool sawSeconds = false, sawBanana = false, sawMississippi = false, sawFullHouse = false, sawHhtt = false, saw365 = false;
    for (int tier = 1; tier <= 3; ++tier)
        for (int kind = 0; kind < qp::fermiComputedKindCount(tier); ++kind) {
            bool ok = true;
            for (int i = 0; i < 200; ++i) {
                const auto q = qp::generateFermiComputed(rng, tier, kind);
                ok = ok && q.kind == kind && q.tier == tier && q.computed && std::isfinite(q.truth) && q.truth >= 1 && q.truth < 1e14
                     && !q.prompt.empty() && !q.explanation.empty() && !q.category.empty();
                const auto n = intsIn(q.prompt);
                if (tier == 1 && kind == 5) {
                    ok = ok && q.truth == 31536000.0 * static_cast<double>(n[0]);
                    sawSeconds = true;
                }
                if (q.prompt == "Different arrangements of the letters of BANANA") {
                    ok = ok && q.truth == 60;
                    sawBanana = true;
                }
                if (q.prompt == "Different arrangements of the letters of MISSISSIPPI") {
                    ok = ok && q.truth == 34650;
                    sawMississippi = true;
                }
                if (q.prompt == "One in how many five-card hands is a full house?") {
                    ok = ok && std::abs(q.truth - 694.17) < 0.01;
                    sawFullHouse = true;
                }
                if (q.prompt == "Expected tosses of a fair coin until HHTT first appears") {
                    ok = ok && q.truth == 16;
                    sawHhtt = true;
                }
                if (tier == 3 && kind == 11 && n.size() >= 1 && n[0] == 365) {
                    ok = ok && q.truth == 23;
                    saw365 = true;
                }
            }
            check(ok, "computed Fermi kind is complete and in range: tier " + std::to_string(tier) + " kind " + std::to_string(kind));
        }
    check(sawSeconds && sawBanana && sawMississippi && sawFullHouse && sawHhtt && saw365, "Fermi exact values: seconds, BANANA, "
          "MISSISSIPPI, full house, HHTT, birthdays");
    bool distinct = true, facts = true;
    for (int p = 0; p < 200; ++p) {
        const auto paper = qp::generateFermiPaper(rng);
        distinct = distinct && paper[0].kind != paper[2].kind && paper[4].kind != paper[5].kind && paper[7].kind != paper[9].kind;
        facts = facts && !paper[1].computed && !paper[3].computed && !paper[6].computed && !paper[8].computed;
    }
    check(distinct, "two different computed kinds per tier");
    check(facts && qp::fermiFacts().size() == 44, "the 44 facts stay at 2, 4, 7 and 9");
}

void testBettingKinds()
{
    qp::Random rng(7070);
    std::set<int> kinds, wordings;
    std::vector<int> simulated(static_cast<std::size_t>(qp::betEventKindCount()), 0);
    bool simOk = true;
    std::string bad;
    for (int tier = 1; tier <= 3; ++tier)
        for (int i = 0; i < 5000; ++i) {
            const auto o = qp::generateBetOffer(rng, tier);
            kinds.insert(o.kind);
            if (o.kind == 0)
                wordings.insert(o.b);
            auto& n = simulated[static_cast<std::size_t>(o.kind)];
            if (o.kind != 0 && n < 3) {
                ++n;
                int wins = 0;
                const int trials = 20000;
                for (int t = 0; t < trials; ++t)
                    wins += qp::drawBetOutcome(o, rng) ? 1 : 0;
                if (std::abs(static_cast<double>(wins) / trials - o.p) >= 0.015) {
                    simOk = false;
                    bad = o.text;
                }
            }
        }
    check(static_cast<int>(kinds.size()) == qp::betEventKindCount(), "every kind of bet comes up (so each fits some payout)");
    check(static_cast<int>(wordings.size()) == qp::betTierOneWordings(), "every stated-chance wording comes up");
    check(simOk, "every kind of bet wins as often as its chance says: " + bad);
    bool rules = true;
    for (int g = 0; g < 300; ++g) {
        qp::BettingGame game;
        qp::Random r(static_cast<std::uint64_t>(g) + 500);
        game.start(r);
        std::set<int> seenWordings;
        std::vector<int> perKind(static_cast<std::size_t>(qp::betEventKindCount()), 0);
        for (const auto& o : game.offers()) {
            if (o.kind == 0)
                rules = rules && seenWordings.insert(o.b).second;
            else
                rules = rules && ++perKind[static_cast<std::size_t>(o.kind)] <= 2;
        }
    }
    check(rules, "per game: no stated-chance wording twice, no other event more than twice");
}

// Rebuilds a Quick Estimates problem's text from its operands, the way the generator should have written it.
std::string estimationTextFor(const qp::EstimationProblem& p)
{
    using K = qp::EstimationKind;
    const auto f = [](double v) { return qp::formatEstimationNumber(v); };
    const std::string times = " \xC3\x97 ", divide = " \xC3\xB7 ";
    const std::vector<double>& o = p.operands;
    static const char* const sup[10] = {"\xE2\x81\xB0", "\xC2\xB9", "\xC2\xB2", "\xC2\xB3", "\xE2\x81\xB4",
                                        "\xE2\x81\xB5", "\xE2\x81\xB6", "\xE2\x81\xB7", "\xE2\x81\xB8", "\xE2\x81\xB9"};
    switch (p.kind) {
    case K::Multiply:
    case K::DecimalTimes:
    case K::ThreeDigitProduct: return f(o[0]) + times + f(o[1]);
    case K::Divide:
    case K::LongDivision:
    case K::DivideByDecimal: return f(o[0]) + divide + f(o[1]);
    case K::PercentOf: return f(o[0]) + "% of " + f(o[1]);
    case K::RatioPercent: return f(o[0]) + " is what % of " + f(o[1]) + "?";
    case K::TripleProduct: return f(o[0]) + times + f(o[1]) + times + f(o[2]);
    case K::SquareRoot: return "\xE2\x88\x9A" + f(o[0]);
    case K::Mixed: return f(o[0]) + times + f(o[1]) + divide + f(o[2]);
    case K::Growth: {
        const int r = static_cast<int>(o[1]);
        std::string s = f(o[0]) + times + "1." + (r < 10 ? "0" : "") + std::to_string(r);
        for (char c : std::to_string(static_cast<int>(o[2])))
            s += sup[c - '0'];
        return s;
    }
    case K::BigProduct: return f(o[0]) + times + f(o[1]) + " (in millions)";
    }
    return "";
}

double estimationAnswerFor(const qp::EstimationProblem& p)
{
    using K = qp::EstimationKind;
    const std::vector<double>& o = p.operands;
    switch (p.kind) {
    case K::Multiply:
    case K::DecimalTimes:
    case K::ThreeDigitProduct: return o[0] * o[1];
    case K::Divide:
    case K::LongDivision:
    case K::DivideByDecimal: return o[0] / o[1];
    case K::PercentOf: return o[0] * o[1] / 100;
    case K::RatioPercent: return 100 * o[0] / o[1];
    case K::TripleProduct: return o[0] * o[1] * o[2];
    case K::SquareRoot: return std::sqrt(o[0]);
    case K::Mixed: return o[0] * o[1] / o[2];
    case K::Growth: return o[0] * std::pow(1 + o[1] / 100, o[2]);
    case K::BigProduct: return o[0] * o[1] / 1e6;
    }
    return 0;
}

void testEstimation()
{
    using qp::EstimationGrade;
    qp::Random rng(5150);
    for (int k = 0; k < qp::kEstimationKindCount; ++k) {
        const auto kind = static_cast<qp::EstimationKind>(k);
        bool finite = true, answers = true, texts = true, awkward = true, roots = true, tiers = true;
        std::string example;
        for (int i = 0; i < 500; ++i) {
            const qp::EstimationProblem p = qp::generateEstimationProblem(rng, kind);
            finite = finite && std::isfinite(p.answer) && p.answer > 0;
            const double expected = estimationAnswerFor(p);
            answers = answers && std::abs(expected - p.answer) <= 1e-9 * std::abs(expected);
            if (estimationTextFor(p) != p.text) {
                texts = false;
                example = p.text + " vs " + estimationTextFor(p);
            }
            // Whole-number operands (the Growth rate and years aside) are never multiples of ten.
            for (std::size_t j = 0; j < p.operands.size(); ++j) {
                const double v = p.operands[j];
                if (kind == qp::EstimationKind::Growth && j > 0)
                    continue;
                if (v == std::floor(v) && static_cast<long long>(v) % 10 == 0)
                    awkward = false;
            }
            if (kind == qp::EstimationKind::SquareRoot) {
                const long long n = static_cast<long long>(p.operands[0]);
                const long long r = static_cast<long long>(std::llround(std::sqrt(static_cast<double>(n))));
                roots = roots && r * r != n;
            }
            tiers = tiers && p.tier == qp::estimationKindTier(kind) && p.kind == kind && !p.tip.empty()
                    && p.percent == (kind == qp::EstimationKind::RatioPercent);
        }
        const std::string name = qp::estimationKindName(kind);
        check(finite, "estimation " + name + ": answers finite and positive");
        check(answers, "estimation " + name + ": answer from the operands");
        check(texts, "estimation " + name + ": text from the operands (" + example + ")");
        check(awkward, "estimation " + name + ": no round operands");
        check(roots, "estimation " + name + ": no perfect squares");
        check(tiers, "estimation " + name + ": tier, kind, tip and percent flag");
    }
    check(qp::estimationKindTier(qp::EstimationKind::PercentOf) == 1 && qp::estimationKindTier(qp::EstimationKind::SquareRoot) == 2
              && qp::estimationKindTier(qp::EstimationKind::Growth) == 3,
          "estimation tiers");

    check(qp::gradeEstimation(1000, 1049) == EstimationGrade::Right && qp::gradeEstimation(1000, 950) == EstimationGrade::Right,
          "within 5% is right");
    check(qp::gradeEstimation(1000, 1051) == EstimationGrade::Close && qp::gradeEstimation(1000, 1149) == EstimationGrade::Close,
          "within 15% is close");
    check(qp::gradeEstimation(1000, 1151) == EstimationGrade::Wrong && qp::gradeEstimation(1000, -1000) == EstimationGrade::Wrong,
          "beyond 15% is wrong");
    check(qp::estimationPoints(EstimationGrade::Right) == 1 && qp::estimationPoints(EstimationGrade::Close) == 0.5
              && qp::estimationPoints(EstimationGrade::Wrong) == 0,
          "estimation points");
    check(std::abs(qp::estimationError(200, 230) - 0.15) < 1e-12 && qp::estimationError(0, 1) == 1e9, "estimation error");
    check(qp::formatEstimationNumber(18283) == "18,283" && qp::formatEstimationNumber(0.4375) == "0.438"
              && qp::formatEstimationNumber(12.5) == "12.5" && qp::formatEstimationNumber(-3) == "\xE2\x88\x92" "3"
              && qp::formatEstimationNumber(1234567.4) == "1,234,567" && qp::formatEstimationNumber(999) == "999"
              && qp::formatEstimationNumber(2.5) == "2.5" && qp::formatEstimationNumber(0) == "0",
          "formatEstimationNumber");

    // A run: six tier-1 problems, eight tier-2, then tiers 2 and 3; no kind twice in a row, no text twice.
    const auto playRun = [](std::uint64_t seed) {
        qp::Random r(seed);
        qp::EstimationRun run;
        std::vector<qp::EstimationProblem> problems;
        for (int i = 0; i < 60; ++i)
            problems.push_back(run.next(r));
        return problems;
    };
    const auto problems = playRun(42);
    bool schedule = true, alternate = true, fresh = true;
    int third = 0;
    std::set<std::string> seen;
    for (std::size_t i = 0; i < problems.size(); ++i) {
        const int t = problems[i].tier;
        schedule = schedule && (i < 6 ? t == 1 : i < 14 ? t == 2 : t >= 2);
        third += i >= 14 && t == 3 ? 1 : 0;
        alternate = alternate && (i == 0 || problems[i].kind != problems[i - 1].kind);
        fresh = fresh && seen.insert(problems[i].text).second;
    }
    check(schedule && third > 10 && third < 46, "estimation run tier schedule");
    check(alternate, "estimation run never repeats a kind back to back");
    check(fresh, "estimation run never repeats a problem");
    const auto again = playRun(42);
    bool same = again.size() == problems.size();
    for (std::size_t i = 0; same && i < problems.size(); ++i)
        same = again[i].text == problems[i].text && again[i].answer == problems[i].answer;
    check(same, "estimation run is deterministic");

    // Into the mistake deck.
    qp::Random r2(77);
    const qp::EstimationProblem p = qp::generateEstimationProblem(r2, qp::EstimationKind::Multiply);
    const qp::DrillItem d = qp::drillFromEstimation(p);
    check(d.game == "estimates" && d.kind == qp::DrillKind::Estimate && d.value == p.answer
              && std::abs(d.tight - 0.05 * p.answer) < 1e-9 && std::abs(d.loose - 0.15 * p.answer) < 1e-9
              && d.prompt.find(p.text) != std::string::npos && !d.explanation.empty(),
          "drillFromEstimation");
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.6f", p.answer);
    std::snprintf(buf + 32, 32, "%.6f", 1.1 * p.answer);
    check(qp::gradeTyped(d, buf) == qp::DrillGrade::Correct && qp::gradeTyped(d, buf + 32) == qp::DrillGrade::Close,
          "estimation drill grades typed answers");
    qp::EstimationProblem ratio;
    ratio.kind = qp::EstimationKind::RatioPercent;
    ratio.text = "37 is what % of 100?";
    ratio.answer = 37;
    ratio.percent = true;
    const qp::DrillItem rd = qp::drillFromEstimation(ratio);
    check(rd.percent && qp::gradeTyped(rd, "37") == qp::DrillGrade::Correct && qp::gradeTyped(rd, "37%") == qp::DrillGrade::Correct
              && rd.answer == "37%",
          "percent estimation drill");
}

// The answer of a numeric Stats Sprint question worked out again from its data or parameters, and how far
// the rounded value may be from it. Nothing for text questions.
std::optional<std::pair<double, double>> statsExpected(const qp::StatsQuestion& q)
{
    using C = qp::StatsCategory;
    const std::vector<double>& p = q.params;
    const std::vector<double>& x = q.data;
    const auto tail = [](double k) { return k == 1 ? 16.0 : k == 2 ? 2.5 : 0.15; };
    const auto half = [](double k) { return k == 1 ? 34.0 : k == 2 ? 47.5 : 49.85; };
    const auto mean = [&]() { double s = 0; for (double v : x) s += v; return s / static_cast<double>(x.size()); };
    const auto squares = [&]() { const double m = mean(); double s = 0; for (double v : x) s += (v - m) * (v - m); return s; };
    const double fine = 0.0051, coarse = 0.051;
    const int v = q.variant;
    switch (q.category) {
    case C::Centre:
        if (v == 0) return std::make_pair(mean(), fine);
        if (v == 1) { std::vector<double> s = x; std::sort(s.begin(), s.end()); return std::make_pair((s[2] + s[3]) / 2, fine); }
        if (v == 2) return std::make_pair((8 * p[0] - p[1]) / 7, fine);
        return std::nullopt;
    case C::Spread:
        if (v == 0) return std::make_pair(squares() / 5, fine);
        if (v == 1) return std::make_pair(std::sqrt(squares() / 8), fine);
        if (v == 2) return std::make_pair(std::abs(p[1]) * p[0], fine);
        return std::make_pair(squares() / 4, fine);
    case C::Combining:
        if (v == 0) return std::make_pair(std::sqrt(p[0] * p[0] + p[1] * p[1]), fine);
        if (v == 1 || v == 4) return std::make_pair(std::sqrt(p[0] * p[0] + p[1] * p[1] + 2 * p[2] * p[0] * p[1]), coarse);
        if (v == 2) return std::make_pair(p[0] / std::sqrt(p[1]), fine);
        if (v == 3) return std::make_pair(p[0] * std::sqrt(p[1]), fine);
        return std::make_pair(std::sqrt(p[0] * p[1] * p[0] * p[1] + (1 - p[0]) * p[2] * (1 - p[0]) * p[2]), coarse);
    case C::Regression:
        if (v == 0) return std::make_pair(p[0] * p[2] / p[1], fine);
        if (v == 1) return std::make_pair(100 * p[0] * p[0], fine);
        if (v == 2) return std::make_pair(p[1] + p[2] * (p[3] - p[0]), fine);
        if (v == 3) return std::make_pair(p[1] * p[2] > 0 ? p[0] : -p[0], fine);
        if (v == 4) return std::make_pair(p[0] / p[1], fine);
        return std::make_pair(p[0] * p[1] * p[2], fine);
    case C::Normal:
        if (v == 0) return std::make_pair(tail(p[0]), fine);
        if (v == 1) return std::make_pair((p[2] - p[0]) / p[1], fine);
        if (v == 2) return std::make_pair(half(p[0]) + half(p[1]), fine);
        if (v == 3) return std::make_pair(p[0] + p[2] * p[1], fine);
        {
            const double z = (p[0] + p[2]) / std::sqrt(p[1] * p[1] + p[3] * p[3]);
            const double k = std::round(std::abs(z));
            if (std::abs(std::abs(z) - k) > 1e-9 || (k != 1 && k != 2))
                return std::make_pair(-1.0, 0.0);
            return std::make_pair(z > 0 ? 100 - tail(k) : tail(k), fine);
        }
    case C::Distributions:
        if (v == 0) return std::make_pair(p[2] > 0 ? p[0] * p[1] : p[0] * p[1] * (1 - p[1]), fine);
        if (v == 1) return std::make_pair(p[1] > 0 ? std::sqrt(p[0]) : p[0], fine);
        if (v == 2) return std::make_pair((p[1] - p[0]) * (p[1] - p[0]) / 12, fine);
        if (v == 3) return std::make_pair(60 / p[0], fine);
        return std::make_pair(p[1] > 0 ? p[0] - 1 : p[0], fine);
    case C::Sampling:
        if (v == 0) return std::make_pair(2 * p[0] / std::sqrt(p[1]), fine);
        if (v == 1) return std::make_pair((2 * p[0] / p[1]) * (2 * p[0] / p[1]), fine);
        if (v == 2) return std::make_pair(p[1] * p[1] * p[0], fine);
        if (v == 3) {
            // Reconstruct the responses. A stated poll percentage must represent a whole number of people.
            const int respondents = static_cast<int>(p[1]);
            const int yes = static_cast<int>(std::lround(p[0] * respondents));
            if (std::abs(yes - p[0] * respondents) > 1e-9)
                return std::make_pair(-1.0, 0.0);
            double sum = 0;
            for (int i = 0; i < respondents; ++i) {
                const double deviation = (i < yes ? 100.0 : 0.0) - 100 * p[0];
                sum += deviation * deviation;
            }
            return std::make_pair(std::sqrt(sum) / respondents, fine);
        }
        return std::make_pair((p[1] - p[0] / 2) / (std::sqrt(p[0]) / 2), fine);
    case C::TradingStats:
        if (v == 0 || v == 2) return std::make_pair(16 * p[0], fine);
        if (v == 1) return std::make_pair(p[0] / 16, fine);
        if (v == 3) return std::make_pair(2.24 * p[0], fine);
        if (v == 4) return std::make_pair(p[0] * p[1] / 100 / std::sqrt(12.0), coarse);
        if (v == 5) return std::make_pair(tail(p[0]), fine);
        return std::nullopt;
    }
    return std::nullopt;
}

bool endsWith(const std::string& s, const std::string& tail)
{
    return s.size() >= tail.size() && s.compare(s.size() - tail.size(), tail.size(), tail) == 0;
}

void testStatsSprint()
{
    qp::Random rng(2718);
    for (int c = 0; c < qp::kStatsCategoryCount; ++c) {
        const auto category = static_cast<qp::StatsCategory>(c);
        for (int v = 0; v < qp::statsVariantCount(category); ++v) {
            bool ok = true, suffixes = true, recomputed = true, shown = true, kinds = true;
            std::string example;
            for (int i = 0; i < 200; ++i) {
                const auto q = qp::generateStatsQuestion(rng, category, v);
                bool good = q.variant == v && q.category == category && q.tier == qp::statsCategoryTier(category)
                            && q.choices.size() == 5 && q.correct >= 0 && q.correct < 5
                            && q.choices[static_cast<std::size_t>(q.correct)] == q.answer && !q.text.empty() && !q.explanation.empty();
                for (std::size_t a = 0; good && a < q.choices.size(); ++a)
                    for (std::size_t b = a + 1; b < q.choices.size(); ++b)
                        good = good && q.choices[a] != q.choices[b];
                if (!good && example.empty())
                    example = q.text;
                ok = ok && good;
                const auto expected = statsExpected(q);
                if (category == qp::StatsCategory::Sampling && v == 3 && expected) {
                    const std::string result = " = " + qp::formatStatsNumber(expected->first) + ".";
                    shown = shown && q.explanation.find("percentage points") != std::string::npos
                                  && endsWith(q.explanation, result);
                }
                if (category == qp::StatsCategory::Sampling && v == 0)
                    shown = shown && endsWith(q.explanation, q.answer + ".");
                kinds = kinds && expected.has_value() == std::isfinite(q.value);
                if (std::isfinite(q.value)) {
                    suffixes = suffixes && q.answer == qp::formatStatsNumber(q.value) + q.suffix;
                    for (const std::string& choice : q.choices)
                        suffixes = suffixes && (q.suffix.empty() ? !endsWith(choice, "%") : endsWith(choice, q.suffix));
                }
                if (expected && std::abs(expected->first - q.value) > expected->second) {
                    recomputed = false;
                    example = q.text + " (" + q.answer + ")";
                }
                for (double d : q.data)
                    shown = shown && q.text.find(qp::formatStatsNumber(d)) != std::string::npos;
            }
            const std::string name = std::string(qp::statsCategoryName(category)) + " v" + std::to_string(v);
            check(ok, "stats " + name + ": five distinct choices, answer in place (" + example + ")");
            check(kinds, "stats " + name + ": numeric value exactly when the answer is a number");
            check(suffixes, "stats " + name + ": answer is the value, same suffix on every choice");
            check(recomputed, "stats " + name + ": answer recomputed from the data or parameters (" + example + ")");
            check(shown, "stats " + name + ": every data value is in the question");
        }
    }

    const auto paperOf = [](std::uint64_t seed) {
        qp::Random r(seed);
        return qp::generateStatsPaper(r, 20);
    };
    bool tiers = true, fresh = true;
    for (std::uint64_t seed = 1; seed <= 50; ++seed) {
        const auto paper = paperOf(seed);
        tiers = tiers && paper.size() == 20;
        std::set<std::string> texts;
        std::set<std::pair<int, int>> templates;
        for (std::size_t i = 0; i < paper.size(); ++i) {
            tiers = tiers && paper[i].tier == (i < 6 ? 1 : i < 14 ? 2 : 3);
            fresh = fresh && texts.insert(paper[i].text).second
                    && templates.insert({static_cast<int>(paper[i].category), paper[i].variant}).second;
        }
    }
    check(tiers, "stats paper: 6 / 8 / 6 by tier");
    check(fresh, "stats paper: no text or template twice");
    const auto a = paperOf(99), b = paperOf(99);
    bool same = a.size() == b.size();
    for (std::size_t i = 0; same && i < a.size(); ++i)
        same = a[i].text == b[i].text && a[i].choices == b[i].choices && a[i].correct == b[i].correct;
    check(same, "stats paper is deterministic");
    check(qp::formatStatsNumber(-2.5) == "\xE2\x88\x92" "2.5" && qp::formatStatsNumber(16) == "16" && qp::formatStatsNumber(0.149) == "0.15",
          "formatStatsNumber");

    const qp::DrillItem d = qp::drillFromStats(a[0]);
    check(d.game == "stats" && d.kind == qp::DrillKind::Choice && qp::gradeChoice(d, a[0].correct) == qp::DrillGrade::Correct
              && qp::gradeChoice(d, (a[0].correct + 1) % 5) == qp::DrillGrade::Wrong && d.choices == a[0].choices,
          "drillFromStats");
}

// Independent of predictAttribute: complete the grid with each candidate value and test the finished 3 × 3 grid
// against every rule written out directly. Returns how many values make the grid fit some rule.
std::vector<int> matrixBruteForce(const std::array<int, 9>& grid, int attribute)
{
    const bool count = attribute == 1, turn = attribute == 4;
    const int lo = count ? 1 : 0, domain = attribute == 0 ? 5 : attribute == 2 ? 3 : 4;
    std::vector<int> fits;
    for (int x = lo; x < lo + domain; ++x) {
        std::array<int, 9> g = grid;
        g[8] = x;
        const auto at = [&](int r, int c) { return g[static_cast<std::size_t>(r * 3 + c)]; };
        bool any = std::all_of(g.begin(), g.end(), [&](int v) { return v == g[0]; });
        bool rows = true, cols = true;
        for (int i = 0; i < 3; ++i) {
            rows = rows && at(i, 0) == at(i, 1) && at(i, 1) == at(i, 2);
            cols = cols && at(0, i) == at(1, i) && at(1, i) == at(2, i);
        }
        any = any || rows || cols;
        if (!turn) {
            // Latin: three different values, each once in every row and every column.
            std::set<int> vals(g.begin(), g.end());
            bool latin = vals.size() == 3;
            for (int i = 0; latin && i < 3; ++i) {
                latin = latin && std::set<int>{at(i, 0), at(i, 1), at(i, 2)}.size() == 3
                        && std::set<int>{at(0, i), at(1, i), at(2, i)}.size() == 3;
            }
            any = any || latin;
        }
        if (count || turn) {
            const auto diff = [&](int a, int b) { return turn ? ((b - a) % 4 + 4) % 4 : b - a; };
            bool rs = diff(at(0, 0), at(0, 1)) != 0, cs = diff(at(0, 0), at(1, 0)) != 0;
            for (int i = 0; i < 3; ++i)
                for (int k = 0; k < 2; ++k) {
                    rs = rs && diff(at(i, k), at(i, k + 1)) == diff(at(0, 0), at(0, 1));
                    cs = cs && diff(at(k, i), at(k + 1, i)) == diff(at(0, 0), at(1, 0));
                }
            any = any || rs || cs;
        }
        if (count) {
            bool rsum = true, csum = true;
            for (int i = 0; i < 3; ++i) {
                rsum = rsum && at(i, 2) == at(i, 0) + at(i, 1);
                csum = csum && at(2, i) == at(0, i) + at(1, i);
            }
            any = any || rsum || csum;
        }
        if (any)
            fits.push_back(x);
    }
    return fits;
}

void testMatrix()
{
    using qp::MatrixFigure;
    using qp::MatrixRule;
    const auto values = [](const std::array<MatrixFigure, 9>& cells, int a) {
        std::array<int, 9> v{};
        for (std::size_t i = 0; i < 9; ++i)
            v[i] = qp::matrixAttribute(cells[i], a);
        return v;
    };
    qp::Random rng(31337);
    for (int tier = 1; tier <= 4; ++tier) {
        bool brute = true, nearMiss = true;
        bool choicesOk = true, solved = true, varying = true, turning = true, domains = true, latin = true, explained = true;
        for (int i = 0; i < 300; ++i) {
            const qp::MatrixPuzzle p = qp::generateMatrixPuzzle(rng, tier);
            bool good = p.tier == tier && p.choices.size() == 5 && p.correct >= 0 && p.correct < 5
                        && p.choices[static_cast<std::size_t>(p.correct)] == p.cells[8];
            for (std::size_t a = 0; good && a < p.choices.size(); ++a)
                for (std::size_t b = a + 1; b < p.choices.size(); ++b)
                    good = good && p.choices[a] != p.choices[b];
            choicesOk = choicesOk && good;
            int changing = 0;
            for (int a = 0; a < qp::kMatrixAttributeCount; ++a) {
                const auto v = values(p.cells, a);
                std::array<int, 8> known{};
                std::copy(v.begin(), v.begin() + 8, known.begin());
                const std::vector<int> predicted = qp::predictAttribute(known, qp::matrixAttributeDomain(a), a);
                solved = solved && predicted.size() == 1 && predicted[0] == v[8];
                const std::vector<int> fits = matrixBruteForce(v, a);
                brute = brute && fits.size() == 1 && fits[0] == v[8];
                const bool constant = std::all_of(v.begin(), v.end(), [&](int x) { return x == v[0]; });
                changing += constant ? 0 : 1;
                const int lo = a == 1 ? 1 : 0;
                for (const auto& f : p.choices) {
                    const int x = qp::matrixAttribute(f, a);
                    domains = domains && x >= lo && x < lo + qp::matrixAttributeDomain(a);
                }
                for (int x : v)
                    domains = domains && x >= lo && x < lo + qp::matrixAttributeDomain(a);
                if (a == 4 && !constant) {
                    const auto shapes = values(p.cells, 0);
                    turning = turning && std::all_of(shapes.begin(), shapes.end(), [](int s) { return s == 2; });
                }
                if (p.rules[static_cast<std::size_t>(a)] == MatrixRule::Latin)
                    for (std::size_t k = 0; k < 3; ++k)
                        latin = latin && v[3 * k] != v[3 * k + 1] && v[3 * k + 1] != v[3 * k + 2] && v[3 * k] != v[3 * k + 2]
                                && v[k] != v[k + 3] && v[k + 3] != v[k + 6] && v[k] != v[k + 6];
                varying = varying && (p.rules[static_cast<std::size_t>(a)] == MatrixRule::Constant) == constant;
            }
            varying = varying && changing == tier;
            // Every wrong choice differs from the answer in exactly one attribute, so none can be ruled out at a glance
            // (the one exception allowed is the figure to the left of the gap).
            for (std::size_t c = 0; c < p.choices.size(); ++c) {
                if (static_cast<int>(c) == p.correct || p.choices[c] == p.cells[7])
                    continue;
                int differ = 0;
                for (int a = 0; a < qp::kMatrixAttributeCount; ++a)
                    differ += qp::matrixAttribute(p.choices[c], a) != qp::matrixAttribute(p.cells[8], a) ? 1 : 0;
                nearMiss = nearMiss && differ == 1;
            }
            explained = explained && static_cast<int>(p.explanation.size()) == tier + 1;
        }
        const std::string t = "matrix tier " + std::to_string(tier);
        check(choicesOk, t + ": five distinct choices, the answer in place");
        check(brute, t + ": brute force over every value finds exactly one that fits, the answer");
        check(nearMiss, t + ": wrong choices differ from the answer in one attribute");
        check(solved, t + ": every attribute has exactly one prediction, the answer's");
        check(varying, t + ": exactly `tier` attributes change, as the rules say");
        check(turning, t + ": only triangles turn");
        check(domains, t + ": values in range");
        check(latin, t + ": Latin rows and columns hold three different values");
        check(explained, t + ": one explanation line per rule and one for the rest");
    }

    // The solver, one family at a time (counts unless noted).
    const auto predict = [](std::array<int, 8> k, int attribute) {
        return qp::predictAttribute(k, qp::matrixAttributeDomain(attribute), attribute);
    };
    check(predict({1, 2, 3, 1, 2, 3, 1, 2}, 1) == std::vector<int>{3}, "matrix solver: rows 1 2 3 three times give 3 only");
    check(predict({2, 2, 2, 2, 2, 2, 2, 2}, 1) == std::vector<int>{2}, "matrix solver: constant");
    check(predict({0, 0, 0, 3, 3, 3, 1, 1}, 0) == std::vector<int>{1}, "matrix solver: same along each row");
    check(predict({0, 4, 2, 0, 4, 2, 0, 4}, 0) == std::vector<int>{2}, "matrix solver: same down each column");
    check(predict({0, 1, 2, 1, 2, 0, 2, 0}, 2) == std::vector<int>{1}, "matrix solver: Latin, s = +1");
    check(predict({0, 1, 2, 2, 0, 1, 1, 2}, 3) == std::vector<int>{0}, "matrix solver: Latin, s = -1");
    check(predict({1, 2, 3, 2, 3, 4, 1, 2}, 1) == std::vector<int>{3}, "matrix solver: steps along rows");
    check(predict({4, 4, 4, 3, 3, 3, 2, 2}, 1) == std::vector<int>{2}, "matrix solver: steps down columns");
    check(predict({1, 1, 2, 2, 1, 3, 1, 3}, 1) == std::vector<int>{4}, "matrix solver: row sums");
    check(predict({3, 0, 1, 1, 2, 3, 2, 3}, 4) == std::vector<int>{0}, "matrix solver: turning wraps round");
    check(predict({1, 2, 1, 3, 2, 1, 3, 4}, 1).empty(), "matrix solver: no rule fits");
    check(predict({1, 2, 1, 1, 1, 2, 2, 3}, 1) == std::vector<int>{3}, "matrix solver: column sums");
    check(qp::matrixPaperTiers(15) == std::array<int, 4>{2, 5, 5, 3}, "matrix paper: 2, 5, 5 and 3 puzzles a level");

    const auto paperOf = [](std::uint64_t seed) {
        qp::Random r(seed);
        return qp::generateMatrixPaper(r, 15);
    };
    bool levels = true, distinct = true;
    for (std::uint64_t seed = 1; seed <= 20; ++seed) {
        const auto paper = paperOf(seed);
        levels = levels && paper.size() == 15;
        std::set<std::vector<int>> grids;
        const int tierOf[15] = {1, 1, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 4, 4, 4};
        for (std::size_t i = 0; i < paper.size(); ++i) {
            levels = levels && paper[i].tier == tierOf[i];
            std::vector<int> key;
            for (const auto& f : paper[i].cells)
                for (int a = 0; a < qp::kMatrixAttributeCount; ++a)
                    key.push_back(qp::matrixAttribute(f, a));
            distinct = distinct && grids.insert(key).second;
        }
    }
    check(levels, "matrix paper: levels 1 to 4 in order");
    check(distinct, "matrix paper: no grid twice");
    const auto a = paperOf(7), b = paperOf(7);
    bool same = a.size() == b.size();
    for (std::size_t i = 0; same && i < a.size(); ++i)
        same = a[i].cells == b[i].cells && a[i].choices == b[i].choices && a[i].correct == b[i].correct;
    check(same, "matrix paper is deterministic");
    check(std::string(qp::matrixShapeName(3)) == "diamond", "matrix shape names");
}

void testWindowLayout()
{
    // 1920 × 1080 at 100% with a 48-pixel taskbar.
    const qp::WindowRect fullHd{0, 0, 1920, 1032};
    const qp::WindowRect r = qp::defaultWindowRect(fullHd);
    check(r.height == 908 && r.width == 581, "default window on 1080p is 581 × 908");
    check(r.x == (1920 - 581) / 2 && r.y == (1032 - 908) / 2, "default window is centred");
    // A short screen: the whole available height, at least 400 wide.
    const qp::WindowRect small = qp::defaultWindowRect({0, 0, 1366, 560});
    check(small.height == 560 && small.width == 400, "short screens get the full height");
    const qp::WindowRect offset = qp::defaultWindowRect({1920, 0, 2560, 1392});
    check(offset.x >= 1920 && offset.x + offset.width <= 1920 + 2560, "default window stays on its screen");

    check(std::abs(qp::autoZoom(1032) - 1.05) < 1e-9, "auto zoom 1.05 at 1080p");
    check(std::abs(qp::autoZoom(1392) - 1.40) < 1e-9, "auto zoom 1.40 at 1440p");
    check(std::abs(qp::autoZoom(728) - 1.0) < 1e-9, "auto zoom 1.0 at 768p");
    check(std::abs(qp::autoZoom(688) - 1.0) < 1e-9, "auto zoom 1.0 at 1080p with 150% scaling");
    check(std::abs(qp::autoZoom(3000) - 1.5) < 1e-9, "auto zoom stops at 1.5");

    check(std::abs(qp::clampZoom(0.5, 1032) - 0.8) < 1e-9, "zoom at least 0.8");
    check(std::abs(qp::clampZoom(2.0, 1392) - 1.5) < 1e-9, "zoom at most 1.5");
    check(std::abs(qp::clampZoom(1.5, 688) - 688 / 560.0) < 1e-9, "zoom keeps 560 logical pixels on short screens");

    check(std::abs(qp::stepZoom(1.0, 1) - 1.1) < 1e-9, "step up from 1.0");
    check(std::abs(qp::stepZoom(1.05, 1) - 1.1) < 1e-9, "step up from 1.05");
    check(std::abs(qp::stepZoom(1.05, -1) - 1.0) < 1e-9, "step down from 1.05");
    check(std::abs(qp::stepZoom(1.1, -1) - 1.0) < 1e-9, "step down from 1.1");
    check(std::abs(qp::stepZoom(1.5, 1) - 1.5) < 1e-9, "no step above 1.5");
    check(std::abs(qp::stepZoom(0.8, -1) - 0.8) < 1e-9, "no step below 0.8");

    const std::vector<qp::WindowRect> screens{{0, 0, 1920, 1032}, {1920, 0, 1280, 1024}};
    check(qp::titleBarVisible({100, 100, 500, 800}, screens), "window on screen");
    check(qp::titleBarVisible({3000, 10, 500, 800}, screens), "window on the second screen");
    check(!qp::titleBarVisible({-5000, -5000, 500, 800}, screens), "window far off screen");
    check(!qp::titleBarVisible({100, -20, 500, 800}, screens), "title bar above the screen");
    check(!qp::titleBarVisible({1820, 1020, 500, 800}, screens), "title bar barely on screen");
    check(qp::titleBarVisible({-380, 10, 500, 800}, screens), "120 pixels of title bar is enough");
}

long long bruteChoose(int n, int k)
{
    long long count = 0;
    for (int mask = 0; mask < (1 << n); ++mask) {
        int bits = 0;
        for (int i = 0; i < n; ++i)
            bits += (mask >> i) & 1;
        count += bits == k ? 1 : 0;
    }
    return count;
}

long long brutePaths(int a, int b)
{
    std::vector<std::vector<long long>> ways(static_cast<std::size_t>(a + 1), std::vector<long long>(static_cast<std::size_t>(b + 1), 0));
    for (int x = 0; x <= a; ++x)
        for (int y = 0; y <= b; ++y)
            ways[static_cast<std::size_t>(x)][static_cast<std::size_t>(y)] = (x == 0 || y == 0) ? 1
                : ways[static_cast<std::size_t>(x - 1)][static_cast<std::size_t>(y)] + ways[static_cast<std::size_t>(x)][static_cast<std::size_t>(y - 1)];
    return ways[static_cast<std::size_t>(a)][static_cast<std::size_t>(b)];
}

// Ways to share n identical items among k people, each getting at least `least`.
long long bruteShare(int n, int k, int least)
{
    if (k == 1)
        return n >= least ? 1 : 0;
    long long total = 0;
    for (int first = least; first <= n; ++first)
        total += bruteShare(n - first, k - 1, least);
    return total;
}

std::string countText(long long v)
{
    return std::to_string(v);
}

long long brutePermutations(int n, const std::function<bool(const std::vector<int>&)>& keep)
{
    std::vector<int> p(static_cast<std::size_t>(n));
    for (int i = 0; i < n; ++i)
        p[static_cast<std::size_t>(i)] = i;
    long long count = 0;
    do {
        count += keep(p) ? 1 : 0;
    } while (std::next_permutation(p.begin(), p.end()));
    return count;
}

long long bruteCounting(const qp::CountingQuestion& q)
{
    const auto& v = q.params;
    auto P = [&](std::size_t i) { return static_cast<int>(v[i]); };
    switch (q.kind) {
    case qp::CountingKind::Arrange:
        return brutePermutations(P(0), [](const std::vector<int>&) { return true; });
    case qp::CountingKind::PermK: {
        // Ordered k-tuples of distinct runners.
        const int n = P(0), k = P(1);
        long long count = 0;
        for (int a = 0; a < n; ++a)
            for (int b = 0; b < n; ++b)
                for (int c = 0; c < (k == 3 ? n : 1); ++c)
                    count += (a != b && (k == 2 || (c != a && c != b))) ? 1 : 0;
        return count;
    }
    case qp::CountingKind::Choose:
        return bruteChoose(P(0), P(1));
    case qp::CountingKind::Handshakes: {
        const int n = P(0);
        long long count = 0;
        const bool diagonals = q.text.find("diagonals") != std::string::npos;
        for (int a = 0; a < n; ++a)
            for (int b = a + 1; b < n; ++b) {
                const bool neighbours = b == a + 1 || (a == 0 && b == n - 1);
                count += diagonals && neighbours ? 0 : 1;
            }
        return count;
    }
    case qp::CountingKind::TwoDice: {
        long long count = 0;
        for (int a = 1; a <= 6; ++a)
            for (int b = 1; b <= 6; ++b)
                count += a + b == P(0) ? 1 : 0;
        return count;
    }
    case qp::CountingKind::Repeats: {
        const std::string marker = "letters of ";
        const auto at = q.text.find(marker);
        std::string word = q.text.substr(at + marker.size());
        word.pop_back(); // "?"
        std::sort(word.begin(), word.end());
        long long count = 0;
        do {
            ++count;
        } while (std::next_permutation(word.begin(), word.end()));
        return count;
    }
    case qp::CountingKind::Circular: {
        // Seatings with person 0 in seat 0 stand for each rotation class.
        return brutePermutations(P(0), [](const std::vector<int>& p) { return p[0] == 0; });
    }
    case qp::CountingKind::GridPaths:
        return brutePaths(P(0), P(1));
    case qp::CountingKind::StarsBars:
        return bruteShare(P(0), P(1), q.text.find("at least one") != std::string::npos ? 1 : 0);
    case qp::CountingKind::DivisibleBy: {
        long long count = 0;
        for (int i = 1; i <= P(0); ++i)
            count += (i % P(1) == 0 || i % P(2) == 0) ? 1 : 0;
        return count;
    }
    case qp::CountingKind::Committee: {
        const int m = P(0), w = P(1), k = P(2);
        long long count = 0;
        for (int mask = 0; mask < (1 << (m + w)); ++mask) {
            int bits = 0, women = 0;
            for (int i = 0; i < m + w; ++i) {
                bits += (mask >> i) & 1;
                women += i >= m ? (mask >> i) & 1 : 0;
            }
            count += bits == k && women > 0 ? 1 : 0;
        }
        return count;
    }
    case qp::CountingKind::Derangement:
        return brutePermutations(P(0), [](const std::vector<int>& p) {
            for (std::size_t i = 0; i < p.size(); ++i)
                if (p[i] == static_cast<int>(i))
                    return false;
            return true;
        });
    case qp::CountingKind::NoAdjacent: {
        const int n = P(0), k = P(1);
        long long count = 0;
        for (int mask = 0; mask < (1 << n); ++mask) {
            int bits = 0;
            for (int i = 0; i < n; ++i)
                bits += (mask >> i) & 1;
            count += bits == k && (mask & (mask >> 1)) == 0 ? 1 : 0;
        }
        return count;
    }
    case qp::CountingKind::PathsVia:
        return brutePaths(P(2), P(3)) * brutePaths(P(0) - P(2), P(1) - P(3));
    case qp::CountingKind::ThreeDice: {
        long long count = 0;
        for (int a = 1; a <= 6; ++a)
            for (int b = 1; b <= 6; ++b)
                for (int c = 1; c <= 6; ++c)
                    count += a + b + c == P(0) ? 1 : 0;
        return count;
    }
    case qp::CountingKind::Together:
        return brutePermutations(P(0), [](const std::vector<int>& p) {
            for (std::size_t i = 0; i + 1 < p.size(); ++i)
                if (p[i] + p[i + 1] == 1) // people 0 and 1 side by side
                    return true;
            return false;
        });
    case qp::CountingKind::Couples: {
        // Persons 2i and 2i + 1 are partners.
        long long count = 0;
        for (int a = 0; a < 2 * P(0); ++a)
            for (int b = a + 1; b < 2 * P(0); ++b)
                count += a / 2 != b / 2 ? 1 : 0;
        return count;
    }
    case qp::CountingKind::Rectangles: {
        long long count = 0;
        for (int width = 1; width <= P(0); ++width)
            for (int height = 1; height <= P(1); ++height)
                for (int x = 0; x + width <= P(0); ++x)
                    for (int y = 0; y + height <= P(1); ++y)
                        ++count;
        return count;
    }
    case qp::CountingKind::DifferentDigits:
    case qp::CountingKind::HasDigit: {
        long long lo = 1;
        for (int i = 1; i < P(0); ++i)
            lo *= 10;
        long long count = 0;
        for (long long n = lo; n < 10 * lo; ++n) {
            const std::string digits = std::to_string(n);
            count += q.kind == qp::CountingKind::HasDigit
                         ? digits.find(static_cast<char>('0' + P(1))) != std::string::npos
                         : std::set<char>(digits.begin(), digits.end()).size() == digits.size();
        }
        return count;
    }
    case qp::CountingKind::Pairings: {
        // Match the lowest person left with each of the others in turn.
        const std::function<long long(int)> split = [&](int left) -> long long {
            if (left == 0)
                return 1;
            int first = 0;
            while (!((left >> first) & 1))
                ++first;
            long long count = 0;
            for (int other = first + 1; other < P(0); ++other)
                if ((left >> other) & 1)
                    count += split(left & ~(1 << first) & ~(1 << other));
            return count;
        };
        return split((1 << P(0)) - 1);
    }
    case qp::CountingKind::EveryoneGets: {
        long long all = 1, count = 0;
        for (int i = 0; i < P(0); ++i)
            all *= 3;
        for (long long code = 0; code < all; ++code) {
            int seen = 0;
            for (long long c = code, i = 0; i < P(0); ++i, c /= 3)
                seen |= 1 << (c % 3);
            count += seen == 7 ? 1 : 0;
        }
        return count;
    }
    }
    return -1;
}

void testCounting()
{
    qp::Random rng(5);
    std::set<std::string> names;
    for (int k = 0; k < qp::kCountingKindCount; ++k) {
        const auto kind = static_cast<qp::CountingKind>(k);
        names.insert(qp::countingKindName(kind));
        bool allRight = true, allShown = true, tiersRight = true, positive = true;
        for (int i = 0; i < 300; ++i) {
            const qp::CountingQuestion q = qp::generateCountingQuestion(rng, kind);
            allRight = allRight && bruteCounting(q) == q.answer;
            tiersRight = tiersRight && q.tier == qp::countingKindTier(kind) && q.kind == kind;
            positive = positive && q.answer > 0 && q.answer <= 100000000 && !q.explanation.empty() && !has(q.explanation, "^");
            for (long long p : q.params)
                allShown = allShown && q.text.find(countText(p)) != std::string::npos;
            if (!allRight) {
                std::cerr << q.text << " = " << q.answer << " (brute " << bruteCounting(q) << ")\n";
                break;
            }
        }
        const std::string name = qp::countingKindName(kind);
        check(allRight, "counting answer matches brute force: " + name);
        check(tiersRight, "counting tier: " + name);
        check(positive, "counting answer positive and explained: " + name);
        check(allShown, "counting text shows its numbers: " + name);
    }
    check(static_cast<int>(names.size()) == qp::kCountingKindCount, "counting kinds have distinct names");
    check(qp::countingKindTier(qp::CountingKind::TwoDice) == 1 && qp::countingKindTier(qp::CountingKind::Repeats) == 2
              && qp::countingKindTier(qp::CountingKind::Together) == 3,
          "counting tiers 1 to 3");
    check(qp::formatCount(34650) == "34,650" && qp::formatCount(120) == "120" && qp::formatCount(1000000) == "1,000,000",
          "counts with thousands commas");

    for (int i = 0; i < 200; ++i) {
        const auto paper = qp::generateCountingPaper(rng, 15);
        bool shape = paper.size() == 15;
        std::set<int> kinds;
        std::set<std::string> texts;
        for (std::size_t j = 0; j < paper.size(); ++j) {
            shape = shape && paper[j].tier == static_cast<int>(j / 5) + 1;
            kinds.insert(static_cast<int>(paper[j].kind));
            texts.insert(paper[j].text);
        }
        check(shape, "counting paper: five per tier, easiest first");
        check(kinds.size() == 15 && texts.size() == 15, "counting paper: no repeated kind or text");
    }

    qp::Random a(11), b(11);
    const auto pa = qp::generateCountingPaper(a);
    const auto pb = qp::generateCountingPaper(b);
    bool same = pa.size() == pb.size();
    for (std::size_t i = 0; same && i < pa.size(); ++i)
        same = pa[i].text == pb[i].text && pa[i].answer == pb[i].answer;
    check(same, "counting paper is deterministic");

    const qp::DrillItem d = qp::drillFromCounting(pa[0]);
    check(d.kind == qp::DrillKind::Integer && d.game == "counting", "counting drill is an integer item");
    check(qp::gradeTyped(d, std::to_string(pa[0].answer)) == qp::DrillGrade::Correct, "counting drill: right answer");
    check(qp::gradeTyped(d, std::to_string(pa[0].answer + 1)) == qp::DrillGrade::Wrong, "counting drill: wrong answer");
}

void testPosition()
{
    // Buy phrasings by hand: buy, lift the offer, your bid is hit, you're given.
    const int sides[qp::kPositionPhrasingCount] = {1, -1, 1, -1, 1, -1, 1, -1};
    bool sidesRight = true;
    for (int i = 0; i < qp::kPositionPhrasingCount; ++i)
        sidesRight = sidesRight && qp::positionPhrasingSide(i) == sides[i];
    check(sidesRight, "position phrasing sides");
    check(qp::positionFillText(3, 4, 101) == "You hit the 101 bid for 4", "hit the bid text");
    check(qp::positionFillText(6, 5, 102) == "You're given on 5 at 102", "given text");

    qp::Random rng(21);
    for (int tier = 1; tier <= 3; ++tier) {
        const int lo = tier <= 2 ? 0 : 2;
        const int hi = tier == 1 ? 1 : tier == 2 ? 5 : 7;
        const std::size_t count = tier == 1 ? 5 : tier == 2 ? 7 : 9;
        const int maxQty = tier == 1 ? 5 : tier == 2 ? 9 : 20;
        bool sums = true, texts = true, phrasings = true, counts = true, drift = true, bounds = true, explained = true;
        for (int i = 0; i < 300; ++i) {
            const qp::PositionRound r = qp::generatePositionRound(rng, tier);
            long long position = 0, cash = 0;
            counts = counts && r.fills.size() == count && r.tier == tier;
            for (std::size_t j = 0; j < r.fills.size(); ++j) {
                const qp::PositionFill& f = r.fills[j];
                position += sides[f.phrasing] * f.qty;
                cash -= static_cast<long long>(sides[f.phrasing]) * f.qty * f.price;
                texts = texts && f.text == qp::positionFillText(f.phrasing, f.qty, f.price)
                        && f.side == sides[f.phrasing];
                phrasings = phrasings && f.phrasing >= lo && f.phrasing <= hi && f.qty >= 1 && f.qty <= maxQty;
                if (j > 0)
                    drift = drift && std::abs(f.price - r.fills[j - 1].price) <= 2;
            }
            sums = sums && position == r.position && cash == r.cash && r.pnl == position * r.mark + cash;
            drift = drift && std::abs(r.mark - r.fills.back().price) <= 3;
            bounds = bounds && std::abs(r.position) <= 40 && (tier != 1 || r.position != 0);
            explained = explained && r.explanation.find(qp::formatPnl(r.pnl)) != std::string::npos;
        }
        const std::string t = " (tier " + std::to_string(tier) + ")";
        check(sums, "position, cash and P&L add up" + t);
        check(texts, "fill text matches its phrasing" + t);
        check(phrasings, "phrasings and sizes within the tier" + t);
        check(counts, "fill count for the tier" + t);
        check(drift, "prices drift by at most 2, mark within 3" + t);
        check(bounds, "position within 40, never flat at tier 1" + t);
        check(explained, "explanation ends with the P&L" + t);
    }

    const auto game = qp::generatePositionGame(rng);
    bool tiers = game.size() == 8;
    const int want[8] = {1, 1, 1, 2, 2, 2, 3, 3};
    for (std::size_t i = 0; tiers && i < game.size(); ++i)
        tiers = game[i].tier == want[i];
    check(tiers, "position game tiers 1,1,1,2,2,2,3,3");

    check(qp::gradePositionPnl(18, 18) == 2, "P&L exact scores 2");
    check(qp::gradePositionPnl(100, 105) == 1 && qp::gradePositionPnl(100, 106) == 0, "P&L within 5%");
    check(qp::gradePositionPnl(10, 12) == 1 && qp::gradePositionPnl(10, 13) == 0, "P&L within $2");
    check(qp::gradePositionPnl(-100, -95) == 1 && qp::gradePositionPnl(-100, 100) == 0, "negative P&L graded");
    check(qp::formatPnl(-502) == "\xE2\x88\x92$502", "P&L minus");
    check(qp::formatPnl(18) == "+$18" && qp::formatPnl(0) == "$0" && qp::formatPnl(1214) == "+$1,214", "P&L format");

    qp::Random a(11), b(11);
    const auto ga = qp::generatePositionGame(a);
    const auto gb = qp::generatePositionGame(b);
    bool same = ga.size() == gb.size();
    for (std::size_t i = 0; same && i < ga.size(); ++i)
        same = ga[i].explanation == gb[i].explanation && ga[i].fills.size() == gb[i].fills.size()
               && ga[i].fills.front().text == gb[i].fills.front().text;
    check(same, "position game is deterministic");
}

void testChain()
{
    qp::Random rng(31);
    for (int tier = 1; tier <= 3; ++tier) {
        bool answers = true, ranges = true, exact = true, ops = true, repeats = true, texts = true;
        bool sawMul = false, sawDiv = false, sawBig = false;
        for (int i = 0; i < 400; ++i) {
            const int length = 4 + 2 * (tier - 1);
            const qp::ChainPuzzle c = qp::generateChain(rng, length, tier);
            answers = answers && static_cast<int>(c.steps.size()) == length && c.tier == tier;
            int value = c.start;
            ranges = ranges && value >= 1 && value <= 999;
            for (std::size_t j = 0; j < c.steps.size(); ++j) {
                const qp::ChainStep& s = c.steps[j];
                if (s.op == '+') {
                    value += s.operand;
                    ops = ops && s.operand >= 10 && (s.operand <= 99 || tier == 3);
                    sawBig = sawBig || s.operand >= 100;
                    texts = texts && s.text == "+ " + std::to_string(s.operand);
                } else if (s.op == '-') {
                    value -= s.operand;
                    ops = ops && s.operand >= 10 && (s.operand <= 99 || tier == 3);
                    sawBig = sawBig || s.operand >= 100;
                    texts = texts && s.text == "\xE2\x88\x92 " + std::to_string(s.operand);
                } else if (s.op == '*') {
                    value *= s.operand;
                    ops = ops && tier >= 2 && s.operand >= 2 && (s.operand <= 5 || tier == 3) && s.operand <= 9;
                    sawMul = true;
                    texts = texts && s.text == "\xC3\x97 " + std::to_string(s.operand);
                } else if (s.op == '/') {
                    exact = exact && value % s.operand == 0;
                    value /= s.operand;
                    ops = ops && tier >= 2 && s.operand >= 2 && (s.operand <= 5 || tier == 3) && s.operand <= 9;
                    sawDiv = true;
                    texts = texts && s.text == "\xC3\xB7 " + std::to_string(s.operand);
                } else {
                    ops = false;
                }
                answers = answers && s.value == value;
                ranges = ranges && value >= 1 && value <= 999;
                if (j > 0)
                    repeats = repeats && !(s.op == c.steps[j - 1].op && s.operand == c.steps[j - 1].operand);
            }
            answers = answers && c.answer == value;
        }
        const std::string t = " (tier " + std::to_string(tier) + ")";
        check(answers, "chain answers follow the steps" + t);
        check(ranges, "chain totals stay within 1..999" + t);
        check(exact, "chain divisions are exact" + t);
        check(ops, "chain operations suit the tier" + t);
        check(repeats, "chain steps never repeat back to back" + t);
        check(texts, "chain step texts" + t);
        check(tier == 1 ? !sawMul && !sawDiv : sawMul && sawDiv, "× and ÷ from tier 2" + t);
        check(tier == 3 ? sawBig : !sawBig, "three-digit steps at tier 3 only" + t);
    }
    const auto game = qp::generateChainGame(rng);
    bool shape = game.size() == 12;
    for (std::size_t i = 0; shape && i < game.size(); ++i)
        shape = game[i].steps.size() == (i < 4 ? 4u : i < 8 ? 6u : 8u) && game[i].tier == static_cast<int>(i / 4) + 1;
    check(shape, "chain game: 4, 6 and 8 steps");

    qp::Random a(11), b(11);
    const auto ga = qp::generateChainGame(a);
    const auto gb = qp::generateChainGame(b);
    bool same = ga.size() == gb.size();
    for (std::size_t i = 0; same && i < ga.size(); ++i) {
        same = ga[i].start == gb[i].start && ga[i].answer == gb[i].answer && ga[i].steps.size() == gb[i].steps.size();
        for (std::size_t j = 0; same && j < ga[i].steps.size(); ++j)
            same = ga[i].steps[j].text == gb[i].steps[j].text;
    }
    check(same, "chain game is deterministic");
}

// ---- Harder Sequences ----

bool isPrimeTest(long long v)
{
    if (v < 2)
        return false;
    for (long long d = 2; d * d <= v; ++d)
        if (v % d == 0)
            return false;
    return true;
}

long long nextPrimeTest(long long v)
{
    for (long long x = v + 1;; ++x)
        if (isPrimeTest(x))
            return x;
}

bool isSquareTest(long long v, long long* root = nullptr)
{
    if (v < 0)
        return false;
    long long r = static_cast<long long>(std::llround(std::sqrt(static_cast<double>(v))));
    while (r * r > v)
        --r;
    while ((r + 1) * (r + 1) <= v)
        ++r;
    if (root)
        *root = r;
    return r * r == v;
}

void testHardSequences()
{
    qp::Random rng(3131);
    check(qp::hardSequenceKindCount() == 18, "18 harder sequence rules");
    for (int kind = 0; kind < qp::hardSequenceKindCount(); ++kind) {
        bool ok = true;
        for (int i = 0; i < 300; ++i) {
            const qp::SequencePuzzle p = qp::generateHardSequence(rng, kind);
            std::vector<long long> s = p.shown;
            const std::size_t n = s.size();
            bool good = p.kind == qp::kHardKindBase + kind && p.difficulty == 3 && n >= 6 && !p.rule.empty()
                        && std::llabs(p.answer) < 100000;
            for (std::size_t k = 1; k < n; ++k)
                good = good && s[k] != s[k - 1];
            std::vector<long long> all = s;
            all.push_back(p.answer);
            const std::size_t m = all.size();
            std::vector<long long> d;
            for (std::size_t k = 0; k + 1 < m; ++k)
                d.push_back(all[k + 1] - all[k]);
            switch (kind) {
            case 0:
                for (std::size_t k = 2; k < d.size(); ++k)
                    good = good && d[k] == d[k - 1] + d[k - 2];
                good = good && d[0] >= 1 && d[1] >= d[0];
                break;
            case 1:
                for (std::size_t k = 6; k < m; ++k)
                    good = good && all[k] - all[k - 3] == all[k - 3] - all[k - 6];
                break;
            case 2: {
                const long long add = all[1] - all[0];
                good = good && all[1] != 0 && all[2] % all[1] == 0;
                const long long mul = all[1] != 0 ? all[2] / all[1] : 0;
                const long long sub = all[2] - all[3];
                good = good && add > 0 && sub > 0 && mul >= 2;
                for (std::size_t k = 1; k < m; ++k) {
                    const std::size_t op = (k - 1) % 3;
                    good = good && all[k] == (op == 0 ? all[k - 1] + add : op == 1 ? all[k - 1] * mul : all[k - 1] - sub);
                }
                break;
            }
            case 3:
                for (std::size_t k = 2; k < m; ++k)
                    good = good && all[k] == 3 * all[k - 1] - all[k - 2];
                break;
            case 4:
                good = good && isPrimeTest(all[0]);
                for (std::size_t k = 0; k < d.size(); ++k)
                    good = good && isPrimeTest(d[k]) && d[k] == nextPrimeTest(k == 0 ? all[0] : d[k - 1]);
                break;
            case 5:
                for (std::size_t k = 0; k < d.size(); ++k)
                    good = good && d[k] == static_cast<long long>((k + 2) * (k + 2));
                break;
            case 6: {
                const long long c = all[0] - 1;
                long long f = 1;
                for (std::size_t k = 0; k < m; ++k) {
                    f *= static_cast<long long>(k + 1);
                    good = good && all[k] - c == f;
                }
                good = good && c != 0;
                break;
            }
            case 7: {
                bool found = false;
                for (long long c = -4; c <= 4 && !found; ++c) {
                    bool fits = true;
                    long long prev = 0;
                    for (std::size_t k = 0; k < m && fits; ++k) {
                        long long r = 0;
                        fits = isSquareTest(all[k] - c, &r) && isPrimeTest(r) && (k == 0 || r == nextPrimeTest(prev));
                        prev = r;
                    }
                    found = fits;
                }
                good = good && found;
                break;
            }
            case 8: {
                long long r = 0;
                bool cube = false;
                for (r = 1; r < 50 && !cube; ++r)
                    cube = r * r * r == d[0];
                --r;
                good = good && cube;
                for (std::size_t k = 0; k < d.size(); ++k) {
                    const long long c = r + static_cast<long long>(k);
                    good = good && d[k] == c * c * c;
                }
                break;
            }
            case 9:
                for (std::size_t k = 3; k < m; k += 2)
                    good = good && all[k] == 2 * all[k - 2];
                for (std::size_t k = 4; k < m; k += 2)
                    good = good && all[k] == all[k - 2] + all[k - 4];
                break;
            case 10: {
                const bool plus = all[1] == 2 * all[0] + 2;
                good = good && (plus || all[1] == 2 * all[0] - 2);
                for (std::size_t k = 1; k < m; ++k)
                    good = good && all[k] == 2 * all[k - 1] + (plus ? 1 : -1) * static_cast<long long>(k + 1);
                break;
            }
            case 11: {
                long long p = 2, r0 = 0;
                good = good && isSquareTest(all[0] - 2, &r0);
                for (std::size_t k = 0; k < m; ++k) {
                    long long r = 0;
                    good = good && isSquareTest(all[k] - p, &r) && r == r0 + static_cast<long long>(k);
                    p = nextPrimeTest(p);
                }
                break;
            }
            case 12:
                for (std::size_t k = 1; k < d.size(); ++k)
                    good = good && d[k] == -2 * d[k - 1];
                break;
            case 13: {
                long long p = 2;
                while (all[0] % p != 0)
                    p = nextPrimeTest(p);
                for (std::size_t k = 0; k < m; ++k) {
                    const long long q = nextPrimeTest(p);
                    good = good && all[k] == p * q;
                    p = q;
                }
                break;
            }
            case 14: {
                long long r = 0;
                good = good && isSquareTest(all[0], &r);
                for (std::size_t k = 0; k < m; ++k) {
                    const long long v = r + static_cast<long long>(k / 2);
                    good = good && all[k] == (k % 2 == 0 ? v * v : v * v * v);
                }
                break;
            }
            case 15: {
                std::vector<long long> d2;
                for (std::size_t k = 0; k + 1 < d.size(); ++k)
                    d2.push_back(d[k + 1] - d[k]);
                for (std::size_t k = 1; k < d2.size(); ++k)
                    good = good && d2[k] == 2 * d2[k - 1];
                good = good && !d2.empty() && d2[0] > 0;
                break;
            }
            case 16: {
                long long r = 0;
                good = good && isSquareTest(all[0] + all[1], &r);
                for (std::size_t k = 1; k < m; ++k) {
                    const long long v = r + static_cast<long long>(k) - 1;
                    good = good && all[k] + all[k - 1] == v * v;
                }
                break;
            }
            default:
                for (std::size_t k = 1; k < m; ++k) {
                    long long product = 1;
                    for (long long x = all[k - 1]; x > 0; x /= 10)
                        if (x % 10 != 0)
                            product *= x % 10;
                    good = good && all[k] == all[k - 1] + product;
                }
                break;
            }
            ok = ok && good;
        }
        check(ok, "harder sequence rule " + std::to_string(kind) + " gives the right next term");
    }
    const auto set = qp::generateHardSequenceSet(rng, 15);
    std::set<int> kinds;
    for (const auto& p : set)
        kinds.insert(p.kind);
    check(set.size() == 15 && kinds.size() == 15, "harder sequence paper: 15 different rules");
    check(qp::drillFromSequence(set[0]).topic == "Harder", "harder sequences drill topic");
}

// ---- Tower ----

// An independent breadth-first search over towers kept as strings, for checking the library.
int testTowerBfs(const std::array<std::string, 3>& from, const std::array<std::string, 3>& to)
{
    auto key = [](const std::array<std::string, 3>& t) { return t[0] + "|" + t[1] + "|" + t[2]; };
    std::vector<std::array<std::string, 3>> frontier{from};
    std::set<std::string> seen{key(from)};
    for (int depth = 0; depth < 40; ++depth) {
        std::vector<std::array<std::string, 3>> next;
        for (const auto& t : frontier) {
            if (key(t) == key(to))
                return depth;
            for (int a = 0; a < 3; ++a)
                for (int b = 0; b < 3; ++b) {
                    if (a == b || t[static_cast<std::size_t>(a)].empty() || t[static_cast<std::size_t>(b)].size() >= 4)
                        continue;
                    auto u = t;
                    u[static_cast<std::size_t>(b)] += u[static_cast<std::size_t>(a)].back();
                    u[static_cast<std::size_t>(a)].pop_back();
                    if (seen.insert(key(u)).second)
                        next.push_back(u);
                }
        }
        frontier = std::move(next);
    }
    return -1;
}

std::array<std::string, 3> towerText(const qp::TowerState& s)
{
    std::array<std::string, 3> t;
    for (std::size_t i = 0; i < 3; ++i)
        for (int f : s.towers[i])
            t[i] += static_cast<char>('A' + f);
    return t;
}

void testTower()
{
    qp::TowerState s;
    s.towers[0] = {0, 1};
    s.towers[1] = {2};
    check(qp::towerKey(s) == "AB|C|", "tower key");
    check(qp::towerCanMove(s, 0, 2) && !qp::towerCanMove(s, 2, 0) && !qp::towerCanMove(s, 0, 0), "tower legal moves");
    const qp::TowerState moved = qp::towerMove(s, 0, 2);
    check(qp::towerKey(moved) == "A|C|B", "tower move takes the top floor");
    check(qp::towerMove(s, 2, 1) == s, "an illegal tower move changes nothing");
    qp::TowerState full;
    full.towers[0] = {0, 1, 2, 3};
    full.towers[1] = {4};
    check(!qp::towerCanMove(full, 1, 0), "a full tower takes no more floors");
    check(qp::towerDistance(s, s) == 0 && qp::towerDistance(s, moved) == 1, "tower distances 0 and 1");
    qp::TowerState other;
    other.towers[0] = {0, 1, 3};
    check(qp::towerDistance(s, other) == -1, "different floors are unreachable");

    qp::Random rng(808);
    bool distances = true, shape = true;
    for (int g = 0; g < 6; ++g) {
        const auto game = qp::generateTowerGame(rng);
        shape = shape && game.size() == static_cast<std::size_t>(qp::kTowerLevels);
        int previous = 0;
        for (const auto& level : game) {
            int count = 0;
            std::set<int> floors;
            for (const auto& t : level.start.towers) {
                count += static_cast<int>(t.size());
                shape = shape && t.size() <= static_cast<std::size_t>(qp::kTowerCapacity);
                floors.insert(t.begin(), t.end());
            }
            for (const auto& t : level.target.towers)
                shape = shape && t.size() <= static_cast<std::size_t>(qp::kTowerCapacity);
            shape = shape && count == level.floors && static_cast<int>(floors.size()) == level.floors
                    && *floors.rbegin() == level.floors - 1 && level.minMoves >= previous
                    && level.seconds == 15 + 5 * level.minMoves && level.start != level.target;
            previous = level.minMoves;
            distances = distances && testTowerBfs(towerText(level.start), towerText(level.target)) == level.minMoves
                        && qp::towerDistance(level.start, level.target) == level.minMoves;
        }
        shape = shape && game.front().minMoves == 2 && game.back().minMoves == 9 && game.front().floors == 3
                && game.back().floors == 6;
    }
    check(shape, "tower games: 10 levels, 2 to 9 moves, 3 to 6 floors, towers within capacity");
    check(distances, "tower levels need exactly their minimum moves (independent search)");

    check(qp::towerLevelPoints(true, 5, 5, 30, 40) == 100 + 38, "tower: fewest moves with 3/4 of the clock left");
    check(qp::towerLevelPoints(true, 6, 5, 0, 40) == 80, "tower: one move over costs 20");
    check(qp::towerLevelPoints(true, 15, 5, 0, 40) == 20, "tower: any solve scores at least 20");
    check(qp::towerLevelPoints(false, 5, 5, 30, 40) == 0, "tower: unsolved scores 0");
    check(qp::towerLevelPoints(true, 5, 5, 40, 40) == 150, "tower: 150 at most");
}

// ---- Likelihood List ----

struct TestCard {
    int rank; // 1 ace .. 13 king
    int suit; // 0 spades, 1 hearts, 2 diamonds, 3 clubs
    bool red() const { return suit == 1 || suit == 2; }
    bool face() const { return rank >= 11; }
};

std::vector<TestCard> testDeck()
{
    std::vector<TestCard> deck;
    for (int s = 0; s < 4; ++s)
        for (int r = 1; r <= 13; ++r)
            deck.push_back({r, s});
    return deck;
}

// The category of a five-card hand: 0 high card, 1 pair, 2 two pair, 3 trips, 4 straight, 5 flush, 6 full house,
// 7 quads, 8 straight flush.
int testPokerCategory(const std::array<int, 5>& cards)
{
    std::array<int, 13> count{};
    bool flush = true;
    for (int c : cards) {
        ++count[static_cast<std::size_t>(c % 13)];
        flush = flush && c / 13 == cards[0] / 13;
    }
    std::vector<int> groups;
    int distinct = 0;
    for (int v : count)
        if (v > 0) {
            groups.push_back(v);
            ++distinct;
        }
    std::sort(groups.rbegin(), groups.rend());
    bool straight = false;
    if (distinct == 5) {
        for (int lo = 0; lo + 4 < 13 && !straight; ++lo) {
            bool run = true;
            for (int k = 0; k < 5; ++k)
                run = run && count[static_cast<std::size_t>(lo + k)] == 1;
            straight = run;
        }
        // Ace high: 10, J, Q, K, A (ranks index 9..12 and 0).
        straight = straight || (count[0] && count[9] && count[10] && count[11] && count[12]);
    }
    if (straight && flush)
        return 8;
    if (groups[0] == 4)
        return 7;
    if (groups[0] == 3 && groups[1] == 2)
        return 6;
    if (flush)
        return 5;
    if (straight)
        return 4;
    if (groups[0] == 3)
        return 3;
    if (groups[0] == 2 && groups[1] == 2)
        return 2;
    if (groups[0] == 2)
        return 1;
    return 0;
}

const std::array<long long, 9>& testPokerCounts()
{
    static std::array<long long, 9> counts{};
    static bool done = false;
    if (!done) {
        std::array<int, 5> h{};
        for (h[0] = 0; h[0] < 52; ++h[0])
            for (h[1] = h[0] + 1; h[1] < 52; ++h[1])
                for (h[2] = h[1] + 1; h[2] < 52; ++h[2])
                    for (h[3] = h[2] + 1; h[3] < 52; ++h[3])
                        for (h[4] = h[3] + 1; h[4] < 52; ++h[4])
                            ++counts[static_cast<std::size_t>(testPokerCategory(h))];
        done = true;
    }
    return counts;
}

int testBits(int mask)
{
    int n = 0;
    for (; mask != 0; mask >>= 1)
        n += mask & 1;
    return n;
}

bool startsWith(const std::string& s, const std::string& prefix)
{
    return s.compare(0, prefix.size(), prefix) == 0;
}

// The chance of a Likelihood List event worked out independently from its text; -1 when the text isn't
// understood.
double testEventChance(const std::string& text)
{
    int a = 0, b = 0;
    if (std::sscanf(text.c_str(), "Two dice total exactly %d", &a) == 1) {
        int ways = 0;
        for (int x = 1; x <= 6; ++x)
            for (int y = 1; y <= 6; ++y)
                ways += x + y == a;
        return ways / 36.0;
    }
    if (std::sscanf(text.c_str(), "Two dice total %d or more", &a) == 1) {
        int ways = 0;
        for (int x = 1; x <= 6; ++x)
            for (int y = 1; y <= 6; ++y)
                ways += x + y >= a;
        return ways / 36.0;
    }
    if (text == "A die shows a six")
        return 1.0 / 6.0;
    if (std::sscanf(text.c_str(), "At least one six in %d rolls of a die", &a) == 1) {
        long long total = 1, none = 1;
        for (int i = 0; i < a; ++i) {
            total *= 6;
            none *= 5;
        }
        return 1.0 - static_cast<double>(none) / total;
    }
    if (std::sscanf(text.c_str(), "Exactly %d head", &a) == 1) {
        const auto pos = text.find(" in ");
        std::sscanf(text.c_str() + pos, " in %d", &b);
        int ways = 0;
        for (int mask = 0; mask < (1 << b); ++mask)
            ways += testBits(mask) == a;
        return static_cast<double>(ways) / (1 << b);
    }
    if (std::sscanf(text.c_str(), "At least %d head", &a) == 1) {
        const auto pos = text.find(" in ");
        std::sscanf(text.c_str() + pos, " in %d", &b);
        int ways = 0;
        for (int mask = 0; mask < (1 << b); ++mask)
            ways += testBits(mask) >= a;
        return static_cast<double>(ways) / (1 << b);
    }
    const auto deck = testDeck();
    if (startsWith(text, "A card drawn from a deck is ")) {
        const std::string what = text.substr(std::string("A card drawn from a deck is ").size());
        std::function<bool(const TestCard&)> f;
        if (what == "an ace") f = [](const TestCard& c) { return c.rank == 1; };
        else if (what == "a heart") f = [](const TestCard& c) { return c.suit == 1; };
        else if (what == "a face card (J, Q, K)") f = [](const TestCard& c) { return c.face(); };
        else if (what == "red") f = [](const TestCard& c) { return c.red(); };
        else if (what == "a red king") f = [](const TestCard& c) { return c.red() && c.rank == 13; };
        else if (what == "the ace of spades") f = [](const TestCard& c) { return c.rank == 1 && c.suit == 0; };
        else if (what == "a heart or a face card") f = [](const TestCard& c) { return c.suit == 1 || c.face(); };
        else if (what == "a 2, 3, 4 or 5") f = [](const TestCard& c) { return c.rank >= 2 && c.rank <= 5; };
        else if (what == "not a heart") f = [](const TestCard& c) { return c.suit != 1; };
        else return -1;
        return static_cast<double>(std::count_if(deck.begin(), deck.end(), f)) / 52.0;
    }
    if (startsWith(text, "Two cards drawn from a deck ")) {
        const std::string what = text.substr(std::string("Two cards drawn from a deck ").size());
        std::function<bool(const TestCard&, const TestCard&)> f;
        if (what == "are both aces") f = [](const TestCard& x, const TestCard& y) { return x.rank == 1 && y.rank == 1; };
        else if (what == "are the same suit") f = [](const TestCard& x, const TestCard& y) { return x.suit == y.suit; };
        else if (what == "are a pair (same rank)") f = [](const TestCard& x, const TestCard& y) { return x.rank == y.rank; };
        else if (what == "are both red") f = [](const TestCard& x, const TestCard& y) { return x.red() && y.red(); };
        else if (what == "include at least one ace") f = [](const TestCard& x, const TestCard& y) { return x.rank == 1 || y.rank == 1; };
        else if (what == "are one red, one black") f = [](const TestCard& x, const TestCard& y) { return x.red() != y.red(); };
        else if (what == "are both face cards") f = [](const TestCard& x, const TestCard& y) { return x.face() && y.face(); };
        else return -1;
        int ways = 0;
        for (std::size_t i = 0; i < 52; ++i)
            for (std::size_t j = 0; j < 52; ++j)
                ways += i != j && f(deck[i], deck[j]);
        return ways / (52.0 * 51.0);
    }
    if (std::sscanf(text.c_str(), "An urn has %d red and %d blue balls", &a, &b) == 2) {
        const bool bothRed = text.find("both red") != std::string::npos;
        int ways = 0;
        const int n = a + b;
        for (int i = 0; i < n; ++i)
            for (int j = 0; j < n; ++j) {
                if (i == j)
                    continue;
                const bool ri = i < a, rj = j < a;
                ways += bothRed ? (ri && rj) : (ri != rj);
            }
        return static_cast<double>(ways) / (n * (n - 1));
    }
    if (startsWith(text, "Three dice") || text == "At least one six in a roll of three dice") {
        int total = -1;
        std::sscanf(text.c_str(), "Three dice total exactly %d", &total);
        int ways = 0;
        for (int x = 1; x <= 6; ++x)
            for (int y = 1; y <= 6; ++y)
                for (int z = 1; z <= 6; ++z) {
                    if (text == "Three dice all show different numbers") ways += x != y && y != z && x != z;
                    else if (text == "Three dice all show the same number") ways += x == y && y == z;
                    else if (total >= 0) ways += x + y + z == total;
                    else ways += x == 6 || y == 6 || z == 6;
                }
        return ways / 216.0;
    }
    if (std::sscanf(text.c_str(), "Two of %d people share a birthday", &a) == 1) {
        double logNone = 0.0;
        for (int i = 0; i < a; ++i)
            logNone += std::log1p(-static_cast<double>(i) / 365.0);
        return 1.0 - std::exp(logNone);
    }
    if (startsWith(text, "A five-card poker hand is ")) {
        const std::string what = text.substr(std::string("A five-card poker hand is ").size());
        const auto& c = testPokerCounts();
        long long n = -1;
        if (what == "exactly one pair") n = c[1];
        else if (what == "two pair") n = c[2];
        else if (what == "three of a kind") n = c[3];
        else if (what == "a straight (not a flush)") n = c[4];
        else if (what == "a flush (not a straight)") n = c[5];
        else if (what == "a full house") n = c[6];
        else if (what == "four of a kind") n = c[7];
        return n < 0 ? -1 : n / 2598960.0;
    }
    if (startsWith(text, "A random whole number from 1 to 100 ")) {
        const std::string what = text.substr(std::string("A random whole number from 1 to 100 ").size());
        int ways = 0;
        for (int v = 1; v <= 100; ++v) {
            long long r = 0;
            if (what == "is prime") ways += isPrimeTest(v);
            else if (what == "is a perfect square") ways += isSquareTest(v);
            else if (what == "is divisible by 3 or 5") ways += v % 3 == 0 || v % 5 == 0;
            else if (what == "is divisible by 7") ways += v % 7 == 0;
            else if (what == "has a 7 among its digits") ways += std::to_string(v).find('7') != std::string::npos;
            else if (what == "is a multiple of 4") ways += v % 4 == 0;
            else if (what == "is a perfect cube") { for (r = 1; r * r * r <= v; ++r) ways += r * r * r == v; }
            else return -1;
        }
        return ways / 100.0;
    }
    if (std::sscanf(text.c_str(), "The first head comes on flip %d exactly", &a) == 1) {
        int ways = 0;
        for (int mask = 0; mask < (1 << a); ++mask) // bit i set = head on flip i + 1
            ways += mask == (1 << (a - 1));
        return static_cast<double>(ways) / (1 << a);
    }
    if (std::sscanf(text.c_str(), "No six in the first %d rolls of a die", &a) == 1)
        return std::exp(a * std::log(5.0 / 6.0));
    if (std::sscanf(text.c_str(), "%d coin flips all land the same way", &a) == 1) {
        int ways = 0;
        for (int mask = 0; mask < (1 << a); ++mask)
            ways += mask == 0 || mask == (1 << a) - 1;
        return static_cast<double>(ways) / (1 << a);
    }
    return -1;
}

void testLikelihood()
{
    check(qp::likelihoodFamilyCount() == 14, "14 likelihood event families");
    qp::Random rng(4242);
    for (int family = 0; family < qp::likelihoodFamilyCount(); ++family) {
        bool ok = true;
        std::string bad;
        for (int i = 0; i < 300; ++i) {
            const qp::LikelihoodEvent e = qp::generateLikelihoodEvent(rng, family);
            const double truth = testEventChance(e.text);
            const bool good = truth >= 0 && std::abs(truth - e.probability) < 1e-12 && e.family == family
                              && !e.working.empty();
            if (!good && bad.empty())
                bad = e.text;
            ok = ok && good;
        }
        check(ok, "likelihood family " + std::to_string(family) + " chances are right" + (bad.empty() ? "" : ": " + bad));
    }
    const auto& poker = testPokerCounts();
    check(poker[0] == 1302540 && poker[8] == 40, "poker hand counts (high card, straight flush)");

    bool rounds = true, spacing = true, scoring = true;
    for (int g = 0; g < 30; ++g) {
        const auto game = qp::generateLikelihoodGame(rng);
        rounds = rounds && game.size() == static_cast<std::size_t>(qp::kLikelihoodRounds);
        for (const auto& round : game) {
            rounds = rounds && round.events.size() == 5 && round.ranking.size() == 5;
            std::set<std::string> texts;
            std::array<int, 14> families{};
            for (const auto& e : round.events) {
                texts.insert(e.text);
                ++families[static_cast<std::size_t>(e.family)];
            }
            rounds = rounds && texts.size() == 5 && *std::max_element(families.begin(), families.end()) <= 2;
            for (std::size_t k = 0; k + 1 < round.ranking.size(); ++k) {
                const double hi = round.events[static_cast<std::size_t>(round.ranking[k])].probability;
                const double lo = round.events[static_cast<std::size_t>(round.ranking[k + 1])].probability;
                spacing = spacing && hi / lo >= qp::likelihoodMinRatio(round.tier) - 1e-12 && hi - lo >= 0.003 - 1e-12;
            }
            std::vector<int> reversed(round.ranking.rbegin(), round.ranking.rend());
            std::vector<int> swapped = round.ranking;
            std::swap(swapped[0], swapped[1]);
            scoring = scoring && qp::likelihoodPairsRight(round, round.ranking) == 10
                      && qp::likelihoodPairsRight(round, reversed) == 0
                      && qp::likelihoodPairsRight(round, swapped) == 9
                      && qp::likelihoodPairsRight(round, {0, 0, 1, 2, 3}) == 0;
        }
        rounds = rounds && game[0].tier == 1 && game[7].tier == 3;
    }
    check(rounds, "likelihood rounds: five different events, at most two of a kind");
    check(spacing, "likelihood rounds: chances spaced by the tier's ratio");
    check(scoring, "likelihood scoring counts pairs in the right order");
}

// ---- Intervals ----

std::string testPlain(std::string s)
{
    const std::vector<std::pair<std::string, std::string>> swaps = {
        {"\xC3\x97", "*"}, {"\xC3\xB7", "/"}, {"\xE2\x88\x9A", "R"}, {",", ""}};
    // Superscript digits become ^ and plain digits.
    static const char* const supers[] = {"\xE2\x81\xB0", "\xC2\xB9", "\xC2\xB2", "\xC2\xB3", "\xE2\x81\xB4",
                                         "\xE2\x81\xB5", "\xE2\x81\xB6", "\xE2\x81\xB7", "\xE2\x81\xB8", "\xE2\x81\xB9"};
    bool inPower = false;
    std::string plain;
    for (std::size_t i = 0; i < s.size();) {
        int digit = -1;
        for (int d = 0; d < 10 && digit < 0; ++d)
            if (s.compare(i, std::strlen(supers[d]), supers[d]) == 0)
                digit = d;
        if (digit >= 0) {
            if (!inPower)
                plain += '^';
            plain += static_cast<char>('0' + digit);
            i += std::strlen(supers[digit]);
            inPower = true;
        } else {
            plain += s[i++];
            inPower = false;
        }
    }
    s = plain;
    for (const auto& sw : swaps)
        for (std::size_t pos = s.find(sw.first); pos != std::string::npos; pos = s.find(sw.first))
            s.replace(pos, sw.first.size(), sw.second);
    return s;
}

double testIntervalTruth(const qp::IntervalQuestion& q)
{
    const std::string t = testPlain(q.prompt);
    double a = 0, b = 0, c = 0;
    int n = 0, m = 0;
    switch (q.kind) {
    case qp::IntervalKind::Chance:
        return 100.0 * testEventChance(q.prompt);
    case qp::IntervalKind::Dots:
        return static_cast<double>(q.dots.size() / 2);
    case qp::IntervalKind::Grid: {
        double sum = 0;
        for (int v : q.grid)
            sum += v;
        return q.grid.size() == 48 ? sum / 48.0 : -1;
    }
    case qp::IntervalKind::Arithmetic:
        if (std::sscanf(t.c_str(), "%lf * %lf * %lf", &a, &b, &c) == 3)
            return a * b * c;
        if (std::sscanf(t.c_str(), "%lf * %lf", &a, &b) == 2)
            return a * b;
        if (std::sscanf(t.c_str(), "%lf / %lf", &a, &b) == 2)
            return a / b;
        if (std::sscanf(t.c_str(), "R%lf", &a) == 1)
            return std::sqrt(a);
        if (std::sscanf(t.c_str(), "%lf%% of %lf", &a, &b) == 2)
            return a * b / 100.0;
        if (std::sscanf(t.c_str(), "%lf^%d", &a, &n) == 2) {
            double r = 1;
            for (int i = 0; i < n; ++i)
                r *= a;
            return r;
        }
        return -1;
    case qp::IntervalKind::Expectation: {
        const std::string& t = q.prompt; // keeps its commas
        if (t == "Expected rolls of a die until every face has come up")
            n = 6;
        if (n == 6 || std::sscanf(t.c_str(), "Expected draws, with replacement, to collect all %d", &n) == 1) {
            // Markov chain on how many are collected: expected wait for a new one is n / (n − k).
            double e = 0;
            for (int k = 0; k < n; ++k)
                e += static_cast<double>(n) / (n - k);
            return e;
        }
        if (std::sscanf(t.c_str(), "Expected highest number when rolling %d", &n) == 1
            || std::sscanf(t.c_str(), "Expected lowest number when rolling %d", &m) == 1) {
            const bool high = n > 0;
            const int k = high ? n : m;
            long long total = 0, count = 0;
            std::vector<int> d(static_cast<std::size_t>(k), 1);
            for (;;) {
                total += high ? *std::max_element(d.begin(), d.end()) : *std::min_element(d.begin(), d.end());
                ++count;
                std::size_t i = 0;
                while (i < d.size() && d[i] == 6)
                    d[i++] = 1;
                if (i == d.size())
                    break;
                ++d[i];
            }
            return static_cast<double>(total) / count;
        }
        if (std::sscanf(t.c_str(), "Expected coin flips until %d heads in a row", &n) == 1) {
            // E_j = expected flips to finish from a run of j: E_j = 1 + ½ E_{j+1} + ½ E_0, E_n = 0. Solve
            // E_j = A_j + B_j E_0 backwards.
            double A = 0, B = 0;
            for (int j = n - 1; j >= 0; --j) {
                const double nA = 1 + 0.5 * A, nB = 0.5 * B + 0.5;
                A = nA;
                B = nB;
            }
            return A / (1 - B);
        }
        if (std::sscanf(t.c_str(), "Expected number of different faces seen in %d rolls", &n) == 1) {
            std::vector<double> p(7, 0.0);
            p[0] = 1;
            for (int r = 0; r < n; ++r) {
                std::vector<double> q2(7, 0.0);
                for (int k = 0; k <= 6; ++k) {
                    q2[static_cast<std::size_t>(k)] += p[static_cast<std::size_t>(k)] * k / 6.0;
                    if (k < 6)
                        q2[static_cast<std::size_t>(k + 1)] += p[static_cast<std::size_t>(k)] * (6 - k) / 6.0;
                }
                p = q2;
            }
            double e = 0;
            for (int k = 0; k <= 6; ++k)
                e += k * p[static_cast<std::size_t>(k)];
            return e;
        }
        if (std::sscanf(t.c_str(), "%d balls are dropped at random into %d boxes", &n, &m) == 2) {
            // Distribution of the number of occupied boxes.
            std::vector<double> p(static_cast<std::size_t>(m + 1), 0.0);
            p[0] = 1;
            for (int r = 0; r < n; ++r) {
                std::vector<double> q2(static_cast<std::size_t>(m + 1), 0.0);
                for (int k = 0; k <= m; ++k) {
                    q2[static_cast<std::size_t>(k)] += p[static_cast<std::size_t>(k)] * k / m;
                    if (k < m)
                        q2[static_cast<std::size_t>(k + 1)] += p[static_cast<std::size_t>(k)] * (m - k) / m;
                }
                p = q2;
            }
            double e = 0;
            for (int k = 0; k <= m; ++k)
                e += (m - k) * p[static_cast<std::size_t>(k)];
            return e;
        }
        return -1;
    }
    }
    return -1;
}

void testIntervals()
{
    qp::Random rng(5151);
    bool truths = true, papers = true, dots = true;
    std::string bad;
    for (int g = 0; g < 60; ++g) {
        const auto paper = qp::generateIntervalPaper(rng);
        std::array<int, 5> kinds{};
        for (const auto& q : paper) {
            ++kinds[static_cast<std::size_t>(q.kind)];
            const double t = testIntervalTruth(q);
            const bool good = q.truth > 0 && t > 0 && std::abs(t - q.truth) <= 1e-9 * q.truth && !q.working.empty();
            if (!good && bad.empty())
                bad = q.prompt;
            truths = truths && good;
            if (q.kind == qp::IntervalKind::Dots) {
                dots = dots && q.dots.size() >= 60 && q.dots.size() <= 440;
                for (double v : q.dots)
                    dots = dots && v >= 0.0 && v <= 1.0;
            }
            if (q.kind == qp::IntervalKind::Chance)
                truths = truths && q.unit == "%" && q.truth >= 0.5 && q.truth <= 99;
        }
        papers = papers && paper.size() == 18 && kinds[0] == 4 && kinds[1] == 4 && kinds[2] == 4 && kinds[3] == 3
                 && kinds[4] == 3;
    }
    check(truths, "interval truths match an independent working" + (bad.empty() ? "" : ": " + bad));
    check(papers, "interval papers: 18 questions, 4/4/4/3/3 by kind");
    check(dots, "interval dots lie in the square");
    check(qp::scoreInterval(90, 100, 95) == 90, "interval: a hit scores lower / upper");
    check(qp::scoreInterval(100, 90, 95) == 90, "interval: bounds the wrong way round are swapped");
    check(qp::scoreInterval(90, 100, 101) == 0 && qp::scoreInterval(0, 100, 50) == 0, "interval: a miss scores 0");
    check(qp::scoreInterval(14.7, 15, 14.700000000000001) == 98, "interval: the rounded truth as a bound counts");
    check(qp::scoreInterval(50, 50, 50) == 100, "interval: exact scores 100");
}

// ---- Battery ----

// Evaluates "(8 − 2) × (3 + 4)" style text, collecting the numbers used.
struct TestExpr {
    std::string s;
    std::size_t i = 0;
    std::vector<int> used;
    bool ok = true;
    void space() { while (i < s.size() && s[i] == ' ') ++i; }
    double atom()
    {
        space();
        if (i < s.size() && s[i] == '(') {
            ++i;
            const double v = sum();
            space();
            ok = ok && i < s.size() && s[i] == ')';
            ++i;
            return v;
        }
        int v = 0;
        const std::size_t start = i;
        while (i < s.size() && std::isdigit(static_cast<unsigned char>(s[i])))
            v = v * 10 + (s[i++] - '0');
        ok = ok && i > start;
        used.push_back(v);
        return v;
    }
    double product()
    {
        double v = atom();
        for (;;) {
            space();
            if (i < s.size() && (s[i] == '*' || s[i] == '/')) {
                const char op = s[i++];
                const double r = atom();
                v = op == '*' ? v * r : v / r;
            } else {
                return v;
            }
        }
    }
    double sum()
    {
        double v = product();
        for (;;) {
            space();
            if (i < s.size() && (s[i] == '+' || s[i] == '-')) {
                const char op = s[i++];
                const double r = product();
                v = op == '+' ? v + r : v - r;
            } else {
                return v;
            }
        }
    }
};

bool testOneEdit(const std::string& a, const std::string& b)
{
    if (a.size() != b.size())
        return false;
    std::vector<std::size_t> diff;
    for (std::size_t k = 0; k < a.size(); ++k)
        if (a[k] != b[k])
            diff.push_back(k);
    if (diff.size() == 1)
        return true;
    return diff.size() == 2 && diff[1] == diff[0] + 1 && a[diff[0]] == b[diff[1]] && a[diff[1]] == b[diff[0]];
}

void testBattery()
{
    check(qp::targetCombine(7, 3, '-') == 4 && !qp::targetCombine(3, 7, '-') && qp::targetCombine(12, 4, '/') == 3
              && !qp::targetCombine(7, 2, '/') && !qp::targetCombine(7, 0, '/') && qp::targetCombine(6, 7, '*') == 42,
          "target steps stay whole and non-negative");
    check(qp::solveTarget({4, 6, 8, 2}, 24).has_value() && !qp::solveTarget({1, 1, 1, 1}, 50).has_value(),
          "target solver finds 24 and rejects the impossible");

    qp::Random rng(6161);
    bool targets = true;
    std::string bad;
    for (int i = 0; i < 300; ++i) {
        const auto p = qp::generateTargetPuzzle(rng);
        TestExpr e;
        e.s = testPlain(p.solution);
        for (std::size_t pos = e.s.find("\xE2\x88\x92"); pos != std::string::npos; pos = e.s.find("\xE2\x88\x92"))
            e.s.replace(pos, 3, "-");
        e.s = e.s.substr(0, e.s.find(" = "));
        const double v = e.sum();
        std::vector<int> nums(p.numbers.begin(), p.numbers.end()), used = e.used;
        std::sort(nums.begin(), nums.end());
        std::sort(used.begin(), used.end());
        const int sum = nums[0] + nums[1] + nums[2] + nums[3];
        bool ranges = true;
        for (int n : nums)
            ranges = ranges && n >= 1 && n <= 12;
        const bool good = e.ok && std::abs(v - p.target) < 1e-9 && nums == used && p.target >= 10 && p.target <= 99
                          && p.target != sum && ranges;
        if (!good && bad.empty())
            bad = p.solution;
        targets = targets && good;
    }
    check(targets, "target puzzles: the solution uses all four numbers and makes the target" + (bad.empty() ? "" : ": " + bad));

    bool codes = true;
    for (int i = 0; i < 500; ++i) {
        const auto item = qp::generateCodeItem(rng);
        std::set<std::string> distinct(item.choices.begin(), item.choices.end());
        codes = codes && item.code.size() == 8 && item.code[3] == '-' && item.choices.size() == 4
                && distinct.size() == 4 && item.correct >= 0 && item.correct < 4
                && item.choices[static_cast<std::size_t>(item.correct)] == item.code;
        for (std::size_t k = 0; k < 4; ++k)
            if (static_cast<int>(k) != item.correct)
                codes = codes && testOneEdit(item.code, item.choices[k]) && item.choices[k][3] == '-';
    }
    check(codes, "code items: four distinct choices, each copy one change away");

    const qp::BatteryFigure f{1, 2, 0}, g{1, 3, 0}, h{0, 0, 2};
    check(qp::figureMatches(f, f) == 3 && qp::figureMatches(f, g) == 2 && qp::figureMatches(f, h) == 0,
          "hidden figure match counts");
    check(qp::figurePoints(1) == 6 && qp::figurePoints(3) == 4 && qp::figurePoints(10) == 1 && qp::figurePoints(0) == 0,
          "hidden figure points");
    bool figures = true;
    for (int i = 0; i < 500; ++i) {
        const auto r = qp::randomFigure(rng);
        figures = figures && r.shape >= 0 && r.shape < 4 && r.colour >= 0 && r.colour < 4 && r.fill >= 0 && r.fill < 3;
    }
    check(figures, "random figures are in range");

    const auto bursts = qp::generateBurstPoints(rng, 2000);
    bool burstRange = bursts.size() == 2000;
    for (int b : bursts)
        burstRange = burstRange && b >= 1 && b <= 32;
    check(burstRange, "balloon burst points 1 to 32");
    // Banking after s pumps pays s when the burst point is above s: best at 16, 8 a balloon on average.
    double best = 0;
    int bestStop = 0;
    for (int s = 1; s <= 32; ++s) {
        const double ev = s * (32.0 - s) / 32.0;
        if (ev > best) {
            best = ev;
            bestStop = s;
        }
    }
    check(bestStop == 16 && std::abs(best - 8.0) < 1e-12, "balloon: stop at 16 for 8 a balloon");

    check(std::abs(qp::windowSide(0) - 0.32) < 1e-12 && qp::windowSide(5) < qp::windowSide(4)
              && qp::windowSide(200) == 0.035,
          "window shrinks by 10% a hit down to a floor");
    check(qp::batteryPartScore(qp::BatteryPart::Target, 8) == 100 && qp::batteryPartScore(qp::BatteryPart::Target, 4) == 50
              && qp::batteryPartScore(qp::BatteryPart::Code, -3) == 0 && qp::batteryPartScore(qp::BatteryPart::Code, 30) == 100
              && qp::batteryPartScore(qp::BatteryPart::Balloon, 32) == 50
              && qp::batteryPartScore(qp::BatteryPart::Window, 20) == 50
              && qp::batteryPartScore(qp::BatteryPart::Figure, 12) == 50,
          "battery part scores scale to 100");
    int seconds = 0;
    for (int part = 0; part < qp::kBatteryParts; ++part)
        seconds += qp::batteryPartSeconds(static_cast<qp::BatteryPart>(part));
    check(seconds == 450, "battery runs 7½ minutes of play");
}

void testReflex()
{
    qp::Random rng(7171);
    const auto trials = qp::generateArrowTrials(rng, 3000);
    int red = 0, incongruent = 0, run = 0, longest = 0;
    bool rule = true;
    for (const auto& t : trials) {
        red += t.red;
        incongruent += !t.congruent();
        run = t.red ? run + 1 : 0;
        longest = std::max(longest, run);
        rule = rule && t.answerLeft() == (t.red ? !t.centreLeft : t.centreLeft);
        const std::string text = t.text();
        rule = rule && text.size() == 5 && (text[2] == '<') == t.centreLeft && (text[0] == '<') == t.flanksLeft
               && text[0] == text[1] && text[1] == text[3] && text[3] == text[4];
    }
    check(rule, "arrow answers: the centre, or its opposite when red");
    check(longest <= 3 && red > 700 && red < 1200, "arrow trials: about a third red, never four in a row");
    check(incongruent > 1300 && incongruent < 1700, "arrow trials: about half the flanks disagree");
    bool delays = true;
    for (int i = 0; i < 1000; ++i) {
        const int d = qp::reactionDelayMs(rng);
        delays = delays && d >= 1500 && d <= 5000;
    }
    check(delays, "reaction waits 1.5 to 5 seconds");
    check(qp::reactionPoints(180) == 100 && qp::reactionPoints(260) == 80 && qp::reactionPoints(600) == 0
              && qp::reactionPoints(0) == 0,
          "reaction points from the average");
}

// ---- Exact helpers for the new games' tests: written here, separately from the code under test. ----

// A non-negative whole number of any size, base 10⁹, least significant limb first.
struct TestBig {
    std::vector<std::uint32_t> limbs; // empty means zero

    static TestBig of(unsigned long long v)
    {
        TestBig b;
        while (v > 0) {
            b.limbs.push_back(static_cast<std::uint32_t>(v % 1000000000ULL));
            v /= 1000000000ULL;
        }
        return b;
    }

    friend TestBig operator*(const TestBig& x, const TestBig& y)
    {
        TestBig r;
        if (x.limbs.empty() || y.limbs.empty())
            return r;
        std::vector<unsigned long long> acc(x.limbs.size() + y.limbs.size() + 1, 0);
        for (std::size_t i = 0; i < x.limbs.size(); ++i) {
            unsigned long long carry = 0;
            for (std::size_t j = 0; j < y.limbs.size(); ++j) {
                const unsigned long long cur = acc[i + j] + static_cast<unsigned long long>(x.limbs[i]) * y.limbs[j] + carry;
                acc[i + j] = cur % 1000000000ULL;
                carry = cur / 1000000000ULL;
            }
            std::size_t k = i + y.limbs.size();
            while (carry > 0) {
                const unsigned long long cur = acc[k] + carry;
                acc[k] = cur % 1000000000ULL;
                carry = cur / 1000000000ULL;
                ++k;
            }
        }
        while (!acc.empty() && acc.back() == 0)
            acc.pop_back();
        for (unsigned long long v : acc)
            r.limbs.push_back(static_cast<std::uint32_t>(v));
        return r;
    }

    TestBig pow(long long e) const
    {
        TestBig r = of(1);
        for (long long i = 0; i < e; ++i)
            r = r * *this;
        return r;
    }

    // -1, 0 or 1.
    static int compare(const TestBig& x, const TestBig& y)
    {
        if (x.limbs.size() != y.limbs.size())
            return x.limbs.size() < y.limbs.size() ? -1 : 1;
        for (std::size_t i = x.limbs.size(); i-- > 0;)
            if (x.limbs[i] != y.limbs[i])
                return x.limbs[i] < y.limbs[i] ? -1 : 1;
        return 0;
    }
};

// Code points in a UTF-8 string.
std::size_t codePoints(const std::string& s)
{
    std::size_t n = 0;
    for (unsigned char c : s)
        n += (c & 0xC0) != 0x80;
    return n;
}

// The test's own reading of a Size Up expression: the value is (num ÷ den)^(1/root).
struct SizeValue {
    int root = 1;
    TestBig num, den;
};

SizeValue sizeValueOf(qp::SizeForm form, const std::vector<long long>& a)
{
    using F = qp::SizeForm;
    auto B = [](long long v) { return TestBig::of(static_cast<unsigned long long>(v)); };
    SizeValue v;
    v.den = B(1);
    switch (form) {
    case F::Product: v.num = B(a[0]) * B(a[1]); break;
    case F::TripleProduct: v.num = B(a[0]) * B(a[1]) * B(a[2]); break;
    case F::Fraction: v.num = B(a[0]); v.den = B(a[1]); break;
    case F::FractionOf: v.num = B(a[0]) * B(a[2]); v.den = B(a[1]); break;
    case F::Decimal: v.num = B(a[0]); v.den = B(10).pow(a[1]); break;
    case F::PercentOf: v.num = B(a[0]) * B(a[1]); v.den = B(1000); break;
    case F::Quotient: v.num = B(a[0]); v.den = B(a[1]); break;
    case F::Power: v.num = B(a[0]).pow(a[1]); break;
    case F::SquareRoot: v.num = B(a[0]); v.root = 2; break;
    case F::CubeRoot: v.num = B(a[0]); v.root = 3; break;
    case F::Factorial: {
        v.num = B(1);
        for (long long k = 2; k <= a[0]; ++k)
            v.num = v.num * B(k);
        break;
    }
    case F::Growth: v.num = B(a[0]).pow(a[1]); v.den = B(100).pow(a[1]); break;
    }
    return v;
}

// Compares x × rn ÷ rd with y, exactly: -1, 0 or 1. With rn = rd = 1 it compares x with y.
int compareScaled(const SizeValue& x, const SizeValue& y, long long rn, long long rd)
{
    const int L = x.root * y.root / (x.root % y.root == 0 ? y.root : y.root % x.root == 0 ? x.root : 1);
    const long long px = L / x.root, py = L / y.root;
    // (xn/xd)^px × (rn/rd)^L  vs  (yn/yd)^py
    const TestBig lhs = x.num.pow(px) * y.den.pow(py) * TestBig::of(static_cast<unsigned long long>(rn)).pow(L);
    const TestBig rhs = y.num.pow(py) * x.den.pow(px) * TestBig::of(static_cast<unsigned long long>(rd)).pow(L);
    return TestBig::compare(lhs, rhs);
}

// The test's own text for an expression.
std::string sizeTextOf(qp::SizeForm form, const std::vector<long long>& a)
{
    using F = qp::SizeForm;
    auto sup = [](long long n) {
        const char* const d[10] = {"\xE2\x81\xB0", "\xC2\xB9", "\xC2\xB2", "\xC2\xB3", "\xE2\x81\xB4",
                                   "\xE2\x81\xB5", "\xE2\x81\xB6", "\xE2\x81\xB7", "\xE2\x81\xB8", "\xE2\x81\xB9"};
        std::string s;
        for (char c : std::to_string(n))
            s += d[c - '0'];
        return s;
    };
    auto dec = [](long long scaled, long long places) {
        // Exact decimal of scaled / 10^places, trailing zeros removed.
        std::string s = std::to_string(scaled);
        while (static_cast<long long>(s.size()) <= places)
            s = "0" + s;
        std::string whole = s.substr(0, s.size() - static_cast<std::size_t>(places));
        std::string frac = s.substr(s.size() - static_cast<std::size_t>(places));
        while (!frac.empty() && frac.back() == '0')
            frac.pop_back();
        return frac.empty() ? whole : whole + "." + frac;
    };
    auto n = [](long long v) { return std::to_string(v); };
    switch (form) {
    case F::Product: return n(a[0]) + " \xC3\x97 " + n(a[1]);
    case F::TripleProduct: return n(a[0]) + " \xC3\x97 " + n(a[1]) + " \xC3\x97 " + n(a[2]);
    case F::Fraction: return n(a[0]) + "/" + n(a[1]);
    case F::FractionOf: return n(a[0]) + "/" + n(a[1]) + " of " + n(a[2]);
    case F::Decimal: return dec(a[0], a[1]);
    case F::PercentOf: return dec(a[0], 1) + "% of " + n(a[1]);
    case F::Quotient: return n(a[0]) + " \xC3\xB7 " + n(a[1]);
    case F::Power: return n(a[0]) + sup(a[1]);
    case F::SquareRoot: return "\xE2\x88\x9A" + n(a[0]);
    case F::CubeRoot: return "\xE2\x88\x9B" + n(a[0]);
    case F::Factorial: return n(a[0]) + "!";
    case F::Growth: return dec(a[0], 2) + sup(a[1]);
    }
    return {};
}

void testSizeUp()
{
    bool order = true, gaps = true, texts = true, lengths = true, runs = true, balance = true, tiers = true;
    bool caret = true, formsOk = true, fresh = true;
    int leftTotal = 0, pairsTotal = 0;
    std::set<int> formsSeen;
    for (std::uint64_t seed = 1; seed <= 300; ++seed) {
        qp::Random rng(seed * 7919);
        const auto pairs = qp::generateSizeUpPairs(rng);
        if (pairs.size() != static_cast<std::size_t>(qp::kSizeUpPairs)) {
            check(false, "size up: 40 pairs");
            return;
        }
        int run = 0, left = 0;
        bool last = false;
        std::set<std::string> seen;
        for (std::size_t i = 0; i < pairs.size(); ++i) {
            const auto& p = pairs[i];
            fresh = fresh && seen.insert(std::min(p.a.text, p.b.text) + "|" + std::max(p.a.text, p.b.text)).second;
            const int expectTier = i < 14 ? 1 : i < 28 ? 2 : 3;
            tiers = tiers && p.tier == expectTier;
            for (const qp::SizeExpr* e : {&p.a, &p.b}) {
                formsSeen.insert(static_cast<int>(e->form));
                texts = texts && e->text == sizeTextOf(e->form, e->args);
                lengths = lengths && codePoints(e->text) <= 14;
                caret = caret && e->text.find('^') == std::string::npos;
                for (long long v : e->args)
                    formsOk = formsOk && v >= 0;
            }
            caret = caret && p.working.find('^') == std::string::npos;
            const SizeValue va = sizeValueOf(p.a.form, p.a.args), vb = sizeValueOf(p.b.form, p.b.args);
            const int cmp = compareScaled(va, vb, 1, 1);
            order = order && cmp != 0 && (cmp > 0) == p.leftBigger;
            // The tier's gap: bigger ≥ smaller × (1 + g).
            const long long rn = expectTier == 1 ? 110 : expectTier == 2 ? 103 : 201;
            const long long rd = expectTier == 3 ? 200 : 100;
            const SizeValue& big = p.leftBigger ? va : vb;
            const SizeValue& small = p.leftBigger ? vb : va;
            gaps = gaps && compareScaled(small, big, rn, rd) <= 0;
            run = (i == 0 || p.leftBigger != last) ? 1 : run + 1;
            last = p.leftBigger;
            runs = runs && run <= 4;
            left += p.leftBigger;
        }
        balance = balance && left >= 14 && left <= 26;
        leftTotal += left;
        pairsTotal += static_cast<int>(pairs.size());
    }
    check(order, "size up: the bigger side matches exact big-number arithmetic");
    check(gaps, "size up: each tier keeps its gap (10%, 3%, 0.5%), checked exactly");
    check(texts, "size up: every expression reads as its form and numbers");
    check(lengths, "size up: every expression fits in 14 characters");
    check(caret && formsOk, "size up: superscripts, never ^");
    check(runs, "size up: never more than four in a row on one side");
    check(balance && std::abs(2 * leftTotal - pairsTotal) < pairsTotal / 20, "size up: about half are left-bigger");
    check(tiers, "size up: tiers 14/14/12");
    check(static_cast<int>(formsSeen.size()) == qp::kSizeForms, "size up: every form comes up");
    check(fresh, "size up: no pair comes up twice in a game");
}

// A small exact fraction for the tests, separate from qp::Rational.
struct TestFrac {
    long long n = 0, d = 1;

    static long long g(long long a, long long b)
    {
        a = a < 0 ? -a : a;
        b = b < 0 ? -b : b;
        while (b != 0) {
            const long long t = a % b;
            a = b;
            b = t;
        }
        return a == 0 ? 1 : a;
    }
    TestFrac() = default;
    TestFrac(long long num, long long den = 1)
    {
        if (den < 0) {
            num = -num;
            den = -den;
        }
        const long long k = g(num, den);
        n = num / k;
        d = den / k;
    }
    friend TestFrac operator+(const TestFrac& a, const TestFrac& b) { return TestFrac(a.n * (b.d / g(a.d, b.d)) + b.n * (a.d / g(a.d, b.d)), a.d / g(a.d, b.d) * b.d); }
    friend TestFrac operator-(const TestFrac& a, const TestFrac& b) { return a + TestFrac(-b.n, b.d); }
    friend TestFrac operator*(const TestFrac& a, const TestFrac& b)
    {
        const TestFrac x(a.n, b.d), y(b.n, a.d);
        return TestFrac(x.n * y.n, x.d * y.d);
    }
    friend TestFrac operator/(const TestFrac& a, const TestFrac& b) { return a * TestFrac(b.d, b.n); }
    friend bool operator==(const TestFrac& a, const TestFrac& b) { return a.n == b.n && a.d == b.d; }
    friend bool operator<(const TestFrac& a, const TestFrac& b) { return a.n * b.d < b.n * a.d; }
    TestFrac abs() const { return TestFrac(n < 0 ? -n : n, d); }
    double value() const { return static_cast<double>(n) / static_cast<double>(d); }
};

// Every roll of `count` dice with `sides` sides, in turn.
void forEachRoll(int count, int sides, const std::function<void(const std::vector<int>&)>& visit)
{
    std::vector<int> roll(static_cast<std::size_t>(count), 1);
    for (;;) {
        visit(roll);
        int i = 0;
        while (i < count && roll[static_cast<std::size_t>(i)] == sides)
            roll[static_cast<std::size_t>(i++)] = 1;
        if (i == count)
            return;
        ++roll[static_cast<std::size_t>(i)];
    }
}

// Average of payoff over every roll of `count` dice.
TestFrac averageOverRolls(int count, int sides, const std::function<TestFrac(const std::vector<int>&)>& payoff)
{
    TestFrac total(0);
    long long rolls = 0;
    forEachRoll(count, sides, [&](const std::vector<int>& r) {
        total = total + payoff(r);
        ++rolls;
    });
    return total / TestFrac(rolls);
}

// Cards 0..51: rank 1 (ace) to 13 (king), suit 0 hearts, 1 diamonds, 2 clubs, 3 spades.
int cardRank(int c) { return c % 13 + 1; }
int cardSuit(int c) { return c / 13; }
bool cardRed(int c) { return cardSuit(c) < 2; }
bool cardFace(int c) { return cardRank(c) >= 11; }

// Average of payoff over every ordered pair of different cards from the top of the deck.
TestFrac averageOverTwoCards(const std::function<TestFrac(int, int)>& payoff)
{
    TestFrac total(0);
    for (int a = 0; a < 52; ++a)
        for (int b = 0; b < 52; ++b)
            if (a != b)
                total = total + payoff(a, b);
    return total / TestFrac(52 * 51);
}

TestFrac averageOverOneCard(const std::function<TestFrac(int)>& payoff)
{
    TestFrac total(0);
    for (int a = 0; a < 52; ++a)
        total = total + payoff(a);
    return total / TestFrac(52);
}

// The fair price of a bet, worked out again from its kind and params by enumeration or exact recursion.
TestFrac bruteFairPrice(const qp::FairBet& bet)
{
    using K = qp::FairKind;
    const std::vector<int>& p = bet.params;
    auto pays = [](bool win, int P) { return TestFrac(win ? P : 0); };
    switch (bet.kind) {
    case K::DiceThreshold:
        return averageOverRolls(2, 6, [&](const std::vector<int>& r) { return pays(r[0] + r[1] >= p[1], p[0]); });
    case K::CardPair:
        return averageOverTwoCards([&](int a, int b) {
            const bool same = p[1] == 0 ? cardRed(a) == cardRed(b) : p[1] == 1 ? cardSuit(a) == cardSuit(b)
                                                                               : cardRank(a) == cardRank(b);
            return pays(same, p[0]);
        });
    case K::CoinsExactly: {
        TestFrac total(0);
        for (int mask = 0; mask < (1 << p[1]); ++mask) {
            int heads = 0;
            for (int i = 0; i < p[1]; ++i)
                heads += (mask >> i) & 1;
            total = total + pays(heads == p[2], p[0]);
        }
        return total / TestFrac(1LL << p[1]);
    }
    case K::CardUnion:
        return averageOverOneCard([&](int c) {
            const int r = cardRank(c);
            const bool inGroup = p[1] == 0 ? cardFace(c) : p[1] == 1 ? r == 1 : p[1] == 2 ? (r == 1 || cardFace(c))
                                                                                        : (r <= 10 && r % 2 == 0);
            return pays(inGroup || cardSuit(c) == p[2], p[0]);
        });
    case K::AnyFace:
        return averageOverRolls(p[1], 6, [&](const std::vector<int>& r) {
            return pays(std::find(r.begin(), r.end(), p[2]) != r.end(), p[0]);
        });
    case K::ThreeDiceTotal:
        return averageOverRolls(3, 6, [&](const std::vector<int>& r) { return pays(r[0] + r[1] + r[2] == p[1], p[0]); });
    case K::BothFromGroup:
        return averageOverTwoCards([&](int a, int b) {
            auto in = [&](int c) {
                return p[1] == 0 ? cardFace(c) : p[1] == 1 ? cardRank(c) == 1 : p[1] == 2 ? cardSuit(c) == 0
                                                                                        : (cardRank(c) == 1 || cardFace(c));
            };
            return pays(in(a) && in(b), p[0]);
        });
    case K::DiceProduct:
        return averageOverRolls(2, 6, [&](const std::vector<int>& r) { return pays(r[0] * r[1] >= p[1], p[0]); });
    case K::DiceDifference:
        return averageOverRolls(2, p[1], [&](const std::vector<int>& r) { return TestFrac(p[0] * std::abs(r[0] - r[1])); });
    case K::DiceMinMax:
        return averageOverRolls(2, p[1], [&](const std::vector<int>& r) {
            return TestFrac(p[0] * (p[2] == 0 ? std::min(r[0], r[1]) : std::max(r[0], r[1])));
        });
    case K::DistinctFaces:
        return averageOverRolls(p[1], 6, [&](const std::vector<int>& r) {
            return TestFrac(p[0] * static_cast<long long>(std::set<int>(r.begin(), r.end()).size()));
        });
    case K::DiceCall:
        return averageOverRolls(2, 6, [&](const std::vector<int>& r) { return TestFrac(p[0] * std::max(r[0] + r[1] - p[1], 0)); });
    case K::DiePut:
        return averageOverRolls(1, p[2], [&](const std::vector<int>& r) { return TestFrac(p[0] * std::max(p[1] - r[0], 0)); });
    case K::TwoSided:
        return averageOverOneCard([&](int c) {
            const bool win = p[2] == 0 ? cardRed(c) : p[2] == 1 ? cardSuit(c) == 0 : (cardRed(c) && cardFace(c));
            const bool lose = p[3] == 0 ? cardSuit(c) == 2 : p[3] == 1 ? (!cardRed(c) && cardRank(c) == 1)
                                                         : p[3] == 2 ? cardSuit(c) == 3 : !cardRed(c);
            return TestFrac((win ? p[0] : 0) - (lose ? p[1] : 0));
        });
    case K::UrnPair: {
        TestFrac total(0);
        long long draws = 0;
        for (int a = 1; a <= p[1]; ++a)
            for (int b = 1; b <= p[1]; ++b)
                if (a != b) {
                    total = total + TestFrac(p[0] * (p[2] == 0 ? std::max(a, b) : std::min(a, b)));
                    ++draws;
                }
        return total / TestFrac(draws);
    }
    case K::CardPoints:
        return averageOverOneCard([&](int c) {
            const int r = cardRank(c);
            return TestFrac(p[0] * (r == 1 ? p[1] : r >= 11 ? p[2] : r));
        });
    case K::CallAfterReveal:
        return averageOverRolls(1, 6, [&](const std::vector<int>& r) { return TestFrac(p[0] * std::max(p[2] + r[0] - p[1], 0)); });
    case K::KeepOrTake:
        // Backward induction: after the roll, take whichever is worth more.
        return averageOverRolls(1, p[2], [&](const std::vector<int>& r) { return TestFrac(std::max(p[0] * r[0], p[1])); });
    case K::UntilAce: {
        // Every placement of the aces among the n cards is equally likely.
        TestFrac total(0);
        long long placements = 0;
        for (int mask = 0; mask < (1 << p[1]); ++mask) {
            int bits = 0;
            for (int i = 0; i < p[1]; ++i)
                bits += (mask >> i) & 1;
            if (bits != p[2])
                continue;
            int first = 0;
            while (((mask >> first) & 1) == 0)
                ++first;
            total = total + TestFrac(p[0] * (first + 1));
            ++placements;
        }
        return total / TestFrac(placements);
    }
    case K::UntilHigh: {
        // E = Σ_{f<t} (f + E)/s + Σ_{f≥t} f/s, so E × (s − t + 1)/s = (1 + … + s)/s.
        const int s = p[2], t = p[1];
        TestFrac all(0);
        for (int f = 1; f <= s; ++f)
            all = all + TestFrac(f, s);
        const TestFrac e = all / TestFrac(s - t + 1, s);
        return TestFrac(p[0]) * e;
    }
    case K::RerollFee: {
        // The second roll is final; the first is kept only when it beats the reroll's value less the fee.
        const int m = p[0], c = p[1], s = p[2];
        const TestFrac second = averageOverRolls(1, s, [&](const std::vector<int>& r) { return TestFrac(m * r[0]); });
        const TestFrac reroll = second - TestFrac(c);
        return averageOverRolls(1, s, [&](const std::vector<int>& r) {
            const TestFrac keep(m * r[0]);
            return keep < reroll ? reroll : keep;
        });
    }
    case K::AtLeastOneGiven: {
        TestFrac total(0);
        long long kept = 0;
        forEachRoll(2, 6, [&](const std::vector<int>& r) {
            if (r[0] == p[1] || r[1] == p[1]) {
                total = total + TestFrac(p[0] * (r[0] + r[1]));
                ++kept;
            }
        });
        return total / TestFrac(kept);
    }
    }
    return TestFrac(-999999);
}

// Whether a bet's prompt names the numbers and groups that bruteFairPrice reads from its params.
bool fairPromptStates(const qp::FairBet& bet)
{
    using K = qp::FairKind;
    const std::vector<int>& p = bet.params;
    auto has = [&](const std::string& s) { return bet.prompt.find(s) != std::string::npos; };
    auto num = [&](int i) { return has(std::to_string(p[static_cast<std::size_t>(i)])); };
    auto dollars = [&](int i) { return has("$" + std::to_string(p[static_cast<std::size_t>(i)])); };
    static const char* const suits[] = {"heart", "diamond", "club", "spade"};
    switch (bet.kind) {
    case K::DiceThreshold: return dollars(0) && has("two dice total " + std::to_string(p[1]) + " or more");
    case K::CardPair: {
        static const char* const rel[] = {"same colour", "same suit", "same rank"};
        return dollars(0) && has(rel[p[1]]);
    }
    case K::CoinsExactly: return dollars(0) && has(std::to_string(p[1]) + " coins show exactly " + std::to_string(p[2]) + " head");
    case K::CardUnion: {
        static const char* const g[] = {"is a face card,", "is an ace,", "is an ace or face card,", "is an even number card,"};
        return dollars(0) && has(g[p[1]]) && has(std::string("or a ") + suits[p[2]] + ".");
    }
    case K::AnyFace: return dollars(0) && has("at least one of " + std::to_string(p[1]) + " dice shows a " + std::to_string(p[2]));
    case K::ThreeDiceTotal: return dollars(0) && has("three dice total exactly " + std::to_string(p[1]) + ".");
    case K::BothFromGroup: {
        static const char* const g[] = {"both face cards.", "both aces.", "both hearts.", "both aces or face cards"};
        return dollars(0) && has(g[p[1]]);
    }
    case K::DiceProduct: return dollars(0) && has("product of two dice is " + std::to_string(p[1]) + " or more");
    case K::DiceDifference: return has("Two " + std::to_string(p[1]) + "-sided") && dollars(0) && has("difference");
    case K::DiceMinMax:
        return has("Two " + std::to_string(p[1]) + "-sided") && dollars(0) && has(p[2] == 0 ? "the smaller" : "the larger");
    case K::DistinctFaces: return has("Roll " + std::to_string(p[1]) + " dice") && dollars(0) && has("different number");
    case K::DiceCall: return has("Two dice") && dollars(0) && has("total is above " + std::to_string(p[1]));
    case K::DiePut: return has(std::to_string(p[2]) + "-sided") && dollars(0) && has("below " + std::to_string(p[1]));
    case K::TwoSided: {
        static const char* const win[] = {"if it is red,", "if it is a heart,", "if it is a red face card,"};
        static const char* const lose[] = {"if it is a club.", "if it is a black ace.", "if it is a spade.", "if it is black."};
        return has("win $" + std::to_string(p[0]) + " " + win[p[2]]) && has("lose $" + std::to_string(p[1]) + " " + lose[p[3]]);
    }
    case K::UrnPair:
        return has("1 to " + std::to_string(p[1])) && has("without replacement") && dollars(0)
               && has(p[2] == 0 ? "the larger" : "the smaller");
    case K::CardPoints:
        return dollars(0) && has("Ace " + std::to_string(p[1]) + ",") && has("K " + std::to_string(p[2]) + " each");
    case K::CallAfterReveal:
        return has("first shows " + std::to_string(p[2])) && dollars(0) && has("above " + std::to_string(p[1]));
    case K::KeepOrTake:
        return has(std::to_string(p[2]) + "-sided") && dollars(0) && has("fixed $" + std::to_string(p[1]));
    case K::UntilAce:
        return has(std::to_string(p[1]) + " cards, " + std::to_string(p[2]) + " of them") && dollars(0) && has("ace included");
    case K::UntilHigh:
        return has(std::to_string(p[2]) + "-sided") && has("shows " + std::to_string(p[1]) + " or more") && dollars(0);
    case K::RerollFee:
        return has(std::to_string(p[2]) + "-sided") && dollars(0) && has("pay $" + std::to_string(p[1]) + " once to reroll");
    case K::AtLeastOneGiven: return has("at least one shows a " + std::to_string(p[1])) && dollars(0) && has("the total");
    }
    return false;
}

void testFairPrice()
{
    bool fairOk = true, correctOk = true, gapOk = true, labelsOk = true, promptsOk = true, tierOk = true;
    bool statesOk = true, rerollOk = true;
    std::string badPrompt;
    std::string firstBad;
    for (int kind = 0; kind < qp::kFairKinds; ++kind) {
        for (std::uint64_t seed = 1; seed <= 40; ++seed) {
            qp::Random rng(seed * 131 + static_cast<std::uint64_t>(kind));
            const qp::FairBet bet = qp::generateFairBet(rng, static_cast<qp::FairKind>(kind));
            const TestFrac truth = bruteFairPrice(bet);
            const bool ok = bet.fair.num() == truth.n && bet.fair.den() == truth.d;
            if (!ok && firstBad.empty())
                firstBad = std::string(qp::fairKindName(bet.kind)) + ": " + bet.prompt + " core " + bet.fair.toString()
                           + " vs " + std::to_string(truth.n) + "/" + std::to_string(truth.d);
            fairOk = fairOk && ok;
            correctOk = correctOk && bet.choices.size() == 5 && bet.correct >= 0 && bet.correct < 5
                        && bet.choices[static_cast<std::size_t>(bet.correct)] == bet.fair;
            for (std::size_t i = 0; i < bet.choices.size(); ++i)
                for (std::size_t j = i + 1; j < bet.choices.size(); ++j) {
                    const TestFrac a(bet.choices[i].num(), bet.choices[i].den());
                    const TestFrac b(bet.choices[j].num(), bet.choices[j].den());
                    const TestFrac gap = (a - b).abs();
                    const TestFrac big = a.abs() < b.abs() ? b.abs() : a.abs();
                    gapOk = gapOk && !(gap < TestFrac(1, 4)) && !(gap * TestFrac(100) < big * TestFrac(8))
                            && qp::formatFairPrice(bet.choices[i]) != qp::formatFairPrice(bet.choices[j]);
                }
            int empty = 0;
            for (const std::string& m : bet.mistakes)
                empty += m.empty();
            labelsOk = labelsOk && bet.mistakes.size() == 5 && empty == 1
                       && bet.mistakes[static_cast<std::size_t>(bet.correct)].empty() && !bet.working.empty();
            promptsOk = promptsOk && codePoints(bet.prompt) <= 140 && bet.prompt.find('^') == std::string::npos
                        && bet.working.find('^') == std::string::npos;
            tierOk = tierOk && bet.tier == (kind < 8 ? 1 : kind < 16 ? 2 : 3);
            if (!fairPromptStates(bet)) {
                statesOk = false;
                if (badPrompt.empty())
                    badPrompt = " (" + bet.prompt + ")";
            }
            // A reroll for a fee must beat keeping the lowest roll, or there is no choice to make.
            if (bet.kind == qp::FairKind::RerollFee)
                rerollOk = rerollOk && TestFrac(bet.params[0]) < TestFrac(bet.params[0] * (bet.params[2] + 1), 2) - TestFrac(bet.params[1]);
        }
    }
    check(fairOk, "fair price: every kind matches enumeration or exact recursion" + (firstBad.empty() ? "" : " (" + firstBad + ")"));
    check(correctOk, "fair price: the marked choice is the fair price");
    check(gapOk, "fair price: choices at least $0.25 and 8% apart, and distinct to the cent");
    check(labelsOk, "fair price: every wrong choice names its mistake");
    check(promptsOk, "fair price: prompts fit a phone (140 characters) and use no ^");
    check(tierOk, "fair price: kinds 1–8 tier 1, 9–16 tier 2, 17–22 tier 3");
    check(statesOk, "fair price: every prompt states the numbers and groups its game is priced on" + badPrompt);
    check(rerollOk, "fair price: a paid reroll always beats keeping the lowest roll");

    // The until-high recursion against a long truncated series: P(stop at roll r) × E[total | stop at r].
    bool series = true;
    for (int s : {6, 8})
        for (int t = 2; t <= s; ++t) {
            qp::FairBet bet;
            bet.kind = qp::FairKind::UntilHigh;
            bet.params = {1, t, s};
            const double exact = bruteFairPrice(bet).value();
            const double q = static_cast<double>(t - 1) / s, pStop = 1.0 - q;
            const double missMean = (t - 1) / 2.0 + 0.5, hitMean = (t + s) / 2.0;
            double sum = 0, weight = pStop;
            for (int r = 1; r < 4000; ++r) {
                sum += weight * ((r - 1) * (t > 1 ? missMean : 0.0) + hitMean);
                weight *= q;
            }
            series = series && std::fabs(sum - exact) < 1e-9;
        }
    check(series, "fair price: roll-until recursion agrees with the summed series");

    bool papers = true;
    for (std::uint64_t seed = 1; seed <= 100; ++seed) {
        qp::Random rng(seed * 977);
        const auto paper = qp::generateFairPricePaper(rng);
        std::set<int> kinds;
        int counts[4] = {0, 0, 0, 0};
        int lastTier = 1;
        for (const auto& b : paper) {
            kinds.insert(static_cast<int>(b.kind));
            ++counts[b.tier];
            papers = papers && b.tier >= lastTier;
            lastTier = b.tier;
        }
        papers = papers && paper.size() == static_cast<std::size_t>(qp::kFairPriceQuestions) && kinds.size() == paper.size()
                 && counts[1] == 7 && counts[2] == 7 && counts[3] == 6;
    }
    check(papers, "fair price: papers run 7/7/6 by tier, no kind twice");
    check(qp::formatFairPrice(qp::Rational(25, 6)) == "$4.17" && qp::formatFairPrice(qp::Rational(-3, 2)) == "\xE2\x88\x92$1.50"
              && qp::formatFairPrice(qp::Rational(7)) == "$7.00",
          "fair price: prices print to the cent with a real minus sign");
}

// Every answer a Whole Numbers puzzle allows, found by brute force over generous bounds from its params alone.
// For "largest" and "smallest" puzzles the list holds every candidate; the test then takes the extreme.
std::vector<long long> bruteWholeAnswers(const qp::WholePuzzle& w)
{
    using K = qp::WholeKind;
    const std::vector<long long>& p = w.params;
    std::vector<long long> out;
    const long long big = 1000;
    switch (w.kind) {
    case K::CountAndCost:
        for (long long x = 0; x <= big; ++x)
            for (long long y = 0; y <= big; ++y)
                if (x >= 1 && y >= 1 && x + y == p[2] && p[0] * x + p[1] * y == p[3])
                    out.push_back(x);
        break;
    case K::SumProduct:
        for (long long a = 0; a <= big; ++a)
            for (long long b = a; b <= big; ++b)
                if (a + b == p[0] && a * b == p[1])
                    out.push_back(b);
        break;
    case K::Ages:
        for (long long b = 0; b <= big; ++b) {
            const long long a = p[0] * b;
            if (a + p[1] == p[2] * (b + p[1]))
                out.push_back(a);
        }
        break;
    case K::ConsecutiveSum:
        for (long long s = 0; s <= big; ++s) {
            long long t = 0;
            for (long long i = 0; i < p[0]; ++i)
                t += s + i;
            if (t == p[1])
                out.push_back(p[2] == 0 ? s + p[0] - 1 : s);
        }
        break;
    case K::RatioSplit:
        for (long long x = 0; x <= p[2]; ++x) {
            const long long y = p[2] - x;
            if (p[1] * x == p[0] * y)
                out.push_back(y);
        }
        break;
    case K::TwoTermDiophantine:
        for (long long x = 1; x <= big; ++x)
            for (long long y = 1; y <= big; ++y)
                if (p[0] * x + p[1] * y == p[2])
                    out.push_back(x);
        break;
    case K::DigitRelation:
        for (long long n = 10; n <= 99; ++n) {
            const long long t = n / 10, u = n % 10;
            if (n == p[0] * (t + u) && (t > u ? t - u : u - t) == p[1])
                out.push_back(n);
        }
        break;
    case K::DivisibilityDigit: {
        long long place = 1;
        for (long long i = 0; i < p[1]; ++i)
            place *= 10;
        const bool leading = p[0] / place < 10; // the blank is the first digit
        for (long long d = 0; d <= 9; ++d)
            if (!(leading && d == 0) && (p[0] + d * place) % p[2] == 0)
                out.push_back(d);
        break;
    }
    case K::Remainders:
        for (long long n = 1; n <= 100000; ++n)
            if (n % p[0] == p[1] && n % p[2] == p[3])
                out.push_back(n);
        break;
    case K::DigitReverse:
        for (long long n = 10; n <= 99; ++n) {
            const long long rev = (n % 10) * 10 + n / 10;
            if (rev - n == p[0] && n / 10 + n % 10 == p[1])
                out.push_back(n);
        }
        break;
    case K::ThreeCoins:
        for (long long x = 1; x <= big; ++x)
            for (long long y = 1; x + y < p[3]; ++y) {
                const long long z = p[3] - x - y;
                bool extra = true;
                switch (p[5]) {
                case 1: extra = x > y; break;
                case 2: extra = x < y; break;
                case 3: extra = y > z; break;
                case 4: extra = y < z; break;
                default: break;
                }
                if (extra && p[0] * x + p[1] * y + p[2] * z == p[4])
                    out.push_back(z);
            }
        break;
    case K::DifferenceOfSquares:
        for (long long x = 2; x <= big; ++x)
            for (long long y = 1; y < x; ++y)
                if (x * x - y * y == p[0])
                    out.push_back(x);
        break;
    case K::Cryptarithm:
        for (long long a = 0; a <= 9; ++a)
            for (long long b = 0; b <= 9; ++b) {
                if (a < 1 || b < 1)
                    continue;
                const bool rel = p[1] == 0 ? a - b == p[2] : (a * b == p[2] && a > b);
                if ((10 * a + b) + (10 * b + a) == p[0] && rel)
                    out.push_back(10 * a + b);
            }
        break;
    case K::CountSolutions: {
        long long count = 0;
        for (long long x = 1; x <= big; ++x)
            for (long long y = 1; y <= big; ++y)
                count += p[0] * x + p[1] * y == p[2];
        out.push_back(count);
        break;
    }
    case K::DivisibleCount: {
        long long count = 0;
        for (long long n = 1; n <= p[0]; ++n)
            count += n % p[1] == 0 || n % p[2] == 0;
        out.push_back(count);
        break;
    }
    }
    return out;
}

void testWholeNumbers()
{
    using K = qp::WholeKind;
    bool answers = true, unique = true, prompts = true, tiers = true, papers = true;
    std::string firstBad;
    for (int kind = 0; kind < qp::kWholeKinds; ++kind) {
        for (std::uint64_t seed = 1; seed <= 30; ++seed) {
            qp::Random rng(seed * 4099 + static_cast<std::uint64_t>(kind));
            const qp::WholePuzzle w = qp::generateWholePuzzle(rng, static_cast<K>(kind));
            const std::vector<long long> all = bruteWholeAnswers(w);
            long long truth = -1;
            bool one = false;
            if (w.kind == K::DifferenceOfSquares) {
                // "The largest x": there are at least two, and the answer is the largest.
                one = all.size() >= 2;
                truth = all.empty() ? -1 : *std::max_element(all.begin(), all.end());
            } else if (w.kind == K::Remainders) {
                // "The smallest": the first one found.
                one = !all.empty();
                truth = all.empty() ? -1 : all.front();
            } else {
                one = all.size() == 1;
                truth = all.empty() ? -1 : all.front();
            }
            if ((!one || truth != w.answer) && firstBad.empty())
                firstBad = std::string(qp::wholeKindName(w.kind)) + ": " + w.prompt + " answer " + std::to_string(w.answer)
                           + ", found " + std::to_string(all.size());
            unique = unique && one;
            answers = answers && truth == w.answer;
            // The prompt carries the numbers it depends on.
            bool hasNumbers = true;
            auto has = [&](long long v) { return w.prompt.find(std::to_string(v)) != std::string::npos; };
            switch (w.kind) {
            case K::CountAndCost: hasNumbers = has(w.params[0]) && has(w.params[1]) && has(w.params[2]) && has(w.params[3]); break;
            case K::TwoTermDiophantine:
            case K::CountSolutions: hasNumbers = has(w.params[0]) && has(w.params[1]) && has(w.params[2]); break;
            case K::DifferenceOfSquares: hasNumbers = has(w.params[0]); break;
            case K::DivisibilityDigit: {
                const auto blank = w.prompt.find("\xE2\x96\xA1");
                hasNumbers = has(w.params[2]) && blank != std::string::npos
                             && (blank == 0) == (w.prompt.find("nonzero") != std::string::npos);
                break;
            }
            case K::DivisibleCount: hasNumbers = has(w.params[0]) && has(w.params[1]) && has(w.params[2]); break;
            case K::Remainders: hasNumbers = has(w.params[0]) && has(w.params[1]) && has(w.params[2]) && has(w.params[3]); break;
            default: hasNumbers = has(w.params[0]); break;
            }
            prompts = prompts && hasNumbers && codePoints(w.prompt) <= 170 && !w.working.empty()
                      && w.prompt.find('^') == std::string::npos;
            tiers = tiers && w.tier == kind / 5 + 1;
        }
    }
    check(answers, "whole numbers: every answer matches brute force" + (firstBad.empty() ? "" : " (" + firstBad + ")"));
    check(unique, "whole numbers: exactly one answer (or the asked extreme of several)");
    check(prompts, "whole numbers: prompts carry their numbers and use no ^");
    check(tiers, "whole numbers: five kinds to a tier");
    for (std::uint64_t seed = 1; seed <= 60; ++seed) {
        qp::Random rng(seed * 61);
        const auto paper = qp::generateWholeNumbersPaper(rng);
        std::set<int> kinds;
        int lastTier = 1;
        for (const auto& w : paper) {
            kinds.insert(static_cast<int>(w.kind));
            papers = papers && w.tier >= lastTier;
            lastTier = w.tier;
        }
        papers = papers && paper.size() == static_cast<std::size_t>(qp::kWholeQuestions) && kinds.size() == paper.size();
    }
    check(papers, "whole numbers: 15 puzzles, five a tier in order, each kind once");
}

void testSwitching()
{
    // The test's own rule tables for 1–9 without 5.
    const std::set<int> odd = {1, 3, 7, 9}, low = {1, 2, 3, 4}, prime = {2, 3, 7};
    auto left = [&](int rule, int d) {
        return rule == 0 ? odd.count(d) > 0 : rule == 1 ? low.count(d) > 0 : prime.count(d) > 0;
    };
    for (int phase = 0; phase < qp::kTwoRulesPhases; ++phase) {
        qp::Random rng(5150 + static_cast<std::uint64_t>(phase));
        const int count = 3000;
        const auto trials = qp::generateSwitchTrials(rng, phase, count);
        bool flags = trials.size() == static_cast<std::size_t>(count), digits = true, pattern = true;
        int switches = 0, incongruent = 0, run = 0, longest = 0, rule2 = 0;
        for (std::size_t i = 0; i < trials.size(); ++i) {
            const auto& t = trials[i];
            digits = digits && t.digit >= 1 && t.digit <= 9 && t.digit != 5 && t.rule >= 0 && t.rule <= (phase == 2 ? 2 : 1);
            const bool answer = left(t.rule, t.digit);
            const int other = t.rule == 0 ? 1 : 0;
            const bool incong = answer != left(other, t.digit);
            const bool sw = i > 0 && t.rule != trials[i - 1].rule;
            flags = flags && t.answerLeft == answer && t.incongruent == incong && t.switched == sw
                    && qp::switchAnswerLeft(t.rule, t.digit) == answer;
            switches += sw;
            incongruent += incong;
            rule2 += t.rule == 2;
            run = (i > 0 && answer == left(trials[i - 1].rule, trials[i - 1].digit)) ? run + 1 : 1;
            longest = std::max(longest, run);
            if (phase == 0)
                pattern = pattern && t.rule == static_cast<int>((i / 2) % 2);
        }
        const std::string tag = " (phase " + std::to_string(phase) + ")";
        check(flags && digits, "two rules: answers, switches and incongruence match the test's own tables" + tag);
        const double rate = static_cast<double>(switches) / (count - 1);
        const double target = phase == 2 ? 0.6 : 0.5; // as the rules say
        check(std::fabs(rate - target) <= 0.05 && std::fabs(qp::switchRate(phase) - target) < 1e-12, "two rules: switch rate on target" + tag);
        check(std::fabs(static_cast<double>(incongruent) / count - 0.5) <= 0.05, "two rules: about half incongruent" + tag);
        check(longest <= 4, "two rules: never five answers in a row on one side" + tag);
        if (phase == 0)
            check(pattern, "two rules: phase 0 runs AABB");
        if (phase == 2)
            check(rule2 > count / 4 && rule2 < count / 2, "two rules: phase 2 brings in the prime rule");
        if (phase < 2)
            check(rule2 == 0, "two rules: no prime rule before phase 2" + tag);
    }
}

void testLookBack()
{
    // Rescan each block with a ring buffer of the last n + 1 letters.
    bool flagsOk = true, firstOk = true, sharesOk = true, sizesOk = true, lettersOk = true;
    for (std::uint64_t seed = 1; seed <= 300; ++seed) {
        qp::Random rng(seed * 313);
        const auto blocks = qp::generateLookBack(rng);
        sizesOk = sizesOk && blocks.size() == static_cast<std::size_t>(qp::kLookBackBlocks);
        for (std::size_t bi = 0; bi < blocks.size(); ++bi) {
            const auto& b = blocks[bi];
            const int n = b.n;
            sizesOk = sizesOk && n == static_cast<int>(bi) + 1 && b.letters.size() == static_cast<std::size_t>(qp::kLookBackItems + n)
                      && b.target.size() == b.letters.size() && b.lure.size() == b.letters.size();
            std::vector<int> ring(static_cast<std::size_t>(n + 2), -1); // ring[k] = the letter k back
            int targets = 0, lures = 0;
            for (std::size_t i = 0; i < b.letters.size(); ++i) {
                const int c = b.letters[i];
                lettersOk = lettersOk && c >= 0 && c < qp::kLookBackLetterCount;
                for (std::size_t k = ring.size() - 1; k > 0; --k)
                    ring[k] = ring[k - 1];
                ring[0] = c;
                const bool isTarget = ring[static_cast<std::size_t>(n)] == c;
                const bool nearMiss = (n >= 2 && ring[static_cast<std::size_t>(n - 1)] == c) || ring[static_cast<std::size_t>(n + 1)] == c;
                const bool isLure = !isTarget && nearMiss;
                flagsOk = flagsOk && b.target[i] == isTarget && b.lure[i] == isLure;
                if (static_cast<int>(i) < n)
                    firstOk = firstOk && !b.target[i];
                targets += isTarget;
                lures += isLure;
            }
            const double t = static_cast<double>(targets) / qp::kLookBackItems, l = static_cast<double>(lures) / qp::kLookBackItems;
            sharesOk = sharesOk && t >= 0.25 && t <= 0.35 && l >= 0.10 && targets == qp::kLookBackTargets && lures == qp::kLookBackLures;
        }
    }
    check(sizesOk && lettersOk, "look back: blocks 1-, 2- and 3-back of 20 + N letters");
    check(flagsOk, "look back: target and lure flags match a rescan (no accidental targets)");
    check(firstOk, "look back: the first N letters are never targets");
    check(sharesOk, "look back: 30% targets and 15% lures");
    check(qp::lookBackScore(0, 0, 0) == 0 && qp::lookBackScore(3, 5, 18) == 0 && qp::lookBackScore(18, 0, 18) == 100
              && qp::lookBackScore(12, 3, 18) == 50 && qp::lookBackScore(10, 0, 18) == 56,
          "look back: score = 100 × (hits − false alarms) / targets, floored at 0");
    check(std::string(qp::lookBackLetter(0)) == "B" && std::string(qp::lookBackLetter(7)) == "H", "look back: letter set");
}

std::string solveAlgorithms(const qp::ChallengeQuestion& q)
{
    // Recover only the displayed input and enumerate candidate solutions.
    std::string shown = q.prompt;
    for (std::size_t at; (at = shown.find("\xE2\x88\x92")) != std::string::npos;)
        shown.replace(at, 3, "-");
    std::istringstream input(shown);
    char delimiter;
    if (!(input >> delimiter) || delimiter != '[')
        return "";
    std::vector<int> a;
    do {
        int x;
        if (!(input >> x >> delimiter))
            return "";
        a.push_back(x);
    } while (delimiter == ',');
    if (delimiter != ']' || a.size() > 15)
        return "";
    std::string question;
    std::getline(input >> std::ws, question);
    const int n = static_cast<int>(a.size());
    int target, result = 0;
    if (std::sscanf(question.c_str(), "How many pairs of indices i < j have entries that sum to %d", &target) == 1) {
        for (int i = 0; i < n; ++i)
            for (int j = i + 1; j < n; ++j)
                result += a[i] + a[j] == target;
    } else if (question.find("longest strictly increasing subsequence") != std::string::npos) {
        for (int mask = 1; mask < (1 << n); ++mask) {
            int length = 0, last = INT_MIN;
            for (int i = 0; i < n; ++i) {
                if (!(mask & (1 << i)))
                    continue;
                if (a[i] <= last) {
                    length = 0;
                    break;
                }
                last = a[i];
                ++length;
            }
            result = std::max(result, length);
        }
    } else {
        int width = 0;
        const bool count = std::sscanf(question.c_str(), "How many nonempty contiguous blocks sum to %d", &target) == 1;
        if (!count) {
            result = INT_MIN;
            if (question.find("any length") == std::string::npos
                && std::sscanf(question.c_str(), "What is the largest sum of exactly %d", &width) != 1)
                return "";
        }
        for (int i = 0; i < n; ++i) {
            for (int j = i + 1; j <= n; ++j) {
                if (width && j - i != width)
                    continue;
                const int sum = std::accumulate(a.begin() + i, a.begin() + j, 0);
                if (count)
                    result += sum == target;
                else
                    result = std::max(result, sum);
            }
        }
    }
    return std::to_string(result);
}

// Compare each displayed estimate with the unrounded answer. The runner-up
// must be at least twice as far from the truth, even on a stretch item.
std::string closestChoice(const qp::ChallengeQuestion& q, int total, int count, int low, int high, bool percent)
{
    if (low > high)
        std::swap(low, high);
    std::string answer;
    int best = INT_MAX, second = INT_MAX;
    for (const auto& option : q.choices) {
        int value;
        if (std::sscanf(option.c_str(), "%d", &value) != 1 || value <= low || value >= high
            || std::to_string(value) + (percent ? "%" : "") != option)
            return "";
        const int distance = std::abs(value * count - total);
        if (distance < best) {
            second = best;
            best = distance;
            answer = option;
        } else
            second = std::min(second, distance);
    }
    return best > 0 && best <= second / 2 ? answer : "";
}

// Read back the displayed questions so the check covers wording and option labels.
std::string solveChallenge(const qp::ChallengeQuestion& q)
{
    if (q.kind == "Algorithms")
        return solveAlgorithms(q);
    if (q.kind == "Exact Maths") {
        std::istringstream input(q.prompt);
        int a, b, delta;
        int extra = 0;
        if (std::sscanf(q.prompt.c_str(), "After a %d%% increase, the result is %d.", &a, &b) == 2
            || std::sscanf(q.prompt.c_str(), "After a %d%% increase followed by adding %d, the result is %d.", &a, &extra, &b) == 3) {
            for (int x = 1; x <= 1000; ++x)
                if ((100 + a) * x + 100 * extra == 100 * b)
                    return std::to_string(x);
            return "";
        }
        if (std::sscanf(q.prompt.c_str(), "%d%% of %d, plus %d", &a, &b, &delta) == 3) {
            const int hundredths = a * b + 100 * delta;
            return hundredths % 100 == 0 ? std::to_string(hundredths / 100) : "";
        }
        std::string times, sign;
        if (!(input >> a >> times >> b >> sign >> delta) || times != "×" || (sign != "+" && sign != "−"))
            return "";
        int result = sign == "+" ? delta : -delta;
        for (int i = 0; i < b; ++i)
            result += a;
        return std::to_string(result);
    }
    if (q.kind == "Number Pattern") {
        // Inspect the parity subsequences separately.
        std::istringstream input(q.prompt);
        input.ignore(100, '\n');
        std::vector<int> values;
        int value;
        while (input >> value) {
            values.push_back(value);
            input.ignore(1);
        }
        const auto n = values.size();
        if (q.prompt.find("Odd positions rise, even ones fall.") == 0) {
            if (n != 6 && n != 7)
                return "";
            if (values[2] <= values[0] || values[3] >= values[1])
                return "";
            const int growth = values[4] - 2 * values[2] + values[0];
            if (growth <= 0 || growth != 2 * values[3] - values[1] - values[5])
                return "";
            if (n == 7 && values[6] - 2 * values[4] + values[2] != growth)
                return "";
            if (q.prompt.find("by a constant") == std::string::npos
                && q.prompt.find("by " + std::to_string(growth) + ".") == std::string::npos)
                return "";
            // Third differences vanish for these quadratic subsequences.
            return std::to_string(3 * values[n - 2] - 3 * values[n - 4] + values[n - 6]);
        }
        if (q.prompt.find("Odd and even positions") == 0) {
            if (n != 6 && n != 7)
                return "";
            for (std::size_t i = 4; i < n; ++i)
                if (2 * values[i - 2] != values[i - 4] + values[i])
                    return "";
            return std::to_string(2 * values[n - 2] - values[n - 4]);
        }
        if (n != 5 && n != 6)
            return "";
        const int step = values[2] - values[0];
        for (std::size_t i = 3; i < n; ++i)
            if (values[i] - values[i - 2] != step)
                return "";
        return std::to_string(values[n - 2] + step);
    }
    if (q.kind == "Code Trace") {
        int start, n, add;
        int threshold, sub;
        if (std::sscanf(q.prompt.c_str(), "Start at %d. Repeat %d times: if below %d, add %d. Otherwise subtract %d.",
                        &start, &n, &threshold, &add, &sub) == 5) {
            // The threshold rule is addition modulo (add + sub) on [threshold - sub, threshold + add).
            const int low = threshold - sub;
            if (start < low || start >= threshold + add)
                return "";
            return std::to_string(low + (start - low + n * add) % (add + sub));
        }
        std::istringstream input(q.prompt);
        input.ignore(40, '=');
        if (!(input >> start))
            return "";
        input.ignore(20, '.');
        std::string repeat;
        if (!(input >> repeat >> n) || repeat != "Repeat")
            return "";
        input.ignore(100, '+');
        if (!(input >> add))
            return "";
        // Search backwards from every offered result through both inverse branches.
        std::function<bool(int, int)> reachesStart = [&](int value, int remaining) {
            if (remaining == 0)
                return value == start;
            return reachesStart(2 * value, remaining - 1)
                   || (value > add && (value - add) % 4 == 2 && reachesStart((value - add) / 2, remaining - 1));
        };
        std::string match;
        for (const auto& choice : q.choices)
            if (reachesStart(std::stoi(choice), n))
                match += choice;
        return match;
    }
    if (q.kind == "Data Shift") {
        if (q.prompt.find("closest") != std::string::npos) {
            int a, b, c = 0, x, y, z = 0;
            const int fields = std::sscanf(q.prompt.c_str(), "%d readings average %d, %d average %d, and %d average %d.",
                                           &a, &x, &b, &y, &c, &z);
            if (fields != (q.level == "Stretch" ? 6 : 4) || a <= 0 || b <= 0 || c < 0)
                return "";
            std::vector<int> readings(a, x);
            readings.insert(readings.end(), b, y);
            readings.insert(readings.end(), c, z);
            return closestChoice(q, std::accumulate(readings.begin(), readings.end(), 0),
                                 static_cast<int>(readings.size()), x, y, false);
        }
        int n, average, oldValue, newValue;
        int extra, target;
        if (std::sscanf(q.prompt.c_str(), "The mean of %d readings is %d. Replace %d with %d and add a reading of %d.",
                        &n, &average, &oldValue, &newValue, &extra) == 5) {
            const int excess = extra - average + newValue - oldValue;
            return excess % (n + 1) == 0 ? std::to_string(average + excess / (n + 1)) : "";
        }
        if (std::sscanf(q.prompt.c_str(), "The mean of %d readings is %d. Replace %d with %d and add a reading to get a mean of %d.",
                        &n, &average, &oldValue, &newValue, &target) == 5) {
            for (int x = 1; x <= 240; ++x)
                if (n * average - oldValue + newValue + x == target * (n + 1))
                    return std::to_string(x);
            return "";
        }
        if (std::sscanf(q.prompt.c_str(), "The mean of %d readings is %d. An extra reading of %d was omitted.",
                        &n, &average, &newValue) == 3) {
            const int sum = n * average + newValue;
            return sum % (n + 1) == 0 ? std::to_string(sum / (n + 1)) : "";
        }
        if (std::sscanf(q.prompt.c_str(),
                        "The mean of %d readings is %d. One reading was recorded as %d but should be %d.",
                        &n, &average, &oldValue, &newValue) != 4)
            return "";
        const int sum = average * n - oldValue + newValue;
        return sum % n == 0 ? std::to_string(sum / n) : "";
    }
    if (q.kind == "Route Count") {
        int w, h, x, y;
        char rule[8];
        const auto question = q.prompt.find("How many paths");
        if (question == std::string::npos
            || std::sscanf(q.prompt.c_str(), "Walk %d steps east and %d north", &w, &h) != 2
            || std::sscanf(q.prompt.c_str() + question, "How many paths %7s (%d, %d)", rule, &x, &y) != 3)
            return "";
        const bool visit = std::string(rule) == "visit";
        const auto blocked = q.prompt.find("and avoid");
        int u = -1, v = -1;
        if (blocked != std::string::npos
            && std::sscanf(q.prompt.c_str() + blocked, "and avoid (%d, %d)", &u, &v) != 2)
            return "";
        const bool startEast = q.prompt.find("Start east.") != std::string::npos;
        const bool startNorth = q.prompt.find("Start north.") != std::string::npos;
        std::function<int(int, int, bool)> walk = [&](int i, int j, bool seen) -> int {
            if ((i == 1 && j == 0 && startNorth) || (i == 0 && j == 1 && startEast) || (i == u && j == v))
                return 0;
            seen = seen || (i == x && j == y);
            if (i == w && j == h)
                return seen == visit;
            return (i < w ? walk(i + 1, j, seen) : 0) + (j < h ? walk(i, j + 1, seen) : 0);
        };
        return std::to_string(walk(0, 0, false));
    }
    if (q.kind == "Sample Space") {
        int r, b, n, k;
        const auto threshold = q.prompt.find_last_of("0123456789");
        if (threshold == std::string::npos
            || std::sscanf(q.prompt.c_str(), "From %d red and %d blue tiles, draw %d", &r, &b, &n) != 3)
            return "";
        k = q.prompt[threshold] - '0';
        const bool conditional = q.prompt.find("Given at least one tile is red") != std::string::npos;
        const bool least = q.prompt.find("of at least") != std::string::npos;
        const bool most = q.prompt.find("at most") != std::string::npos;
        const bool exclude = q.prompt.find("anything except") != std::string::npos;
        int hit = 0, all = 0;
        // Enumerate ordered draws of individually numbered tiles.
        std::function<void(int, int, int)> draw = [&](int depth, int used, int red) {
            if (depth == n) {
                if (conditional && red == 0)
                    return;
                ++all;
                hit += least ? red >= k : most ? red <= k : exclude ? red != k : red == k;
                return;
            }
            for (int i = 0; i < r + b; ++i)
                if (!(used & (1 << i)))
                    draw(depth + 1, used | (1 << i), red + (i < r));
        };
        draw(0, 0, 0);
        if (q.prompt.find("percentage is closest") != std::string::npos)
            return closestChoice(q, 100 * hit, all, 0, 100, true);
        const int g = std::gcd(hit, all);
        return std::to_string(hit / g) + "/" + std::to_string(all / g);
    }
    std::istringstream input(q.prompt);
    int count;
    if (!(input >> count) || count < 4 || count > 6)
        return "";
    input.ignore(100, '.');
    struct Clue { char a, b; int delta; };
    std::vector<Clue> clues;
    for (int i = 1; i < count; ++i) {
        char a, b, dot;
        int gap;
        std::string word, direction;
        if (!(input >> a >> word >> gap >> word >> direction >> b >> dot))
            return "";
        clues.push_back({a, b, direction == "before" ? -gap : gap});
    }
    std::string question;
    std::getline(input, question);
    std::string order = std::string("ABCDEF").substr(0, count), answer;
    do {
        bool valid = true;
        for (const auto& clue : clues) {
            const int delta = static_cast<int>(order.find(clue.a)) - static_cast<int>(order.find(clue.b));
            if (delta != clue.delta) {
                valid = false;
                break;
            }
        }
        if (!valid)
            continue;
        if (!answer.empty())
            return ""; // A second ordering is ambiguous, even if it gives the same answer.
        char runner, other;
        int target;
        if (std::sscanf(question.c_str(), " What is the finishing position of %c", &runner) == 1)
            answer += std::to_string(order.find(runner) + 1);
        else if (std::sscanf(question.c_str(), " Counting from last as 1, who is number %d", &target) == 1
                 && target >= 1 && target <= count)
            answer += order.rbegin()[target - 1];
        else if (std::sscanf(question.c_str(), " How many runners finish between %c and %c", &runner, &other) == 2) {
            const auto first = std::min(order.find(runner), order.find(other));
            const auto last = std::max(order.find(runner), order.find(other));
            answer += std::to_string(last - first - 1);
        } else if (std::sscanf(question.c_str(), " Who finishes in position %d", &target) == 1 && target >= 1 && target <= 4)
            answer += order[target - 1];
        else
            return "";
    } while (std::next_permutation(order.begin(), order.end()));
    return answer;
}

void testChallenges()
{
    qp::ChallengeQuestion reversed;
    reversed.kind = "Data Shift";
    reversed.level = "Core";
    reversed.prompt = "12 readings average 90, 28 average 20. Which estimate is closest to the overall mean?";
    reversed.choices = {"35", "40", "45", "50"};
    check(solveChallenge(reversed) == "40", "estimate works when the higher mean comes first");
    reversed.prompt = "12 readings average 90, 28 average 21. Which estimate is closest to the overall mean?";
    check(solveChallenge(reversed).empty(), "reject an estimate too close to the midpoint");
    qp::Random rng(971);
    check(qp::challengePaper(rng, "unknown").empty(), "no paper for an unknown mode");
    const std::set<std::string> single{"routes", "logic", "samples", "maths", "pattern", "trace", "shift"};
    check(qp::challengePaper(rng, "optiver").empty(), "the firm papers live in mock.hpp");
    for (const auto& mode : single) {
        bool ok = true;
        std::set<int> positions;
        for (int trial = 0; trial < 75; ++trial) {
            const auto paper = qp::challengePaper(rng, mode);
            std::set<std::string> prompts;
            int estimates = 0;
            for (std::size_t i = 0; i < paper.size(); ++i) {
                const auto& q = paper[i];
                ok = ok && q.level == (i < 2 ? "Warm-up" : i < 6 ? "Core" : "Stretch");
                estimates += q.prompt.find("closest") != std::string::npos;
                prompts.insert(q.prompt);
                positions.insert(q.correct);
                std::set<std::string> options(q.choices.begin(), q.choices.end());
                const bool valid = options.size() == 4 && !options.count("") && q.choices.size() == 4
                                   && q.correct >= 0 && q.correct < 4 && !q.working.empty()
                                   && !q.prompt.empty() && q.choices[q.correct] == solveChallenge(q);
                if (ok && !valid)
                    std::cerr << mode << " question " << i + 1 << ": " << q.prompt << '\n';
                ok = ok && valid;
            }
            ok = ok && static_cast<int>(paper.size()) == qp::kChallengeQuestions && prompts.size() == paper.size()
                 && estimates == (mode == "samples" || mode == "shift" ? 2 : 0);
        }
        check(ok, mode + ": unique prompts, level progression, distinct choices and independently verified answers");
        check(positions.size() == 4, mode + ": every answer position is used");
    }
    // The skill only the mock assessments use.
    bool algorithmsOk = true;
    for (int i = 0; i < 1500; ++i) {
        const auto q = qp::challengeQuestion(rng, "algorithms", i % 5);
        algorithmsOk = algorithmsOk && q.choices[q.correct] == solveChallenge(q);
    }
    check(algorithmsOk, "algorithm questions match brute force");

    // A shuffled list alone can hide a giveaway: for example, always choosing
    // the largest fraction used to solve most complement questions.
    qp::Random balance(876);
    constexpr int trials = 500;
    for (const auto& mode : single) {
        int buttons[10][4]{}, ranks[10][4]{};
        for (int trial = 0; trial < trials; ++trial) {
            const auto paper = qp::challengePaper(balance, mode);
            if (paper.size() != 10)
                continue; // Reported in the structural checks above.
            for (int i = 0; i < 10; ++i) {
                const auto& q = paper[i];
                if (q.correct < 0 || q.correct >= 4 || q.choices.size() != 4)
                    continue;
                ++buttons[i][q.correct];
                if (mode == "logic")
                    continue;
                auto parseChoice = [](const std::string& option) {
                    const bool percent = !option.empty() && option.back() == '%';
                    auto value = qp::Rational::parse(percent ? option.substr(0, option.size() - 1) : option);
                    if (value && percent)
                        *value = *value / qp::Rational(100);
                    return value;
                };
                std::set<qp::Rational> values;
                for (const auto& option : q.choices) {
                    const auto value = parseChoice(option);
                    if (value && *value > 0 && (mode != "samples" || *value < 1))
                        values.insert(*value);
                }
                if (values.size() != 4) {
                    check(false, "invalid or equivalent answers: " + q.prompt);
                    continue;
                }
                const auto answer = *parseChoice(q.choices[q.correct]);
                ++ranks[i][std::distance(values.begin(), values.find(answer))];
            }
        }
        for (int i = 0; i < 10; ++i) {
            const std::string label = mode + " question " + std::to_string(i + 1);
            for (int j = 0; j < 4; ++j) {
                check(buttons[i][j] > trials * 0.15 && buttons[i][j] < trials * 0.35,
                      label + " correct button distribution");
                if (mode != "logic")
                    check(ranks[i][j] < trials * 0.5, label + " no dominant numeric rank");
            }
        }
    }
}

// ---- Quant Maths ----
// Each kind worked out a second way: enumeration, numerical integration, a search or explicit matrices.

double simpson(const std::function<double(double)>& f, double lo, double hi, int steps = 20000)
{
    const double h = (hi - lo) / steps;
    double sum = f(lo) + f(hi);
    for (int i = 1; i < steps; ++i)
        sum += f(lo + i * h) * (i % 2 ? 4 : 2);
    return sum * h / 3;
}

double leibniz(const std::vector<double>& m, int n)
{
    std::vector<int> order(n);
    std::iota(order.begin(), order.end(), 0);
    double total = 0;
    do {
        double term = 1;
        for (int i = 0; i < n; ++i) {
            term *= m[i * n + order[i]];
            for (int j = i + 1; j < n; ++j)
                if (order[j] < order[i])
                    term = -term;
        }
        total += term;
    } while (std::next_permutation(order.begin(), order.end()));
    return total;
}

// The lowest value of a one-dip function on an interval.
double lowest(const std::function<double(double)>& f, double lo, double hi)
{
    for (int i = 0; i < 100; ++i) {
        const double a = lo + (hi - lo) / 3, b = hi - (hi - lo) / 3;
        if (f(a) < f(b))
            hi = b;
        else
            lo = a;
    }
    return f((lo + hi) / 2);
}

// Slope, and correlation, of equally likely points.
struct Fit { double slope, correlation; };
Fit fit(const std::vector<std::pair<double, double>>& points)
{
    double mx = 0, my = 0, xx = 0, yy = 0, xy = 0;
    for (const auto& p : points) {
        mx += p.first / points.size();
        my += p.second / points.size();
    }
    for (const auto& p : points) {
        xx += (p.first - mx) * (p.first - mx);
        yy += (p.second - my) * (p.second - my);
        xy += (p.first - mx) * (p.second - my);
    }
    return {xy / xx, xy / std::sqrt(xx * yy)};
}

double variance(const std::vector<std::pair<double, double>>& valueAndChance)
{
    double m = 0, s = 0;
    for (const auto& v : valueAndChance) {
        m += v.first * v.second;
        s += v.first * v.first * v.second;
    }
    return s - m * m;
}

// Can n variables with this shared correlation exist? Elimination on the matrix meets no negative pivot.
bool possibleCorrelation(int n, double rho)
{
    std::vector<std::vector<double>> m(n, std::vector<double>(n, rho));
    for (int i = 0; i < n; ++i)
        m[i][i] = 1;
    for (int i = 0; i < n; ++i) {
        if (m[i][i] < 0)
            return false;
        for (int j = i + 1; j < n; ++j) {
            const double k = m[j][i] / m[i][i];
            for (int c = i; c < n; ++c)
                m[j][c] -= k * m[i][c];
        }
    }
    return true;
}

double quantExpected(const qp::QuantQuestion& q)
{
    using K = qp::QuantKind;
    const auto& p = q.params;
    const double kNone = 1e18;
    switch (q.kind) {
    case K::TwoSlopes: {
        // Points with x-variance 1 and exactly these two slopes, then their correlation.
        const double sy = std::sqrt(p[0] / p[1]), noise = std::sqrt(std::max(0.0, sy * sy - p[0] * p[0]));
        const Fit both = fit({{1, p[0] + noise}, {1, p[0] - noise}, {-1, -p[0] + noise}, {-1, -p[0] - noise}});
        return std::abs(both.slope - p[0]) < 1e-9 ? both.correlation : kNone;
    }
    case K::CopiedData: {
        // Run a real regression before and after the copying and scale the reported t-statistic.
        const auto tStat = [](int copies) {
            const int n = 4000;
            std::vector<std::pair<double, double>> points;
            for (int c = 0; c < copies; ++c)
                for (int i = 0; i < n; ++i)
                    points.push_back({i % 40, 0.01 * (i % 40) + ((i * 7919) % 101 - 50) / 10.0});
            const Fit line = fit(points);
            double mx = 0, my = 0, sxx = 0, rss = 0;
            for (const auto& a : points) {
                mx += a.first / points.size();
                my += a.second / points.size();
            }
            for (const auto& a : points) {
                sxx += (a.first - mx) * (a.first - mx);
                const double e = a.second - my - line.slope * (a.first - mx);
                rss += e * e;
            }
            return line.slope / std::sqrt(rss / (points.size() - 2) / sxx);
        };
        static std::map<int, double> ratio;
        const int k = static_cast<int>(p[1]);
        if (!ratio.count(k))
            ratio[k] = tStat(k) / tStat(1);
        return p[0] * ratio[k];
    }
    case K::LowestCorrelation:
        for (double c = -1; c <= 1; c += 1e-5)
            if (leibniz({1, p[0], c, p[0], 1, p[1], c, p[1], 1}, 3) >= -1e-12)
                return c;
        return kNone;
    case K::SumAndDifference: {
        const double s = p[0], t = p[1];
        return fit({{s + t, s - t}, {s - t, s + t}, {-s + t, -s - t}, {-s - t, -s + t}}).correlation;
    }
    case K::LeastVariance: {
        double best = 1e18, weight = 0;
        for (int i = 0; i <= 100000; ++i) {
            const double w = i / 100000.0, a = w * p[0], b = (1 - w) * p[1], v = a * a + b * b + 2 * p[2] * a * b;
            if (v < best) {
                best = v;
                weight = w;
            }
        }
        return 100 * weight;
    }
    case K::NoisyInput: {
        std::vector<std::pair<double, double>> points;
        for (double x : {-p[1], p[1]})
            for (double e : {-p[2], p[2]})
                points.push_back({x + e, p[0] * x});
        return fit(points).slope;
    }
    case K::UniformOrder: {
        const int n = static_cast<int>(p[0]), k = static_cast<int>(p[2]);
        // E = the integral of P(fewer than k of the points are below x).
        return p[1] * simpson([&](double x) {
            double fewer = 0;
            for (int j = 0; j < k; ++j) {
                double ways = 1;
                for (int i = 0; i < j; ++i)
                    ways = ways * (n - i) / (i + 1);
                fewer += ways * std::pow(x, j) * std::pow(1 - x, n - j);
            }
            return fewer;
        }, 0, 1, 400);
    }
    case K::BestGuessNormal: {
        const double z = (p[5] - p[2]) / p[3], r = p[4];
        const auto density = [&](double x) { return std::exp(-(x * x - 2 * r * x * z + z * z) / (2 * (1 - r * r))); };
        return p[0] + p[1] * simpson([&](double x) { return x * density(x); }, -9, 9, 2000) / simpson(density, -9, 9, 2000);
    }
    case K::RandomSum: {
        const int s = static_cast<int>(p[0]);
        std::vector<std::pair<double, double>> heads;
        for (int n = 1; n <= s; ++n) {
            double chance = std::pow(0.5, n) / s;
            for (int h = 0; h <= n; ++h) {
                heads.push_back({h, chance});
                chance = chance * (n - h) / (h + 1);
            }
        }
        return variance(heads);
    }
    case K::HighestSerial: {
        // The rule m·a − 1 is unbiased for one a only; find it from the exact spread of the highest of k out of 40.
        const int k = static_cast<int>(p[0]), total = 40;
        const auto choose = [](int n, int r) {
            double c = 1;
            for (int i = 0; i < r; ++i)
                c = c * (n - i) / (i + 1);
            return n < r ? 0.0 : c;
        };
        double mean = 0;
        for (int m = k; m <= total; ++m)
            mean += m * choose(m - 1, k - 1) / choose(total, k);
        return p[1] * (total + 1) / mean - 1;
    }
    case K::TwoStreams: {
        const double a = p[0], b = p[1];
        const double first = simpson([&](double t) { return a * std::exp(-a * t) * std::exp(-b * t); }, 0, 12, 20000);
        return 100 * std::pow(first, p[2]);
    }
    case K::ProductVariance: {
        std::vector<std::pair<double, double>> products;
        for (double x : {p[0] - p[1], p[0] + p[1]})
            for (double y : {p[2] - p[3], p[2] + p[3]})
                products.push_back({x * y, 0.25});
        return variance(products);
    }
    case K::FirstFailure:
        return simpson([&](double t) { return std::exp(-t / p[0]) * std::exp(-t / p[1]); }, 0, 500, 20000);
    case K::ManyAssets: {
        const int n = static_cast<int>(p[0]);
        double v = 0;
        for (int i = 0; i < n; ++i)
            for (int j = 0; j < n; ++j)
                v += p[1] / n * p[1] / n * (i == j ? 1 : p[2]);
        return std::sqrt(v);
    }
    case K::Determinant:
        return leibniz(p, 3);
    case K::LargestEigenvalue: {
        double largest = kNone;
        for (int l = -30; l <= 30; ++l)
            if (std::abs(leibniz({p[0] - l, p[1], p[2], p[3] - l}, 2)) < 1e-9)
                largest = l;
        return largest;
    }
    case K::FromEigenvalues: {
        // Any matrix with these eigenvalues will do: a triangular one.
        const std::vector<double> a{p[0], 3, -2, 0, p[1], 5, 0, 0, p[2]};
        if (p[3] == 0) {
            std::vector<double> twice = a;
            for (double& x : twice)
                x *= 2;
            return leibniz(twice, 3);
        }
        double trace = 0;
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 3; ++j)
                trace += a[i * 3 + j] * a[j * 3 + i];
        return trace;
    }
    case K::SharedCorrelation: {
        double lo = -1, hi = 0.5;
        for (int i = 0; i < 50; ++i) {
            const double mid = (lo + hi) / 2;
            (possibleCorrelation(static_cast<int>(p[0]), mid) ? hi : lo) = mid;
        }
        return hi;
    }
    case K::Projection: {
        // The point of the line nearest to the vector, by search.
        const auto away = [&](double t) {
            double d = 0;
            for (int i = 0; i < 3; ++i)
                d += (p[i] - t * p[3 + i]) * (p[i] - t * p[3 + i]);
            return d;
        };
        return std::sqrt(p[0] * p[0] + p[1] * p[1] + p[2] * p[2] - lowest(away, 0, 40));
    }
    case K::PlaneDistance: {
        const int solve = p[0] != 0 ? 0 : 1, u = solve == 0 ? 1 : 0, v = 2;
        return std::sqrt(lowest([&](double y) {
            return lowest([&](double z) {
                const double x = (p[3] - p[u] * y - p[v] * z) / p[solve];
                return x * x + y * y + z * z;
            }, -80, 80);
        }, -80, 80));
    }
    case K::LargestValue:
        return -lowest([&](double x) { return -x * x * (p[0] - x); }, p[0] / 100, p[0]);
    case K::GammaIntegral:
        return simpson([&](double x) { return std::pow(x, p[0]) * std::exp(-p[1] * x); }, 0, 60, 6000);
    case K::WeightedSeries: {
        double sum = 0;
        for (int k = 1; k < 200; ++k)
            sum += k * std::pow(p[0], -k);
        return sum;
    }
    case K::SecondDerivative: {
        const auto f = [&](double x) { return (p[1] * x + p[2]) * std::exp(p[0] * x); };
        const double h = 1e-4;
        return (f(h) - 2 * f(0) + f(-h)) / (h * h);
    }
    case K::AverageValue:
        return simpson([&](double x) { return std::pow(x, p[1]); }, 0, p[0], 200) / p[0];
    }
    return kNone;
}

void testQuantMaths()
{
    qp::Random rng(4242);
    for (int k = 0; k < qp::kQuantKinds; ++k) {
        const auto kind = static_cast<qp::QuantKind>(k);
        std::string wrong;
        std::set<std::string> prompts;
        for (int trial = 0; trial < 60 && wrong.empty(); ++trial) {
            const auto q = qp::generateQuantQuestion(rng, kind);
            prompts.insert(q.prompt);
            const double expected = quantExpected(q);
            // A tenth of the full-marks margin: the search methods are not exact to the last digit.
            if (std::abs(expected - q.answer) > std::max(0.1 * q.tight, 0.0003 * std::abs(q.answer)))
                wrong = q.prompt + " says " + std::to_string(q.answer) + ", expected " + std::to_string(expected);
            // The question must show the numbers its answer is checked against.
            for (std::size_t i = 0; i < q.params.size(); ++i) {
                if ((kind == qp::QuantKind::FromEigenvalues && i == 3) || (kind == qp::QuantKind::UniformOrder && i == 2)
                    || (kind == qp::QuantKind::TwoStreams && i == 2) || kind == qp::QuantKind::PlaneDistance
                    || (kind == qp::QuantKind::GammaIntegral) || (kind == qp::QuantKind::SecondDerivative && i == 1)
                    || (kind == qp::QuantKind::AverageValue && i == 1))
                    continue;
                if (q.prompt.find(qp::formatDrillNumber(q.params[i])) == std::string::npos)
                    wrong = q.prompt + " hides a number";
            }
            const auto item = qp::drillFromQuant(q);
            if (q.working.empty() || q.prompt.find('^') != std::string::npos || q.working.find('^') != std::string::npos
                || q.tight <= 0 || q.loose < q.tight || qp::gradeTyped(item, item.answer) != qp::DrillGrade::Correct)
                wrong = q.prompt + " is badly formed: " + item.answer;
        }
        check(wrong.empty(), "quant maths kind " + std::to_string(k) + ": " + wrong);
        check(prompts.size() >= (kind == qp::QuantKind::RandomSum ? 6u : 8u), "quant maths kind " + std::to_string(k) + " varies");
    }
    const auto set = qp::generateQuantSet(rng, qp::quantKindsOf(qp::QuantArea::Statistics), 14);
    std::set<int> kinds;
    for (const auto& q : set)
        kinds.insert(static_cast<int>(q.kind));
    check(kinds.size() == 14, "a quant set uses every kind before repeating one");
}

// ---- Mock assessments ----

void testMocks()
{
    // The shape of every paper, written out again: name, questions, seconds, own clock per question, minus points.
    struct Section { std::string name; int count, seconds; bool each, minus; };
    struct Exam { std::string key; bool interview; std::vector<Section> sections; };
    const std::vector<Exam> expected{
        {"optiver", false, {{"Beat the Odds", 15, 1350, true, true}, {"Number Logic", 26, 1500, false, true}, {"80 in 8", 80, 480, false, true}}},
        {"sig", false, {{"Maths test", 17, 3600, false, false}}},
        {"imc", false, {{"Maths and patterns", 15, 1800, false, false}}},
        {"akuna", false, {{"Sequences", 30, 1680, false, false}, {"Bets", 30, 0, false, false}}},
        {"flow", false, {{"Arithmetic", 75, 600, false, true}, {"Sequences", 26, 1500, false, true}}},
        {"maven", false, {{"Probability", 20, 600, false, false}, {"Mental maths", 50, 300, false, false}, {"Sequences", 30, 360, false, false}}},
        {"fiverings", false, {{"Speed maths", 17, 1020, true, false}}},
        {"drw", false, {{"Maths challenge", 6, 2700, false, false}}},
        {"citadel", false, {{"Probability and statistics", 15, 1800, false, false}}},
        {"xtx", false, {{"Maths test", 20, 3600, false, false}}},
        {"twosigma", false, {{"Statistics", 8, 2400, false, false}, {"Probability", 5, 1200, false, false}}},
        {"jane", true, {{"Trading interview", 5, 2700, false, false}}},
        {"hrt", true, {{"Probability", 5, 1500, false, false}, {"Algorithms", 5, 1200, false, false}}},
        {"jump", true, {{"Technical interview", 7, 2700, false, false}}},
        {"deshaw", true, {{"Technical interview", 6, 2700, false, false}}},
        {"quantmaths", true, {{"Statistics", 4, 0, false, false}, {"Linear algebra", 3, 0, false, false}, {"Calculus", 3, 0, false, false}}},
    };
    check(qp::mockExams().size() == expected.size(), "fifteen firms and Quant Maths");
    check(!qp::findMockExam("nobody"), "no exam for an unknown firm");
    qp::Random rng(2718);
    check(qp::mockPaper(rng, "nobody").empty() && qp::mockSectionPaper(rng, "sig", 1).empty(), "no paper for an unknown exam or section");
    for (const Exam& e : expected) {
        const auto* exam = qp::findMockExam(e.key);
        check(exam != nullptr, e.key + " exists");
        if (!exam)
            continue;
        bool shape = exam->interview == e.interview && exam->sections.size() == e.sections.size();
        for (std::size_t s = 0; shape && s < e.sections.size(); ++s) {
            const auto& got = exam->sections[s];
            const auto& want = e.sections[s];
            shape = got.name == want.name && got.count == want.count && got.seconds == want.seconds
                    && got.perQuestion == want.each && got.negative == want.minus;
        }
        check(shape, e.key + ": sections, counts and clocks");
        std::string wrong;
        for (int trial = 0; trial < 30 && wrong.empty(); ++trial) {
            int total = 0;
            for (std::size_t s = 0; s < e.sections.size(); ++s) {
                const auto paper = qp::mockSectionPaper(rng, e.key, static_cast<int>(s));
                total += e.sections[s].count;
                std::set<std::string> prompts;
                if (static_cast<int>(paper.size()) != e.sections[s].count)
                    wrong = "question count";
                for (const auto& d : paper) {
                    prompts.insert(d.prompt);
                    if (d.prompt.empty() || d.answer.empty() || d.game.empty() || d.topic.empty()
                        || (d.explanation.empty() && d.game != "eighty"))
                        wrong = "an empty field in: " + d.prompt;
                    // The answer shown must be the answer that scores.
                    if (d.kind == qp::DrillKind::Choice) {
                        const std::set<std::string> options(d.choices.begin(), d.choices.end());
                        if (options.size() != d.choices.size() || d.choices.size() < 4 || d.choices.size() > 5
                            || d.correct < 0 || d.correct >= static_cast<int>(d.choices.size())
                            || d.choices[d.correct] != d.answer)
                            wrong = "choices of: " + d.prompt;
                    } else if (!d.choices.empty() || qp::gradeTyped(d, d.answer) != qp::DrillGrade::Correct) {
                        wrong = "typing \"" + d.answer + "\" fails: " + d.prompt;
                    }
                }
                if (prompts.size() != paper.size())
                    wrong = "a repeated question";
            }
            if (static_cast<int>(qp::mockPaper(rng, e.key).size()) != total)
                wrong = "paper size";
        }
        check(wrong.empty(), e.key + ": " + wrong);
    }

    // Typed sums must be exact, and agree with the sum worked out from its text.
    bool typedOk = true;
    for (int i = 0; i < 20; ++i)
        for (const auto& q : qp::generateEightyPaper(rng)) {
            const auto item = qp::drillTyped(q);
            const auto expectedValue = eightyExpected(q);
            typedOk = typedOk && expectedValue && item.kind != qp::DrillKind::Choice
                      && qp::gradeTyped(item, qp::formatEightyNumber(*expectedValue)) == qp::DrillGrade::Correct
                      && qp::gradeTyped(item, qp::formatEightyNumber(*expectedValue + qp::Rational(1, 1000))) == qp::DrillGrade::Wrong;
        }
    check(typedOk, "typed sums take the exact answer only");

    // Fractions: 5/18 is 27.8%, and still 0.2778 where the answer is not a percentage.
    qp::DrillItem item;
    item.kind = qp::DrillKind::Estimate;
    item.percent = true;
    item.value = 500.0 / 18;
    item.tight = item.loose = 0.1;
    check(qp::gradeTyped(item, "5/18") == qp::DrillGrade::Correct && qp::gradeTyped(item, "27.8") == qp::DrillGrade::Correct
              && qp::gradeTyped(item, "27.8%") == qp::DrillGrade::Correct && qp::gradeTyped(item, "0.278") == qp::DrillGrade::Wrong,
          "a percentage can be typed as a fraction");
    item.percent = false;
    item.value = 5.0 / 18;
    item.tight = item.loose = 0.001;
    check(qp::gradeTyped(item, "5/18") == qp::DrillGrade::Correct && qp::gradeTyped(item, "−5/18") == qp::DrillGrade::Wrong
              && qp::gradeTyped(item, "5/") == qp::DrillGrade::Wrong && qp::gradeTyped(item, "5/0") == qp::DrillGrade::Wrong,
          "fractions are read exactly");
}

// ---- Wording ----

// The text a player types who follows the rounding advice on the set-up page.
std::string roundedText(double value, int decimals)
{
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.*f", decimals, value);
    return buf;
}

// A plain hyphen where a minus sign belongs: one in front of a digit, after a space, bracket or sign.
bool hyphenMinus(const std::string& text)
{
    for (std::size_t i = 0; i + 1 < text.size(); ++i)
        if (text[i] == '-' && std::isdigit(static_cast<unsigned char>(text[i + 1]))
            && (i == 0 || (!std::isalnum(static_cast<unsigned char>(text[i - 1])) && text[i - 1] != ')')))
            return true;
    return false;
}

// "a 8 cm stick", "a 11 × 5 grid".
bool wrongArticle(const std::string& text)
{
    for (std::size_t at = text.find("a "); at != std::string::npos; at = text.find("a ", at + 1)) {
        if (at > 0 && std::isalnum(static_cast<unsigned char>(text[at - 1])))
            continue;
        std::string number;
        for (std::size_t i = at + 2; i < text.size() && std::isdigit(static_cast<unsigned char>(text[i])); ++i)
            number += text[i];
        if (number == "8" || number == "11" || number == "18" || (number.size() == 2 && number[0] == '8'))
            return true;
    }
    return false;
}

// ---- Weak Spots ----

// The question behind a topic's drill, made straight from its game's generator (which the tests above check) with the
// same random numbers, and its answer worked out again by brute force where there is one.
struct TopicTwin {
    qp::DrillItem item;
    std::string truth; // "" when only the question is compared
};

TopicTwin topicTwin(const qp::Topic& topic, std::uint64_t seed)
{
    qp::Random rng(seed);
    const auto named = [&topic](int count, const std::function<std::string(int)>& name) {
        for (int i = 0; i < count; ++i)
            if (name(i) == topic.topic)
                return i;
        return 0;
    };
    const std::string& game = topic.game;
    if (game == "eighty") {
        const auto q = qp::generateEightyQuestion(rng, static_cast<qp::EightyCategory>(named(qp::kEightyCategoryCount, [](int i) {
            return qp::eightyCategoryName(static_cast<qp::EightyCategory>(i)); })));
        const auto truth = eightyExpected(q);
        return {qp::drillFromEighty(q), truth ? qp::formatEightyNumber(*truth) : "?"};
    }
    if (game == "estimates") {
        const auto p = qp::generateEstimationProblem(rng, static_cast<qp::EstimationKind>(named(qp::kEstimationKindCount, [](int i) {
            return qp::estimationKindName(static_cast<qp::EstimationKind>(i)); })));
        return {qp::drillFromEstimation(p), std::to_string(estimationAnswerFor(p))};
    }
    if (game == "stats")
        return {qp::drillFromStats(qp::generateStatsQuestion(rng, static_cast<qp::StatsCategory>(named(qp::kStatsCategoryCount, [](int i) {
            return qp::statsCategoryName(static_cast<qp::StatsCategory>(i)); })))), ""};
    if (game == "options")
        return {qp::drillFromOptions(qp::generateOptionsQuestion(rng, static_cast<qp::OptionsCategory>(named(qp::kOptionsCategoryCount, [](int i) {
            return qp::optionsCategoryName(static_cast<qp::OptionsCategory>(i)); })))), ""};
    if (game == "orderbook")
        return {qp::drillFromBook(qp::generateBookQuestion(rng, static_cast<qp::BookCategory>(named(qp::kBookCategoryCount, [](int i) {
            return qp::bookCategoryName(static_cast<qp::BookCategory>(i)); })))), ""};
    if (game == "counting") {
        const auto q = qp::generateCountingQuestion(rng, static_cast<qp::CountingKind>(named(qp::kCountingKindCount, [](int i) {
            return qp::countingKindName(static_cast<qp::CountingKind>(i)); })));
        return {qp::drillFromCounting(q), std::to_string(bruteCounting(q))};
    }
    if (game == "fairprice") {
        const auto b = qp::generateFairBet(rng, static_cast<qp::FairKind>(named(qp::kFairKinds, [](int i) {
            return qp::fairKindName(static_cast<qp::FairKind>(i)); })));
        const TestFrac truth = bruteFairPrice(b);
        return {qp::drillFromFairBet(b), qp::formatFairPrice(qp::Rational(truth.n, truth.d))};
    }
    if (game == "wholenumbers") {
        const auto w = qp::generateWholePuzzle(rng, static_cast<qp::WholeKind>(named(qp::kWholeKinds, [](int i) {
            return qp::wholeKindName(static_cast<qp::WholeKind>(i)); })));
        const auto all = bruteWholeAnswers(w);
        const long long truth = w.kind == qp::WholeKind::DifferenceOfSquares ? *std::max_element(all.begin(), all.end()) : all.front();
        return {qp::drillFromWhole(w), std::to_string(truth)};
    }
    if (game == "quantmaths") {
        std::vector<int> pool;
        for (int k = 0; k < qp::kQuantKinds; ++k)
            if (topic.topic == qp::quantAreaName(qp::quantKindArea(static_cast<qp::QuantKind>(k))))
                pool.push_back(k);
        const auto q = qp::generateQuantQuestion(rng, static_cast<qp::QuantKind>(rng.pick(pool)));
        return {qp::drillFromQuant(q), std::to_string(quantExpected(q))};
    }
    return {};
}

void testSkills()
{
    qp::Random rng(1250);
    const std::vector<qp::Topic>& topics = qp::practiceTopics();
    const std::set<qp::Topic> known(topics.begin(), topics.end());
    check(known.size() == topics.size(), "no topic is listed twice");
    check(!qp::generateForTopic(rng, {"eighty", "Juggling"}) && !qp::isPracticeTopic({"fermi", "Money"}), "unknown topics have no questions");
    const std::set<std::string> reasoning{"routes", "samples", "logic", "maths", "pattern", "trace", "shift", "algorithms"};
    std::set<std::string> games;
    for (const qp::Topic& topic : topics) {
        games.insert(topic.game);
        std::string wrong;
        for (std::uint64_t seed = 1; seed <= 200 && wrong.empty(); ++seed) {
            qp::Random draw(seed * 7919);
            const auto made = qp::generateForTopic(draw, topic);
            if (!made || made->game != topic.game || made->topic != topic.topic || made->section.empty() || made->prompt.empty()) {
                wrong = "wrong topic";
                break;
            }
            const qp::DrillItem& d = *made;
            // Its own answer is right and nothing else is.
            bool ok = true;
            if (d.kind == qp::DrillKind::Choice) {
                const std::set<std::string> distinct(d.choices.begin(), d.choices.end());
                ok = d.choices.size() >= 4 && distinct.size() == d.choices.size();
                for (int c = 0; c < static_cast<int>(d.choices.size()); ++c)
                    ok = ok && (qp::gradeChoice(d, c) == qp::DrillGrade::Correct) == (d.choices[static_cast<std::size_t>(c)] == d.answer);
            } else {
                std::ostringstream exact;
                exact << std::fixed << std::setprecision(6) << d.value;
                ok = qp::gradeTyped(d, exact.str()) == qp::DrillGrade::Correct
                     && (d.kind != qp::DrillKind::Integer || qp::gradeTyped(d, d.answer) == qp::DrillGrade::Correct)
                     && qp::gradeTyped(d, std::to_string(std::abs(d.value) * 3 + 50)) == qp::DrillGrade::Wrong;
            }
            // The answer worked out again, from the text or from the question's twin.
            if (topic.game == "zetamac") {
                std::string sum = d.prompt.substr(0, d.prompt.find(" ="));
                const auto truth = evalText(sum);
                const char* sign = topic.topic == "Addition" ? "+" : topic.topic == "Subtraction" ? "−" : topic.topic == "Division" ? "÷" : "×";
                ok = ok && has(sum, sign) && truth && truth->toDouble() == d.value;
            } else if (reasoning.count(topic.game) > 0) {
                qp::ChallengeQuestion q;
                q.kind = d.section;
                q.prompt = d.prompt;
                q.choices = d.choices;
                // Only samples and shift ask for the closest of the choices, and never as the first question.
                q.level = has(d.prompt, "closest") ? "Core" : "Warm-up";
                std::string truth = solveChallenge(q);
                if (truth != d.answer && q.level == "Core") {
                    q.level = "Stretch";
                    truth = solveChallenge(q);
                }
                ok = ok && truth == d.answer;
            } else if (topic.game != "sequences" && topic.game != "probability") {
                const TopicTwin twin = topicTwin(topic, seed * 7919);
                ok = ok && qp::drillKey(twin.item) == qp::drillKey(d) && twin.item.answer == d.answer && twin.item.choices == d.choices
                     && twin.item.explanation == d.explanation;
                if (!twin.truth.empty() && d.kind == qp::DrillKind::Choice)
                    ok = ok && twin.truth == d.answer;
                else if (!twin.truth.empty())
                    ok = ok && std::abs(std::stod(twin.truth) - d.value) <= (d.kind == qp::DrillKind::Integer ? 0.0 : 0.2 * d.tight + 1e-6);
            }
            if (!ok)
                wrong = d.prompt + " = " + d.answer;
        }
        check(wrong.empty(), "practice questions on " + topic.game + ", " + topic.topic + ": " + wrong);
    }
    check(games.size() == 20, "twenty games have topics to practice");

    // Whatever the games log has to be a topic that can be practiced.
    std::string missing;
    const auto see = [&](const qp::DrillItem& d) {
        if (d.game != "fermi" && known.count({d.game, d.topic}) == 0)
            missing = d.game + ", " + d.topic;
    };
    for (int day = 20700; day < 21200; ++day)
        for (const auto& d : qp::generateWorkout(day))
            see(d);
    for (int trial = 0; trial < 40; ++trial) {
        for (const auto& exam : qp::mockExams())
            for (const auto& d : qp::mockPaper(rng, exam.key))
                see(d);
        for (const auto& q : qp::generateEightyPaper(rng))
            see(qp::drillFromEighty(q));
        for (const auto& q : qp::generateProbabilitySet(rng, 12))
            see(qp::drillFromProbability(q));
        for (const auto& q : qp::generateStatsPaper(rng))
            see(qp::drillFromStats(q));
        for (const auto& q : qp::generateOptionsPaper(rng))
            see(qp::drillFromOptions(q));
        for (const auto& q : qp::generateBookPaper(rng))
            see(qp::drillFromBook(q));
        for (const auto& q : qp::generateCountingPaper(rng))
            see(qp::drillFromCounting(q));
        for (const auto& q : qp::generateSequenceSet(rng, 20))
            see(qp::drillFromSequence(q));
        for (const auto& q : qp::generateHardSequenceSet(rng, 15))
            see(qp::drillFromSequence(q));
        for (const auto& q : qp::generateFairPricePaper(rng))
            see(qp::drillFromFairBet(q));
        for (const auto& q : qp::generateWholeNumbersPaper(rng))
            see(qp::drillFromWhole(q));
        for (int tier = 1; tier <= 3; ++tier)
            see(qp::drillFromEstimation(qp::generateEstimationProblem(rng, tier)));
        for (const std::string mode : {"routes", "samples", "logic", "maths", "pattern", "trace", "shift"})
            for (const auto& q : qp::challengePaper(rng, mode))
                see(qp::drillFromChallenge(q, mode));
    }
    check(missing.empty(), "every topic the games log can be practiced: " + missing);

    // Ranking, by hand at the edges.
    using G = qp::DrillGrade;
    const auto history = [](const qp::Topic& t, int right, int wrong, int close = 0, int skipped = 0) {
        qp::TopicHistory h{t, {}};
        h.grades.insert(h.grades.end(), static_cast<std::size_t>(wrong), G::Wrong);
        h.grades.insert(h.grades.end(), static_cast<std::size_t>(skipped), G::Skipped);
        h.grades.insert(h.grades.end(), static_cast<std::size_t>(close), G::Close);
        h.grades.insert(h.grades.end(), static_cast<std::size_t>(right), G::Correct);
        return h;
    };
    const qp::Topic a = topics[0], b = topics[4], c = topics[12];
    check(qp::rankTopics({history(a, 0, 3)}).empty() && qp::rankTopics({history(a, 0, 4)}).size() == 1, "three answers are too few, four are enough");
    // Of 10 answers 9 points make 10.5 / 13, just over 0.8, and 8.5 points 10 / 13. Of 17, 14.5 points make exactly 0.8.
    check(qp::rankTopics({history(a, 9, 1)}).empty() && qp::rankTopics({history(a, 8, 1, 1)}).size() == 1, "the 0.8 line");
    check(qp::rankTopics({history(a, 14, 2, 1)}).empty() && qp::rankTopics({history(a, 14, 3)}).size() == 1, "exactly 0.8 is not weak");
    const auto close = qp::rankTopics({history(a, 0, 0, 4, 2)});
    check(close.size() == 1 && close[0].right == 0 && close[0].total == 6 && std::abs(close[0].score - 3.5 / 9) < 1e-12,
          "close answers are worth half and skips nothing");
    check(qp::rankTopics({history(a, 20, 30)}).empty(), "only the latest twenty count");
    check(qp::rankTopics({history({"eighty", "Juggling"}, 0, 9)}).empty(), "topics from another version are left out");
    // 3 of 6 and 4 of 8 both score 0.5.
    const auto tie = qp::rankTopics({history(b, 3, 3), history(c, 4, 4), history(a, 3, 3)});
    check(tie.size() == 3 && tie[0].topic == c && tie[1].topic == std::min(a, b) && tie[2].topic == std::max(a, b),
          "ties go to the topic with more answers, then by name");

    // And against a plain second version in whole numbers: (2 × right + close + 3) / (2 × answers + 6).
    bool same = true;
    for (int trial = 0; trial < 500; ++trial) {
        std::vector<qp::TopicHistory> all;
        for (const qp::Topic& t : topics) {
            if (!rng.chance(0.3))
                continue;
            qp::TopicHistory h{t, {}};
            for (int i = rng.uniformInt(0, 26); i > 0; --i)
                h.grades.push_back(static_cast<G>(rng.uniformInt(0, 3)));
            all.push_back(h);
        }
        struct Row { long long up, down; int n, right; qp::Topic topic; };
        std::vector<Row> rows;
        for (const auto& h : all) {
            Row r{3, 6, 0, 0, h.topic};
            for (auto it = h.grades.rbegin(); it != h.grades.rend() && r.n < 20; ++it, ++r.n) {
                r.up += *it == G::Correct ? 2 : *it == G::Close ? 1 : 0;
                r.right += *it == G::Correct;
                r.down += 2;
            }
            if (r.n >= 4 && 5 * r.up < 4 * r.down)
                rows.push_back(r);
        }
        const auto ranked = qp::rankTopics(all);
        same = same && ranked.size() == rows.size();
        for (std::size_t i = 0; same && i < ranked.size(); ++i) {
            const auto next = std::min_element(rows.begin(), rows.end(), [](const Row& x, const Row& y) {
                if (x.up * y.down != y.up * x.down)
                    return x.up * y.down < y.up * x.down;
                if (x.n != y.n)
                    return x.n > y.n;
                return std::tie(x.topic.game, x.topic.topic) < std::tie(y.topic.game, y.topic.topic);
            });
            same = next->topic == ranked[i].topic && next->n == ranked[i].total && next->right == ranked[i].right;
            rows.erase(next);
        }
    }
    check(same, "the ranking agrees with a second version of it");

    // Practice sets: ten different questions, shared out as promised, whatever the topics. A handful of topics have
    // only five to eight different questions, and practicing one alone asks each of them once.
    std::string tooFew;
    const auto splitOf = [](const std::vector<qp::DrillItem>& set) {
        std::map<qp::Topic, int> split;
        for (const auto& d : set)
            ++split[{d.game, d.topic}];
        return split;
    };
    const auto distinctKeys = [](const std::vector<qp::DrillItem>& set) {
        std::set<std::string> keys;
        for (const auto& d : set)
            keys.insert(qp::drillKey(d));
        return keys.size() == set.size();
    };
    int small = 0;
    for (const qp::Topic& t : topics) {
        std::set<std::string> all;
        for (int i = 0; i < 1000 && all.size() < 10; ++i)
            all.insert(qp::drillKey(*qp::generateForTopic(rng, t)));
        small += all.size() < 10;
        for (int trial = 0; trial < 20; ++trial) {
            const auto set = qp::weakSet(rng, {t});
            if (all.size() < 5 || set.size() != all.size() || !distinctKeys(set) || splitOf(set)[t] != static_cast<int>(set.size()))
                tooFew = t.game + ", " + t.topic;
        }
    }
    check(tooFew.empty(), "ten different questions on one topic, or all it has: " + tooFew);
    check(small == 5, "only five topics have fewer than ten questions");
    bool two = true, three = true, mixed = false;
    for (int trial = 0; trial < 300; ++trial) {
        std::vector<qp::Topic> picked = topics;
        rng.shuffle(picked.begin(), picked.end());
        const auto pair = qp::weakSet(rng, {picked[0], picked[1]});
        auto split = splitOf(pair);
        two = two && pair.size() == 10 && distinctKeys(pair) && split[picked[0]] == 5 && split[picked[1]] == 5;
        const auto trio = qp::weakSet(rng, {picked[0], picked[1], picked[2], picked[3]});
        split = splitOf(trio);
        three = three && trio.size() == 10 && distinctKeys(trio) && split[picked[0]] == 4 && split[picked[1]] == 3 && split[picked[2]] == 3;
        mixed = mixed || trio.front().topic != picked[0].topic;
    }
    check(two && three && mixed, "ten questions from two or three topics: 5 and 5, or 4, 3 and 3, in mixed order");
    check(qp::weakSet(rng, {}).empty() && qp::weakSet(rng, {{"eighty", "Juggling"}}).empty(), "no topics, no questions");

    // A half-done workout is only resumed on the very same paper.
    std::set<std::string> papers;
    for (int day = 20700; day < 21100; ++day) {
        const std::string key = qp::paperKey(qp::generateWorkout(day));
        papers.insert(key);
        if (day % 40 == 0)
            check(key == qp::paperKey(qp::generateWorkout(day)) && key.size() == 16, "a day's paper keeps its key");
    }
    check(papers.size() == 400, "every day's paper has its own key");
    auto paper = qp::generateWorkout(20700);
    const std::string before = qp::paperKey(paper);
    paper[10].choices[1] += "0";
    check(qp::paperKey(paper) != before, "a changed choice changes the paper's key");
}

void testWording()
{
    qp::Random rng(1250);

    // Probability & EV: percentages to one decimal place, other answers to two. Quant Maths and the mocks: two
    // decimals, or three below 0.1. Following the advice always scores in full.
    std::string wrong;
    for (int kind = 0; kind < qp::probabilityKindCount(); ++kind)
        for (int trial = 0; trial < 150 && wrong.empty(); ++trial) {
            const auto d = qp::drillFromProbability(qp::generateProbabilityQuestion(rng, kind));
            const std::string typed = roundedText(d.value, d.percent ? 1 : 2);
            if (qp::gradeTyped(d, typed) != qp::DrillGrade::Correct)
                wrong = d.prompt + " refuses " + typed + " for " + d.answer;
        }
    check(wrong.empty(), "probability answers rounded as advised score in full: " + wrong);
    wrong.clear();
    const auto quantRule = [](const qp::DrillItem& d) {
        return roundedText(d.value, d.percent ? 1 : std::abs(d.value) < 0.1 ? 3 : 2);
    };
    for (int kind = 0; kind < qp::kQuantKinds; ++kind)
        for (int trial = 0; trial < 400 && wrong.empty(); ++trial) {
            const auto d = qp::drillFromQuant(qp::generateQuantQuestion(rng, static_cast<qp::QuantKind>(kind)));
            if (qp::gradeTyped(d, quantRule(d)) != qp::DrillGrade::Correct)
                wrong = d.prompt + " refuses " + quantRule(d) + " for " + d.answer;
        }
    check(wrong.empty(), "Quant Maths answers rounded as advised score in full: " + wrong);
    wrong.clear();
    std::string badText;
    const auto readText = [&badText](const qp::DrillItem& d) {
        for (const std::string& text : {d.prompt, d.answer, d.explanation})
            if (hyphenMinus(text) || wrongArticle(text) || text.find('^') != std::string::npos)
                badText = text;
    };
    // The mock set-up reads off one paper whether a section takes rounded answers, exact sums or both.
    bool sameKinds = true;
    for (const auto& exam : qp::mockExams())
        for (std::size_t s = 0; s < exam.sections.size(); ++s) {
            std::set<std::pair<bool, bool>> seen;
            for (int trial = 0; trial < 25; ++trial) {
                bool rounded = false, exact = false;
                for (const auto& d : qp::mockSectionPaper(rng, exam.key, static_cast<int>(s))) {
                    readText(d);
                    if (d.kind != qp::DrillKind::Estimate)
                        continue;
                    (d.tight > 0 ? rounded : exact) = true;
                    if (d.tight > 0 && qp::gradeTyped(d, quantRule(d)) != qp::DrillGrade::Correct)
                        wrong = d.prompt + " refuses " + quantRule(d) + " for " + d.answer;
                }
                seen.insert({rounded, exact});
            }
            sameKinds = sameKinds && seen.size() == 1;
        }
    check(wrong.empty(), "mock answers rounded as advised score in full: " + wrong);
    check(sameKinds, "a mock section always has the same kinds of typed answer");

    for (int trial = 0; trial < 60; ++trial) {
        for (const auto& d : qp::generateWorkout(rng))
            readText(d);
        for (int k = 0; k < qp::hardSequenceKindCount(); ++k)
            readText(qp::drillFromSequence(qp::generateHardSequence(rng, k)));
        for (int k = 0; k < qp::sequenceKindCount(); ++k)
            readText(qp::drillFromSequence(qp::generateSequence(rng, k)));
        for (int k = 0; k < qp::probabilityKindCount(); ++k)
            readText(qp::drillFromProbability(qp::generateProbabilityQuestion(rng, k)));
        for (const char* mode : {"routes", "samples", "logic", "maths", "pattern", "trace", "shift"})
            for (const auto& q : qp::challengePaper(rng, mode))
                readText(qp::drillFromChallenge(q));
    }
    check(badText.empty(), "minus signs, articles and powers are written properly: " + badText);

    // The working speaks about the same things as the question.
    std::set<std::string> stories;
    bool match = true;
    for (int trial = 0; trial < 300; ++trial) {
        const auto c = qp::generateCountingQuestion(rng, qp::CountingKind::Committee);
        const auto n = qp::generateCountingQuestion(rng, qp::CountingKind::NoAdjacent);
        const std::vector<std::pair<std::string, std::string>> nouns{
            {"committee", "all-men"}, {"team", "all-junior"}, {"marbles", "all-plain"},
            {"bits", "zeros"}, {"seats", "empty seats"}, {"fence posts", "unpainted posts"}};
        for (std::size_t i = 0; i < nouns.size(); ++i) {
            const auto& q = i < 3 ? c : n;
            const bool asked = q.text.find(nouns[i].first) != std::string::npos;
            match = match && asked == (q.explanation.find(nouns[i].second) != std::string::npos);
            if (asked)
                stories.insert(nouns[i].first);
        }
    }
    check(match && stories.size() == 6, "counting workings use the words of their question");
}

} // namespace

int main()
{
    testRational();
    testArithmetic();
    testAnswerCheck();
    testHighlights();
    testBalloons();
    testEighty();
    testEightyVariants();
    testSequences();
    testSequenceKinds();
    testEstimation();
    testProbability();
    testProbabilityKinds();
    testMarket();
    testEtfSim();
    testOptions();
    testOptionsVariants();
    testStatsSprint();
    testBetting();
    testBettingKinds();
    testMultitask();
    testMatrix();
    testOrderBook();
    testBookVariants();
    testBookHalfwayChoices();
    testFermi();
    testFermiKinds();
    testRandom();
    testCalendar();
    testStreak();
    testLeitner();
    testDrill();
    testWorkout();
    testChain();
    testPosition();
    testCounting();
    testWindowLayout();
    testHardSequences();
    testTower();
    testLikelihood();
    testIntervals();
    testBattery();
    testReflex();
    testSizeUp();
    testFairPrice();
    testWholeNumbers();
    testSwitching();
    testLookBack();
    testChallenges();
    testQuantMaths();
    testMocks();
    testSkills();
    testWording();
    std::cout << checks - failures << "/" << checks << " checks passed\n";
    return failures == 0 ? 0 : 1;
}
