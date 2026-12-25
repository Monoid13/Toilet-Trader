pragma Singleton
import QtQuick
import QuantPrep

// Every game and destination on the Practice tab, in launcher order. `section` is empty for the three at the top
// (they have their own cards). `statsKeys` are the StatsStore keys a game records its scores under;
// `modes` names them for a game that lists its modes one by one.
QtObject {
    readonly property GameKit planner: GameKit {}

    // `basis` says what the format rests on, `about` what is missing or worth knowing.
    function mock(key, firm, glyph, tint, basis, about) {
        const plan = planner.mockPlan(key)
        const minutes = Math.round(plan.seconds / 60)
        return { key: key, name: firm + " Practice", shortName: firm, glyph: glyph, tint: tint,
                 section: "MOCK ASSESSMENTS", tag: plan.interview ? "INTERVIEW" : "TEST", page: "MockPage",
                 props: { mode: key }, keywords: "mock online assessment " + plan.sections.join(" "), statsKeys: [key],
                 basis: basis, about: about,
                 subtitle: plan.count + " questions  ·  " + minutes + " min\n" + plan.sections.join("  ·  ") }
    }

    function scoreEntries(section) {
        return games.filter(g => g.section === section).map(g => ({ key: g.key, name: g.name, color: g.tint }))
    }

    // "80 in 8  ·  Fractions" for a topic of TopicLog's, or the other way round where the end may be cut off. Some
    // drills are one topic, and Algorithms is only in the mocks.
    function topicName(t, topicFirst = false) {
        const game = find(t.game)
        if (!game || game.name === t.topic)
            return t.topic
        return topicFirst ? t.topic + "  ·  " + game.name : game.name + "  ·  " + t.topic
    }

    // "3 of last 9 right", or "3 saved mistakes" while there are too few answers to go by.
    function topicRecord(t) {
        return t.saved > 0 ? t.saved + (t.saved === 1 ? " saved mistake" : " saved mistakes")
                           : t.right + " of last " + t.total + " right"
    }

    readonly property var games: [
        { key: "daily", name: "Daily Workout", glyph: "☀", tint: Theme.accent, section: "", tag: "DAILY",
          page: "DailyPage", keywords: "streak today",
          statsKeys: ["daily"],
          subtitle: "Today's 30 questions: arithmetic, 80 in 8, sequences, probability, options, order book and "
                    + "Fermi. Same set for everyone, new each day." },
        { key: "review", name: "Review Mistakes", glyph: "↺", tint: Theme.warning, section: "", tag: "REVIEW",
          page: "ReviewPage", keywords: "deck leitner wrong",
          statsKeys: [],
          subtitle: "Wrong answers come back after 1, 3 and 7 days until you've got them right three times." },
        { key: "weakspots", name: "Weak Spots", glyph: "◎", tint: Theme.blue, section: "", tag: "PRACTICE",
          page: "WeakSpotsPage", keywords: "weakest topics practice improve",
          statsKeys: [],
          subtitle: "Ten new questions on the topics you get wrong most." },
        { key: "zetamac", name: "Zetamac Arithmetic", glyph: "±", tint: Theme.accent, section: "MENTAL MATHS",
          tag: "SPEED", page: "ZetamacPage", keywords: "arithmetic speed drill",
          statsKeys: ["zetamac", "zetamac-hard", "zetamac-custom"],
          modes: [{ name: "Normal", statsKey: "zetamac" }, { name: "Harder", statsKey: "zetamac-hard" },
                  { name: "Custom", statsKey: "zetamac-custom" }],
          subtitle: "Classic 120-second drill. + − × ÷, auto-advances on the right answer. "
                    + "Play it Normal, Harder or with your own settings." },
        { key: "eighty", name: "80 in 8", glyph: "80", tint: Theme.orange, section: "MENTAL MATHS", tag: "TEST",
          page: "EightyPage", keywords: "eighty mental maths decimals fractions percentages",
          statsKeys: ["eighty", "eighty-nopenalty"],
          subtitle: "80 multiple-choice mental-maths questions in 8 minutes: decimals, fractions, "
                    + "percentages, multi-step sums. A new random paper every time." },
        { key: "sequences", name: "Number Sequences", glyph: "1 2 ?", tint: Theme.blue, section: "MENTAL MATHS",
          tag: "TEST", page: "QuizPage", props: { kind: "sequences" }, keywords: "next term puzzle",
          statsKeys: ["sequences"],
          subtitle: "20 next-term puzzles in 10 minutes: second differences, interleaving, recurrences." },
        { key: "sequences-hard", name: "Harder Sequences", glyph: "1 ? ?", tint: Theme.danger, section: "MENTAL MATHS",
          tag: "HARD", page: "QuizPage", props: { kind: "sequences-hard" },
          keywords: "next term puzzle difficult fibonacci primes factorial interleaved",
          statsKeys: ["sequences-hard"],
          subtitle: "15 tougher next-term puzzles in 10 minutes: Fibonacci and cube differences, three-way "
                    + "interleaving, cycles of operations, primes and factorials." },
        { key: "estimates", name: "Quick Estimates", glyph: "≈×", tint: Theme.warning, section: "MENTAL MATHS",
          tag: "ESTIMATE", page: "EstimatePage", keywords: "approximate rounding products ratios percent tolerance",
          statsKeys: ["estimates"],
          subtitle: "Three minutes of rough maths: products, quotients, percentages, roots and growth. "
                    + "Within 5% scores a point." },
        { key: "chain", name: "Chain Arithmetic", glyph: "∑", tint: Theme.accent, section: "MENTAL MATHS",
          tag: "WORKING MEMORY", page: "ChainPage", keywords: "running total flash mental arithmetic memory",
          statsKeys: ["chain"],
          subtitle: "A start number, then one operation at a time flashing past. Keep the running total and type "
                    + "where it ends up." },
        { key: "sizeup", name: "Size Up", glyph: "a>b", tint: Theme.blue, section: "MENTAL MATHS",
          tag: "COMPARE", page: "SizeUpPage", keywords: "compare bigger larger magnitude powers roots factorial fractions",
          statsKeys: ["sizeup"],
          subtitle: "40 pairs in 2 minutes: tap the bigger of two expressions, from products and fractions to "
                    + "2⁶⁰ against 10¹⁸. +1 right, −1 wrong." },
        { key: "wholenumbers", name: "Whole Numbers", glyph: "#", tint: Theme.orange, section: "MENTAL MATHS",
          tag: "INTEGERS", page: "WholeNumbersPage",
          keywords: "integer diophantine equations digits cryptarithm coins remainders word problems logic",
          statsKeys: ["wholenumbers"],
          subtitle: "15 puzzles in 8 minutes with whole-number answers: items and costs, integer equations, "
                    + "digit puzzles and small cryptarithms." },
        { key: "probability", name: "Probability & EV", glyph: "%", tint: Theme.warning,
          section: "PROBABILITY & RISK", tag: "ESTIMATE", page: "QuizPage", props: { kind: "probability" },
          keywords: "expected value odds",
          statsKeys: ["probability"],
          subtitle: "Probability and expected-value questions: half need the exact answer, half a good estimate." },
        { key: "fairprice", name: "Fair Price", glyph: "$?", tint: Theme.accent, section: "PROBABILITY & RISK",
          tag: "PRICING", page: "FairPricePage",
          keywords: "expected value bet price payoff dice cards coins call option multiple choice",
          statsKeys: ["fairprice", "fairprice-nopenalty"],
          subtitle: "20 bets in 10 minutes: pick the fair price of a payoff on dice, cards, coins or balls "
                    + "from five. Negative marking." },
        { key: "stats", name: "Stats Sprint", glyph: "σ", tint: Theme.blue, section: "PROBABILITY & RISK",
          tag: "STATS", page: "StatsSprintPage",
          keywords: "statistics mean variance correlation regression normal confidence sharpe",
          statsKeys: ["stats"],
          subtitle: "20 statistics questions in 10 minutes: variance, correlation, regression, the normal curve, "
                    + "confidence intervals and annualising volatility." },
        { key: "quantmaths", name: "Quant Maths", glyph: "∫", tint: Theme.blue, section: "PROBABILITY & RISK",
          tag: "INTERVIEW", page: "MockPage", props: { mode: "quantmaths" },
          keywords: "statistics regression correlation linear algebra matrix eigenvalue determinant calculus integral",
          statsKeys: ["quantmaths"],
          basis: "", about: "Decimals and fractions both work. Every answer comes with its working.",
          subtitle: "Ten typed interview problems in statistics, linear algebra and calculus, untimed, with the "
                    + "working after each one." },
        { key: "counting", name: "Counting Sprint", glyph: "ⁿCₖ", tint: Theme.orange, section: "PROBABILITY & RISK",
          tag: "COMBINATORICS", page: "QuizPage", props: { kind: "counting" },
          keywords: "combinatorics permutations combinations choose arrangements paths derangements",
          statsKeys: ["counting"],
          subtitle: "15 counting problems in 8 minutes: arrangements, committees, grid paths, stars and bars, "
                    + "inclusion-exclusion and derangements. Exact answers." },
        { key: "likelihood", name: "Likelihood List", glyph: "1>2", tint: Theme.blue, section: "PROBABILITY & RISK",
          tag: "RANKING", page: "LikelihoodPage", keywords: "rank order chance probability dice cards poker birthday",
          statsKeys: ["likelihood"],
          subtitle: "Eight rounds: put five events in order from most to least likely. Dice, cards, coins, "
                    + "birthdays and poker hands, closer together each round." },
        { key: "intervals", name: "Intervals", glyph: "[ ]", tint: Theme.orange, section: "PROBABILITY & RISK",
          tag: "RANGES", page: "IntervalsPage", keywords: "range bounds estimate expected value dots average calibration",
          statsKeys: ["intervals"],
          subtitle: "18 quantities, 30 seconds each: give a lower and upper bound. Hold the truth to score "
                    + "lower ÷ upper; miss and score nothing." },
        { key: "balloons", name: "Balloon Risk", glyph: "◉", tint: Theme.danger, section: "PROBABILITY & RISK",
          tag: "RISK", page: "BalloonPage", keywords: "pump pop bank",
          statsKeys: ["balloons-hidden"],
          subtitle: "Pump ten balloons for points and bank before they pop. "
                    + "Four colours, each with its own secret pop chance." },
        { key: "betting", name: "Edge & Sizing", glyph: "f*", tint: Theme.accent, section: "PROBABILITY & RISK",
          tag: "SIZING", page: "BettingPage", keywords: "kelly bankroll gamble bet",
          statsKeys: ["betting"],
          subtitle: "20 gambles and a $1,000 bankroll. Work out the odds, spot the bad bets and size the "
                    + "good ones. Scored against the Kelly criterion." },
        { key: "market", name: "Market Making", glyph: "⇅", tint: Theme.accent, section: "TRADING",
          tag: "INTERVIEW", page: "MarketPage", keywords: "bid ask spread dice cards quote",
          statsKeys: ["market"],
          subtitle: "Quote a bid and ask on a hidden sum of dice, cards, coins or numbered balls as it is revealed. "
                    + "A sharp trader picks you off; customers pay your spread." },
        { key: "position", name: "Position Tracker", glyph: "⇄", tint: Theme.orange, section: "TRADING", tag: "P&L",
          page: "PositionPage", keywords: "position pnl profit loss fills tape hit lift bid offer mark to market",
          statsKeys: ["position"],
          subtitle: "Eight rounds of fills flash past one at a time. Keep your net position and P&L in your head, "
                    + "then mark to market." },
        { key: "fermi", name: "Fermi Markets", glyph: "10ⁿ", tint: Theme.blue, section: "TRADING",
          tag: "ESTIMATE", page: "FermiPage", keywords: "estimate range order of magnitude",
          statsKeys: ["fermi"],
          subtitle: "Make a market on ten unknowns, from 2³⁷ to the distance to the Moon. Quote an honest 80% "
                    + "range: tight and right scores best." },
        { key: "orderbook", name: "Order Book", glyph: "▤", tint: Theme.orange, section: "TRADING", tag: "BOOK",
          page: "OrderBookPage", keywords: "depth ladder tape microprice queue",
          statsKeys: ["orderbook"],
          subtitle: "20 questions on reading a depth ladder and trade tape: spread, mid, microprice, sweep prices, "
                    + "queue position and the book after each order." },
        { key: "etf", name: "ETF Arbitrage", glyph: "≈", tint: Theme.blue, section: "TRADING", tag: "SIMULATION",
          page: "EtfPage", keywords: "arb hedge delta stocks",
          statsKeys: ["etf"],
          subtitle: "Two minutes of live quotes. Trade the ETF against its three stocks when it lags, "
                    + "and keep your delta hedged." },
        { key: "options", name: "Options Basics", glyph: "Δ", tint: Theme.warning, section: "TRADING",
          tag: "OPTIONS", page: "OptionsPage", keywords: "greeks delta put call parity straddle",
          statsKeys: ["options"],
          subtitle: "20 options questions in 10 minutes: payoffs, put-call parity, spreads, straddles, "
                    + "delta hedging and the Greeks. Starts easy, gets harder." },
        { key: "poker", name: "Hold'em Lab", glyph: "♠", tint: Theme.blue, section: "TRADING", tag: "POKER",
          page: "PokerHomePage", keywords: "poker holdem texas cards bots coach",
          statsKeys: [],
          subtitle: "No-limit Texas Hold'em against bots, with a coach that grades every decision. "
                    + "Plus drills, a beginner's course and hand history." },
        { key: "routes", name: "Route Count", glyph: "→↑", tint: Theme.blue, section: "REASONING",
          tag: "COUNTING", page: "ChallengePage", props: { mode: "routes" }, keywords: "grid paths waypoint",
          statsKeys: ["routes"],
          subtitle: "Count paths that visit or avoid a marked point. Ten grid puzzles in 3 minutes." },
        { key: "samples", name: "Sample Space", glyph: "P", tint: Theme.accent, section: "REASONING",
          tag: "PROBABILITY", page: "ChallengePage", props: { mode: "samples" }, keywords: "draw without replacement estimate",
          statsKeys: ["samples"],
          subtitle: "Estimate and calculate probabilities for draws without replacement. Ten questions in 3 minutes." },
        { key: "logic", name: "Logic Line", glyph: "A<B", tint: Theme.orange, section: "REASONING",
          tag: "DEDUCTION", page: "ChallengePage", props: { mode: "logic" }, keywords: "ordering clues positions",
          statsKeys: ["logic"],
          subtitle: "Use the clues to work out the order. Ten logic puzzles in 3 minutes." },
        { key: "maths", name: "Exact Maths", glyph: "×+", tint: Theme.accent, section: "REASONING",
          tag: "SPEED", page: "ChallengePage", props: { mode: "maths" }, keywords: "mental arithmetic",
          statsKeys: ["maths"], subtitle: "Use multiplication and percentages. Ten calculations in 3 minutes." },
        { key: "pattern", name: "Number Pattern", glyph: "+?", tint: Theme.blue, section: "REASONING",
          tag: "PATTERNS", page: "ChallengePage", props: { mode: "pattern" }, keywords: "alternating sequence",
          statsKeys: ["pattern"], subtitle: "Spot alternating steps and interleaved sequences. Ten puzzles in 3 minutes." },
        { key: "shift", name: "Data Shift", glyph: "μ", tint: Theme.orange, section: "REASONING",
          tag: "DATA", page: "ChallengePage", props: { mode: "shift" }, keywords: "mean average correction weighted estimate",
          statsKeys: ["shift"], subtitle: "Correct a mean or estimate a weighted average. Ten questions in 3 minutes." },
        { key: "trace", name: "Code Trace", glyph: "{ }", tint: Theme.accent, section: "REASONING",
          tag: "CODE", page: "ChallengePage", props: { mode: "trace" }, keywords: "loops parity algorithms",
          statsKeys: ["trace"], subtitle: "Follow a loop and find the final value. Ten questions in 3 minutes." },
        mock("optiver", "Optiver", "Opt", Theme.blue,
             "Candidates report all three tests at these lengths, with a point off for each wrong answer.",
             "Invitations also list ranking, intervals, order book and memory games. Practice those with Likelihood "
             + "List, Intervals, Order Book and Battery."),
        mock("sig", "SIG", "SIG", Theme.accent,
             "Candidates report 17 typed questions in 60 minutes on probability, expected value and counting.",
             "The test gets harder as it goes. A calculator is reported to be allowed, and fractions are accepted here."),
        mock("imc", "IMC", "IMC", Theme.blue,
             "Candidates report about 15 maths questions, but the time ranges from 15 minutes to an hour. The 30 minutes is our choice.",
             "Some offices use game-style tests instead. Memory, Arrow Game and Pattern Matrix are good practice for those."),
        mock("akuna", "Akuna Capital", "AC", Theme.orange,
             "Candidates in the 2027 cycle report 30 sequences, then 30 probability questions put as bets, on one 28-minute clock.",
             "Both parts share the clock, so time saved on the sequences goes to the bets."),
        mock("flow", "Flow Traders", "FT", Theme.accent,
             "The firm says its maths test is 75 questions in 10 minutes. Candidates report the sequences test and a point off for each wrong answer.",
             "Some candidates report a faster maths test of 60 questions in 6 minutes. Aim to finish early."),
        mock("maven", "Maven Securities", "MS", Theme.orange,
             "Candidates in the 2027 cycle report typed answers, with probability at 20 in 10 minutes and maths at 50 in 5. The sequences timing comes from the year before.",
             "The probability part is too fast to work everything out. Learn the standard problems first."),
        mock("fiverings", "Five Rings", "5R", Theme.accent,
             "Candidates report 17 typed questions with one minute each, mostly mental maths and estimation.",
             "Unused time does not carry over. For an estimate, within 5% scores in full."),
        mock("drw", "DRW", "DRW", Theme.orange,
             "A candidate reports six questions in 45 minutes, mainly probability with a random walk. Others mention linear algebra, statistics and calculus.",
             "Few questions and plenty of time: write each one out, then check it."),
        mock("citadel", "Citadel Securities", "CS", Theme.blue,
             "Candidates report about 15 typed probability and statistics questions. The 30 minutes comes from prep guides.",
             "That is two minutes a question. Skip a long one and take the marks elsewhere."),
        mock("xtx", "XTX Markets", "XTX", Theme.blue,
             "Prep guides describe about 20 questions in 60 minutes, with no going back: probability, linear algebra, calculus, algorithms and puzzles.",
             "Research applicants may also get machine learning and data questions, which are not covered here."),
        mock("twosigma", "Two Sigma", "2σ", Theme.orange,
             "Candidates report a test of statistics, regression and probability. The number of questions and the time are our choice.",
             "The real test also has coding and a data set to analyse. Practice those on a computer."),
        mock("jane", "Jane Street", "JS", Theme.accent,
             "Candidates report 45-minute calls with three to five problems on probability, expected value and bets.",
             "Talk through your reasoning aloud, as you would on the call. After each answer, ask yourself how it changes if one rule changes."),
        mock("hrt", "HRT", "HRT", Theme.blue,
             "Candidates report later calls that split maths from coding. The number of questions and the time are our choice.",
             "The first test is reported to be four coding problems in 70 minutes, which this app cannot run. This is practice for the calls after it."),
        mock("jump", "Jump Trading", "JT", Theme.accent,
             "Jump has not published a format and reports disagree. Most describe live interviews on probability, so this is our own mix.",
             "Say each assumption aloud before you calculate."),
        mock("deshaw", "D. E. Shaw", "DE", Theme.orange,
             "Candidates report calls of 45 to 60 minutes with probability and statistics problems. The number of questions is our choice.",
             "Real calls also cover your research and projects. Prepare a two-minute summary of each."),
        { key: "memory", name: "Memory", glyph: "▦", tint: Theme.orange, section: "GAMES", tag: "ASSESSMENT",
          page: "MemoryPage", keywords: "grid digits",
          statsKeys: ["memory-grid", "memory-digits"],
          subtitle: "Remember lit squares on a grid, or a growing string of digits. Three lives." },
        { key: "lookback", name: "Look Back", glyph: "N←", tint: Theme.accent, section: "GAMES",
          tag: "WORKING MEMORY", page: "LookBackPage", keywords: "n-back nback letters memory updating match",
          statsKeys: ["lookback"],
          subtitle: "Letters flash one at a time: tap when one matches the letter 1, 2, then 3 places back." },
        { key: "multitask", name: "Split Focus", glyph: "A|B", tint: Theme.blue, section: "GAMES",
          tag: "ASSESSMENT", page: "MultitaskPage", keywords: "multitask multitasking gauges letters",
          statsKeys: ["multitask"],
          subtitle: "Three minutes of multitasking: check equations while keeping drifting gauges in their "
                    + "bands, then catch the target letter too." },
        { key: "matrix", name: "Pattern Matrix", glyph: "▲●", tint: Theme.orange, section: "GAMES",
          tag: "ASSESSMENT", page: "MatrixPage", keywords: "abstract reasoning logic shapes puzzle inductive",
          statsKeys: ["matrix"],
          subtitle: "15 picture puzzles in 10 minutes: find the rule in a 3 × 3 grid of shapes and pick the "
                    + "missing one." },
        { key: "tower", name: "Tower", glyph: "▤▥", tint: Theme.accent, section: "GAMES", tag: "PLANNING",
          page: "TowerPage", keywords: "tower of london hanoi skyscrapers planning moves floors",
          statsKeys: ["tower"],
          subtitle: "Ten levels: rebuild the target from three towers of lettered floors in as few moves as "
                    + "you can, before the clock runs out." },
        { key: "battery", name: "Battery", glyph: "≡5", tint: Theme.blue, section: "GAMES", tag: "ASSESSMENT",
          page: "BatteryPage", keywords: "battery switching target code figure balloon window gamified",
          statsKeys: ["battery"],
          subtitle: "Five short games back to back: reach a target, match a code, deduce a figure, bank "
                    + "balloons and tap a shrinking window. Each out of 100." },
        { key: "arrows", name: "Arrow Game", glyph: "→", tint: Theme.danger, section: "GAMES", tag: "ATTENTION",
          page: "ArrowPage", keywords: "flanker arrows direction red opposite attention inhibition",
          statsKeys: ["arrows"],
          subtitle: "60 seconds: answer the centre arrow's direction and ignore the rest; when red, the "
                    + "opposite. +1 right, −1 wrong." },
        { key: "tworules", name: "Two Rules", glyph: "⇆", tint: Theme.blue, section: "GAMES", tag: "SWITCHING",
          page: "TwoRulesPage", keywords: "task switching odd even prime digit rule flexibility",
          statsKeys: ["tworules"],
          subtitle: "90 seconds: where the digit sits says the rule, odd or even, under or over 5, prime or "
                    + "not. +1 right, −1 wrong." },
        { key: "reaction", name: "Reaction Time", glyph: "⏱", tint: Theme.accent, section: "GAMES", tag: "REFLEX",
          page: "ReactionPage", keywords: "reaction speed reflex green tap",
          statsKeys: ["reaction"],
          subtitle: "Tap the moment the panel turns green. Five rounds, averaged; tapping early restarts "
                    + "the round." }
    ]

    function find(key) {
        return games.find(g => g.key === key)
    }
}
