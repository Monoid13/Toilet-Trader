#pragma once

#include "quantcore/arithmetic.hpp"
#include "quantcore/counting.hpp"
#include "quantcore/challenge.hpp"
#include "quantcore/eighty.hpp"
#include "quantcore/estimation.hpp"
#include "quantcore/fairprice.hpp"
#include "quantcore/fermi.hpp"
#include "quantcore/options.hpp"
#include "quantcore/orderbook.hpp"
#include "quantcore/probability.hpp"
#include "quantcore/quantmaths.hpp"
#include "quantcore/random.hpp"
#include "quantcore/sequences.hpp"
#include "quantcore/statistics.hpp"
#include "quantcore/wholenumbers.hpp"

#include <string>
#include <vector>

namespace qp {

// One question from any of the drills, in a common form: the Daily Workout and the mistake review play these.
// Choice questions offer five answers; Integer ones need the exact whole number typed; Estimate ones are
// typed and graded against a tight and a loose tolerance.
enum class DrillKind { Choice, Integer, Estimate };
enum class DrillGrade { Correct, Close, Wrong, Skipped };

struct DrillItem {
    std::string game;    // its key in the launcher: zetamac, eighty, ... ("algorithms" is only in the mocks)
    std::string section; // for display: "80 in 8", "Order book", ...
    std::string topic;
    std::string prompt;  // UTF-8
    DrillKind kind = DrillKind::Choice;
    std::vector<std::string> choices; // Choice only
    int correct = 0;                  // Choice only
    std::string answer;               // the right answer as shown
    double value = 0.0;               // Integer and Estimate
    double tight = 0.0;               // Estimate: within this is right
    double loose = 0.0;               // Estimate: within this is close
    bool percent = false;             // typed as a percentage (without the % sign)
    std::string explanation;
    bool hasBook = false;             // order-book questions show a ladder
    OrderBook book;
    std::vector<TapePrint> tape;
    std::vector<std::string> events;
};

// Out of range (or not a Choice item): Wrong.
DrillGrade gradeChoice(const DrillItem& item, int choice);
// Integer: the exact number ("7.0" and "−7" are fine). Estimate: within tight is Correct, within loose Close.
// Percentage items take the number with or without a % sign, or a fraction: 5/18 is 27.8%. Empty or unreadable text is Wrong.
DrillGrade gradeTyped(const DrillItem& item, const std::string& text);
// 1 for Correct, 0.5 for Close, 0 otherwise.
double drillPoints(DrillGrade grade);
// Up to three decimals for small numbers, fewer for large ones, trailing zeros dropped, − for negatives.
std::string formatDrillNumber(double value);
// A stable identity for a question: 16 hex digits of FNV-1a over the game, the prompt and (for order-book
// questions) the book, tape and events. The same on every platform.
std::string drillKey(const DrillItem& item);
// The same for a whole paper, choices and answers included: a paper saved half done is only carried on if the app
// would still ask exactly the same.
std::string paperKey(const std::vector<DrillItem>& paper);

DrillItem drillFromArithmetic(const ArithmeticProblem& problem);
DrillItem drillFromEighty(const EightyQuestion& question);
DrillItem drillFromSequence(const SequencePuzzle& puzzle);
DrillItem drillFromEstimation(const EstimationProblem& problem);
DrillItem drillFromProbability(const ProbabilityQuestion& question);
DrillItem drillFromStats(const StatsQuestion& question);
DrillItem drillFromOptions(const OptionsQuestion& question);
DrillItem drillFromBook(const BookQuestion& question);
// An order-of-magnitude multiple choice: five answers a factor of ten apart, the truth at a random place.
DrillItem drillFromFermi(Random& rng, const FermiQuestion& question);
DrillItem drillFromCounting(const CountingQuestion& question);
DrillItem drillFromQuant(const QuantQuestion& question);
DrillItem drillFromFairBet(const FairBet& bet);
// As asked in the mocks: logic questions keep their four choices; trace and algorithm answers are typed.
DrillItem drillFromChallenge(const ChallengeQuestion& question);
// As played in the reasoning drill of this mode ("routes", "trace", ...): always multiple choice.
DrillItem drillFromChallenge(const ChallengeQuestion& question, const std::string& mode);
DrillItem drillFromWhole(const WholePuzzle& puzzle);
// 80 in 8 and sums typed instead of chosen.
DrillItem drillTyped(const EightyQuestion& question);

} // namespace qp
