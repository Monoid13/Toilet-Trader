#include "modules.hpp"

namespace qp {

using namespace learnkit;

LearnModule learnModuleStart()
{
    LearnModule m;
    m.id = "start";
    m.title = "Start here";
    m.glyph = "★";
    m.summary = "How trading assessments and interviews work, negative marking, pacing and game-based tests.";

    m.lessons.push_back(Lesson{
        "start-process", "How trading assessments work",
        "The usual hiring path, what each stage tests and how to plan your practice.", 5,
        {
            para("Most hiring processes for trading roles run in three stages: an online assessment (OA), then a "
                 "phone or video screen, then final rounds, often a day of back-to-back interviews."),
            heading("What an online assessment contains"),
            bullets("Speed arithmetic, for example 80 questions in 8 minutes.\n"
                    "Number sequences: find the next term.\n"
                    "Quick probability and bet pricing, often multiple choice.\n"
                    "Logic and whole-number puzzles.\n"
                    "Reading data tables and charts.\n"
                    "Game-based tests of memory, attention, task switching, planning and risk."),
            heading("What interviews contain"),
            bullets("Mental maths out loud.\n"
                    "Probability and expected-value puzzles.\n"
                    "\"Make me a market\": quote a bid and an ask on something uncertain.\n"
                    "Betting games, where you choose how much to risk.\n"
                    "Fermi estimates and options basics."),
            heading("What gets graded"),
            bullets("Speed with accuracy.\n"
                    "Clear reasoning, said out loud.\n"
                    "Changing your mind when new information arrives.\n"
                    "Sensible risk-taking: knowing when to bet big, small or not at all."),
            tip("Reading builds understanding; only timed practice builds speed. Pair every lesson with the "
                "games it links to."),
        },
        {
            {"start-process-e1", "Planning a week",
             "You have about 30 minutes a day for a week before an online assessment. How should you spend it?",
             "Give each day 10 minutes of the Daily Workout and one lesson, then play the game the lesson links "
             "to for the rest of the time. Reading alone does not build speed: the timed games do.",
             "Workout, one lesson, then its game"},
            {"start-process-e2", "Pace on a speed paper",
             "A paper has 80 questions in 8 minutes. How long can you spend on each?",
             "8 minutes = 480 seconds.\n480 ÷ 80 = 6 seconds per question.", "6 seconds"},
            {"start-process-e3", "Pace on a sequence test",
             "A test has 30 sequence questions in 12 minutes. How long is that per question?",
             "12 minutes = 720 seconds.\n720 ÷ 30 = 24 seconds per question.", "24 seconds"},
        },
        {
            "Practising only accuracy when the test is timed.",
            "Reading every lesson before playing any game.",
        },
        {"daily", "eighty", "review"},
    });

    m.lessons.push_back(Lesson{
        "start-marking", "Negative marking and time",
        "When a guess is worth making, and how to budget your time across a paper.", 6,
        {
            para("Suppose a right answer scores +1 and a wrong one loses q. A guess that is right with "
                 "probability p is worth:"),
            formula("EV = p − q × (1 − p)"),
            para("This is positive only when you are sure enough:"),
            formula("Answer when p > q ÷ (1 + q)"),
            bullets("With +1 and −1 marking you need p > 1/2: you must be able to rule out most of the options.\n"
                    "Skipping scores 0. A blind guess among 5 options with −1 marking is worth "
                    "1/5 − 4/5 = −3/5.\n"
                    "With −¼ marking and 5 options a blind guess is worth exactly 0, so every option you can "
                    "rule out makes guessing pay."),
            heading("Time"),
            bullets("Set a budget per question: the total time divided by the number of questions.\n"
                    "Skip anything that takes more than about twice the budget.\n"
                    "Find out whether the test lets you go back before you rely on skipping."),
        },
        {
            {"start-marking-e1", "Ruling out two options",
             "Five options, +1 for right and −1 for wrong. You can rule out 2 options. Should you guess?",
             "Three options are left, so p = 1/3.\nEV = 1/3 − 1 × 2/3 = −1/3.\nThe guess loses a third of a mark "
             "on average: skip it.",
             "EV −1/3: skip"},
            {"start-marking-e2", "A quarter-point penalty",
             "Five options, +1 for right and −¼ for wrong. Is a blind guess worth making?",
             "p = 1/5.\nEV = 1/5 − ¼ × 4/5 = 1/5 − 1/5 = 0.\nA blind guess costs nothing on average. Rule out one "
             "option and p = 1/4, so EV = 1/4 − ¼ × 3/4 = 1/16 > 0.",
             "EV 0"},
            {"start-marking-e3", "How sure is sure enough?",
             "+1 for right and −0.5 for wrong. How likely to be right must you be before answering?",
             "Break-even is p = q ÷ (1 + q) = 0.5 ÷ 1.5 = 1/3.\nCheck: 1/3 − 0.5 × 2/3 = 1/3 − 1/3 = 0.",
             "Better than 1/3"},
        },
        {
            "Treating \"I'm fairly sure\" as 90%: be honest about p.",
            "Letting one hard question eat the time of three easy ones.",
        },
        {"eighty", "fairprice", "daily"},
    });

    m.lessons.push_back(Lesson{
        "start-games", "Game-based assessments",
        "What the short assessment games measure, and the maths of the balloon game.", 6,
        {
            para("Many online assessments now include short games. Between them they measure:"),
            bullets("Working memory: digit span, grid memory and n-back (does this item match the one n steps "
                    "back?).\n"
                    "Attention: flanker arrows (answer the centre arrow and ignore its neighbours).\n"
                    "Task switching: the rule changes, and the first answer after a switch is slow.\n"
                    "Planning: tower puzzles, solved in as few moves as you can.\n"
                    "Multitasking, reaction time and risk taking."),
            para("Practice helps mainly through familiarity: know the rules and controls before the clock "
                 "starts, so all your attention goes on the task."),
            heading("Balloon risk"),
            para("A balloon pops with chance p on each pump and is worth s if you bank it now. One more pump "
                 "gains 1 with chance 1 − p and loses s with chance p. So pumping pays while:"),
            formula("s < (1 − p) ÷ p"),
        },
        {
            {"start-games-e1", "Pop chance 0.3",
             "Each pump adds 1 point and pops the balloon with chance 0.3. At what size should you bank?",
             "(1 − p) ÷ p = 0.7 ÷ 0.3 ≈ 2.33.\nPump at sizes 0, 1 and 2; at 3 the rule says stop.\nCheck: "
             "stopping at n is worth n × 0.7ⁿ on average: 0.98 at n = 2, 1.029 at n = 3 and 0.960 at n = 4.",
             "Bank at 3"},
            {"start-games-e2", "Pop chance 0.15",
             "The same game with a pop chance of 0.15 per pump. At what size should you bank?",
             "(1 − p) ÷ p = 0.85 ÷ 0.15 ≈ 5.67, so pump up to 5 and bank at 6.\nCheck: n × 0.85ⁿ is 2.22 at "
             "n = 5, 2.26 at n = 6 and 2.24 at n = 7.",
             "Bank at 6"},
            {"start-games-e3", "Spotting 2-back matches",
             "In a 2-back stream you see K, R, K, T, R, T. Which letters are matches?",
             "Compare each letter with the one two places before it.\n3rd: K vs K, a match.\n4th: T vs R, no.\n"
             "5th: R vs K, no.\n6th: T vs T, a match.",
             "The 3rd (K) and the 6th (T)"},
        },
        {
            "Pumping \"one more\" after a lucky run: the pop chance does not change.",
            "Speeding up and making errors on flanker tests: wrong answers usually cost points.",
            "Learning the controls during the real test.",
        },
        {"balloons", "battery", "memory", "lookback", "tworules", "multitask", "arrows"},
    });

    return m;
}

}  // namespace qp
