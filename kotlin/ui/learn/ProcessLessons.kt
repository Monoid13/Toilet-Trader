internal fun processLessons() = Course("process", "Random processes", "↻", "Markov chains, \"who wins first\" and the coupon collector.", listOf(
    Lesson("process-markov", "Markov chains and \"who wins first\"", "Set up one equation per state, races between events and long-run shares.", 8,
        listOf(
            Block("bullets", "Write one unknown per state: the chance of winning, or the expected time, from there.\nWrite one equation per state by conditioning on the next step.\nSolve them, remembering that a state can lead back to itself."),
            Block("heading", "Taking turns"),
            Block("formula", "P(first player wins) = p ÷ (1 − (1 − p)²)"),
            Block("para", "Here p is the chance of success on each turn. The first player wins on turn 1, or after a full round of misses the game starts again."),
            Block("heading", "Which comes first"),
            Block("para", "If on each try A happens with chance a and B with chance b, A comes first with chance a ÷ (a + b): ignore the tries where neither happens."),
            Block("heading", "The long run"),
            Block("formula", "Stationary distribution: π = πP"),
            Block("para", "For two states, with chance a of leaving the first and b of leaving the second each step, the long-run share of time in the first is b ÷ (a + b)."),
        ), listOf(
            Example("process-markov-e1", "First head wins", "Two players take turns flipping a coin, and the first head wins. What is the first player's chance?", "½ ÷ (1 − (½)²) = ½ ÷ ¾ = 2/3. With a die and \"first six wins\" the same formula gives (1/6) ÷ (11/36) = 6/11.", "2/3"),
            Example("process-markov-e2", "HH before TH", "A coin is flipped until HH or TH appears. What is the chance HH comes first?", "Once a T has appeared, the next H completes TH before HH can happen. So HH wins only if the first two flips are HH: ¼.", "1/4"),
            Example("process-markov-e3", "8 before 7", "Two dice are rolled until the total is 7 or 8. What is the chance 8 comes first?", "8 has chance 5/36 and 7 has 6/36 each roll.\n5 ÷ (5 + 6) = 5/11.", "5/11"),
            Example("process-markov-e4", "Sunny days", "A sunny day stays sunny with chance 0.8; a rainy day turns sunny with chance 0.4. What share of days are sunny in the long run?", "Sunny turns rainy with chance a = 0.2; rain turns sunny with b = 0.4.\n0.4 ÷ (0.2 + 0.4) = 2/3.", "2/3"),
        ), listOf(
            "Forgetting that a state can return to itself.",
        ), listOf("probability")),
    Lesson("process-coupons", "Coupon collector and waiting for all", "How long it takes to see every type, by adding geometric waits.", 6,
        listOf(
            Block("formula", "Tries to see all n types = n × (1 + 1/2 + … + 1/n)"),
            Block("para", "Break the wait into stages. With i types already seen, a new one turns up with chance (n − i)/n, so that stage takes n/(n − i) tries on average. Add the stages."),
            Block("para", "For large n this is about n × (ln n + 0.58)."),
        ), listOf(
            Example("process-coupons-e1", "Every face of a die", "How many rolls does it take to see all six faces, on average?", "6 × (1 + 1/2 + 1/3 + 1/4 + 1/5 + 1/6) = 6 × 49/20 = 14.7.", "14.7"),
            Example("process-coupons-e2", "Three types", "There are 3 equally likely types. How many tries to see all?", "3 × (1 + 1/2 + 1/3) = 3 × 11/6 = 5.5.", "5.5"),
            Example("process-coupons-e3", "Two types", "There are 2 equally likely types. How many tries to see both?", "1 for the first, then 2 on average for the other: 3.", "3"),
            Example("process-coupons-e4", "The first repeat", "A die is rolled until some face repeats. How many rolls does it take, on average?", "Add P(more than k rolls are needed) for k = 0, 1, 2, …:\n1 + 1 + 5/6 + 20/36 + 60/216 + 120/1296 + 120/7776 = 1223/324 ≈ 3.77.", "≈ 3.77"),
        ), listOf(
            "Using n ln n for small n: it is too rough (6 ln 6 ≈ 10.8, against 14.7).",
        ), listOf("probability", "intervals")),
))
