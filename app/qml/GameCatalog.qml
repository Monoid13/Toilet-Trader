pragma Singleton
import QtQuick

// Every game and destination on the Practice tab, in launcher order. `section` is empty for the two at the top
// (they have their own cards). `statsKeys` are the StatsStore keys a game records its scores under.
QtObject {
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
        { key: "zetamac", name: "Zetamac Arithmetic", glyph: "±", tint: Theme.accent, section: "MENTAL MATHS",
          tag: "SPEED", page: "ZetamacPage", keywords: "arithmetic speed drill",
          statsKeys: ["zetamac"],
          subtitle: "Classic 120-second drill. + − × ÷, auto-advances on the right answer." },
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
          tag: "PROBABILITY", page: "ChallengePage", props: { mode: "samples" }, keywords: "draw without replacement",
          statsKeys: ["samples"],
          subtitle: "Find the probability of a particular draw without replacement. Ten questions in 3 minutes." },
        { key: "logic", name: "Logic Line", glyph: "A<B", tint: Theme.orange, section: "REASONING",
          tag: "DEDUCTION", page: "ChallengePage", props: { mode: "logic" }, keywords: "ordering clues positions",
          statsKeys: ["logic"],
          subtitle: "Use the clues to work out the order. Ten logic puzzles in 3 minutes." },
        { key: "imc", name: "IMC Practice", glyph: "IMC", tint: Theme.blue, section: "MOCK ASSESSMENTS",
          tag: "MOCK", page: "ChallengePage", props: { mode: "imc" }, keywords: "online assessment speed reasoning",
          statsKeys: ["imc"],
          subtitle: "Unofficial speed round. Solve ten grid and ordering puzzles in 2 minutes." },
        { key: "sig", name: "SIG Practice", glyph: "SIG", tint: Theme.accent, section: "MOCK ASSESSMENTS",
          tag: "MOCK", page: "ChallengePage", props: { mode: "sig" }, keywords: "online assessment Susquehanna probability",
          statsKeys: ["sig"],
          subtitle: "Unofficial probability and counting round. Ten questions in 4 minutes." },
        { key: "drw", name: "DRW Practice", glyph: "DRW", tint: Theme.orange, section: "MOCK ASSESSMENTS",
          tag: "MOCK", page: "ChallengePage", props: { mode: "drw" }, keywords: "online assessment reasoning probability",
          statsKeys: ["drw"],
          subtitle: "Unofficial mixed round. Switch between deduction and probability for ten questions in 3 minutes." },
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
