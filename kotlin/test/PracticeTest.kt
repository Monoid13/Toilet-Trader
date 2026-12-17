// Native v1.21.2 reference. Each fingerprint covers eight consecutive
// papers from a fresh stream. Hash UTF-8 bytes and one newline per field.
private val expected = mapOf(
    "optiver" to -2060442375, "akuna" to -672120296, "flow" to 2010971413, "maven" to 1429553033,
    "routes" to 1370541485, "logic" to -1505767480, "samples" to 1431849988,
    "maths" to 85986126, "pattern" to 1523816788, "trace" to 316541778,
    "shift" to -2002145513, "imc" to 1515308497, "sig" to -220954441,
    "drw" to -1732906763, "jane" to 1986875987, "citadel" to -1822583024,
    "hrt" to 60097572, "jump" to -1223172159, "twosigma" to 495441831,
    "xtx" to 590144130, "fiverings" to 533080051, "deshaw" to 682985991
)

private fun checkPapers() {
    check(expected.keys == formats.keys)
    check(challengePaper(PracticeRandom("123456789"), "unknown").isEmpty())
    for (mode in formats.keys) {
        val stream = PracticeRandom("123456789")
        val plan = challengePlan(mode)
        var fingerprint = 0
        fun field(value: String) {
            for (byte in value.encodeToByteArray())
                fingerprint = 31 * fingerprint + (byte.toInt() and 255)
            fingerprint = 31 * fingerprint + 10
        }
        repeat(8) {
            val paper = challengePaper(stream, mode)
            check(paper.size == plan.count)
            check(paper.map { it.prompt }.toSet().size == paper.size)
            for (q in paper) {
                check(q.correct in 0..3 && q.choices.size == 4 && q.choices.toSet().size == 4)
                check(q.prompt.isNotBlank() && q.working.isNotBlank())
                field(q.kind)
                field(q.level)
                field(q.prompt)
                field(q.working)
                field(q.correct.toString())
                q.choices.forEach(::field)
            }
        }
        check(fingerprint == expected[mode]) { "$mode changed: $fingerprint" }
    }
}

private fun checkAttention() {
    val stream = PracticeRandom("123456789")
    for (phase in 0..2) {
        val trials = switchTrials(stream, phase, 400)
        check(trials.size == 400)
        for ((i, trial) in trials.withIndex()) {
            val digit = trial.digit
            check(digit in 1..9 && digit != 5)
            val answer = when (trial.rule) {
                0 -> digit in listOf(1, 3, 7, 9)
                1 -> digit <= 4
                2 -> digit in listOf(2, 3, 7)
                else -> error("unknown rule")
            }
            check(trial.answerLeft == answer)
            check(trial.switched == (i > 0 && trials[i - 1].rule != trial.rule))
            if (i >= 4) check((i - 4 until i).any { trials[it].answerLeft != answer })
        }
    }
    repeat(20) {
        for (block in lookBackBlocks(stream)) {
            check(block.letters.size == 20 + block.n)
            check(block.target.count { it } == 6 && block.lure.count { it } == 3)
            for (i in block.letters.indices) {
                fun matches(offset: Int) = offset > 0 && i >= offset && block.letters[i] == block.letters[i - offset]
                check(block.target[i] == matches(block.n))
                check(block.lure[i] == (!block.target[i] && (matches(block.n - 1) || matches(block.n + 1))))
            }
        }
    }
    val arrows = arrowTrials(stream, 400)
    for (a in arrows) check(a.answerLeft == (if (a.red) !a.centreLeft else a.centreLeft))
    check(arrows.toList().windowed(4).none { row -> row.all { it.red } })
    check(memoryCells(7, 49) { 0.45 }.toSet().size == 48)
    check(memoryDigits(4) { 0.01 } == "0000")
    check(memoryInput("078", "back", 4) == "07")
    check(reactionPoints(200.0) == 100 && reactionPoints(350.0) == 50 && reactionPoints(501.0) == 0)
    check(lookBackScore(3, 1, 6) == 33 && lookBackScore(1, 2, 6) == 0)
    check(towerPoints(true, 4, 3, 5.0, 10) == 105)
}

private fun checkRandom() {
    // Interleaved draws recorded from the original C++ implementation.
    val stream = PracticeRandom("18446744073709551615")
    for ((integer, real, normal) in listOf(
        Triple(168, 6.2944913480844669, 5.872329155017523),
        Triple(287, 1.7868669782105382, 6.8199397678626132)
    )) {
        check(stream.drawInt(1000, -32) == integer)
        check(stream.drawReal(-1.1, 9.2) == real)
        check(kotlin.math.abs(stream.drawNormal(7.0, 2.0) - normal) < 1e-13)
        check(stream.drawNormal(3.0, -1.0) == 3.0)
        stream.drawChance(0.42)
    }
    // No random output is consumed when the standard deviation is zero.
    val zero = PracticeRandom("0")
    check(zero.drawNormal(5.0, 0.0) == 5.0 && zero.drawInt(1000, -32) == 457)
}

private fun checkFocus() {
    val game = SplitFocus(PracticeRandom("123456789"), 180.0)
    var i = 0
    while (!game.finished) {
        game.step(if (i % 2 == 1) 0.033 else 0.034)
        if (i % 90 == 0 && i % 700 < 400) {
            val parts = game.equation.split(" ")
            val a = parts[0].toInt()
            val b = parts[2].toInt()
            val answer = when (parts[1]) {
                "+" -> a + b
                "−" -> a - b
                "×" -> a * b
                else -> error("Unknown operator")
            }
            val saysTrue = i % 11 < 4
            check(game.answer(saysTrue) == (saysTrue == (answer == parts[4].toInt())))
        }
        if (i % 39 == 0) game.tapGauge(i % 5 - 1)
        if (i % 65 == 0) game.tapAlert()
        for (g in game.gauges) check(g.value in 0.0..1.0 && g.out == (g.value !in g.low..g.high))
        i++
    }
    check(game.level == 3 && game.gauges.size == 3 && game.buckets.size == 12)
    check(game.score == -701 && game.results.mathCorrect == 23 && game.results.mathMissed == 14)
    check(game.results.gaugeFixes == 32 && game.results.alertHits == 2)
    check(kotlin.math.round(game.buckets.sumOf { it.mathPoints + it.alertPoints - it.gaugePenalty }).toInt() == game.score)
    game.step(0.1)
    check(!game.answer(true) && !game.tapAlert() && !game.tapGauge(0) && game.score == -701)
}

private fun checkTowers() {
    val levels = towerGame(PracticeRandom("1"))
    check(levels.size == 10)
    for (level in levels) {
        val stacks = level.start
        check(stacks.flatMap { it.toList() }.sorted() == (0 until level.floors).toList())
        check(!towerSolved(stacks, level.target))
        // Search backwards from the target using legal moves on the displayed arrays.
        val seen = mutableSetOf(level.target.contentDeepToString())
        var layer = listOf(level.target)
        for (d in 1..level.minMoves) {
            val next = mutableListOf<Array<Array<Int>>>()
            for (position in layer) for (from in 0..2) for (to in 0..2) {
                val result = towerMove(position, from, to)
                if (seen.add(result.contentDeepToString())) next.add(result)
            }
            check(next.any { towerSolved(it, stacks) } == (d == level.minMoves))
            layer = next
        }
    }
}

private fun checkEighty() {
    val session = EightySession(PracticeRandom("123456789"))
    check(session.total == 80 && session.index == 0 && session.submit(5).isEmpty())
    repeat(80) { i ->
        check(session.index == i && session.choices.toSet().size == 5)
        val answer = session.correctChoice
        val expected = session.choices[answer]
        val prompt = session.question
        when (i % 4) {
            0 -> check(session.submit(-1) == "skipped" && session.mistakes.last().given.isEmpty())
            1 -> {
                val wrong = (answer + 1) % 5
                val given = session.choices[wrong]
                check(session.submit(wrong) == "wrong")
                val missed = session.mistakes.last()
                check(missed.text == prompt && missed.given == given && missed.answer == expected)
            }
            else -> check(session.submit(answer) == "correct")
        }
    }
    check(session.submit(0).isEmpty() && session.choices.isEmpty() && session.index == 80)
    check(session.score(true) == 20 && session.score(false) == 40 && session.mistakes.size == 40)
    check(session.breakdown.size == 8 && session.breakdown.all { it.total == 10 && it.correct + it.wrong + it.skipped == 10 })
    check(session.breakdown.sumOf { it.skipped } == 20 && session.breakdown.sumOf { it.wrong } == 20)
}

private fun checkSizeUp() {
    val rng = PracticeRandom("0")
    repeat(6) {
        val pairs = sizeUpPairs(rng)
        check(pairs.size == 40 && pairs.map { setOf(it.leftText, it.rightText) }.toSet().size == 40)
        var balance = 0
        for ((i, p) in pairs.withIndex()) {
            check(p.tier == minOf(3, i / 14 + 1) && p.leftText != p.rightText)
            balance += if (p.leftBigger) 1 else -1
            check(balance in -4..4)
            if (i >= 4) check((i - 4 until i).any { pairs[it].leftBigger != p.leftBigger })
            if (p.leftText.contains(" ÷ ") && p.rightText.contains(" ÷ ")) {
                fun quotient(text: String) = text.split(" ÷ ").let { it[0].toDouble() / it[1].toDouble() }
                check((quotient(p.leftText) > quotient(p.rightText)) == p.leftBigger)
            }
            if ("293 ÷ 8" in p.working) check("36.62" in p.working)
        }
    }
}

private fun checkChain() {
    var wait = 0
    var completed = 0
    val game = ChainGame(PracticeRandom("101")) { delay, _, done ->
        wait = delay
        if (done) completed++
    }
    game.start()
    repeat(12) { i ->
        check(game.running && game.index == i && wait == 600 && game.phase == "show")
        game.advance()
        var value = game.showText.toInt()
        check(wait == 1000 && game.stepCount == 4 + (i / 4) * 2)
        repeat(game.stepCount) {
            game.advance()
            check(wait == 120 && game.showText.isEmpty())
            game.advance()
            val operand = game.showText.drop(2).toInt()
            value = when (game.showText.first()) {
                '+' -> value + operand
                '−' -> value - operand
                '×' -> value * operand
                '÷' -> {
                    check(value % operand == 0)
                    value / operand
                }
                else -> error("unknown operation")
            }
            check(value in 1..999)
        }
        game.advance()
        game.advance()
        check(wait == 0 && game.phase == "answer")
        when (i) {
            0 -> game.skip()
            1 -> {
                game.pressKey("0")
                game.submit()
            }
            else -> {
                value.toString().forEach { game.pressKey(it.toString()) }
                game.submit()
            }
        }
        check(game.last!!.answer == value)
        if (i < 2) {
            check(game.phase == "reveal")
            game.next()
        }
    }
    check(completed == 1 && game.finished && game.score == 10 && game.skipped == 1 && game.wrong == 1)
    game.reset()
    game.advance()
    check(!game.running && !game.finished && game.review.isEmpty())
    game.start()
    game.stop()
    check(game.finished && game.review.isEmpty() && completed == 2)
}

// Text fingerprints of the ports, recorded once the output matched the native
// generators line for line from the same seeds.
private val portPrints = mapOf(
    "likelihood" to -998982458, "intervals" to -37416816, "fermi" to -643177667, "battery" to 1523639207, "fairprice" to 1856127193, "wholenumbers" to 1359065712,
    "counting" to 2009303273, "probability" to 1081346006, "stats" to 29780958, "options" to -158331435,
    "orderbook" to 1122337089, "matrix" to 918806846, "sequences-hard" to 641451787, "estimates" to -337491689,
    "position" to 1116576856
)

private fun portPrint(key: String): Int {
    val stream = PracticeRandom("123456789")
    var print = 0
    fun field(value: Any) {
        for (byte in value.toString().encodeToByteArray()) print = 31 * print + (byte.toInt() and 255)
        print = 31 * print + 10
    }
    repeat(5) {
        when (key) {
            "likelihood" -> for (r in likelihoodGame(stream)) {
                field(r.tier)
                for (e in r.events) { field(e.text); field(e.working); field(e.family) }
                r.ranking.forEach(::field)
            }
            "intervals" -> for (q in intervalPaper(stream)) {
                field(q.kind); field(q.prompt); field(q.unit); field(q.working); field(q.dots.size); q.grid.forEach(::field)
            }
            "fermi" -> for (q in fermiPaper(stream)) {
                field(q.category); field(q.prompt); field(q.unit); field(q.explanation); field(q.tier); field(q.kind)
            }
            "battery" -> {
                val p = targetPuzzle(stream)
                p.numbers.forEach(::field); field(p.target); field(p.solution)
                val c = codeItem(stream)
                c.choices.forEach(::field); field(c.correct)
                val f = hiddenFigure(stream)
                field(f.shape); field(f.colour); field(f.fill)
                burstPoints(stream).forEach(::field)
            }
            "fairprice" -> for (b in fairPricePaper(stream)) {
                field(b.kind); field(b.prompt); field(b.fair); field(b.working); field(b.correct)
                b.choices.forEach(::field); b.mistakes.forEach(::field)
            }
            "counting" -> for (q in countingPaper(stream, 15)) { field(q.kind); field(q.text); field(q.answer); field(q.explanation) }
            "probability" -> for (q in probabilitySet(stream, 12)) { field(q.kind); field(q.topic); field(q.text); field(q.explanation) }
            "stats" -> for (q in statsPaper(stream, 20)) {
                field(q.category); field(q.text); field(q.explanation); field(q.correct); q.choices.forEach(::field)
            }
            "options" -> for (q in optionsPaper(stream, 20)) {
                field(q.category); field(q.text); field(q.explanation); field(q.correct); q.choices.forEach(::field)
            }
            "orderbook" -> for (q in bookPaper(stream, 20)) {
                field(q.category); field(describeBook(q.book)); field(describeTape(q.tape.toList())); q.events.forEach(::field)
                field(q.text); field(q.explanation); field(q.correct); q.choices.forEach(::field)
            }
            "matrix" -> for (p in matrixPaper(stream, 15)) {
                for (c in p.cells) for (d in c) field(d - '0')
                field(p.correct); p.explanation.forEach(::field)
            }
            "sequences-hard" -> for (p in Draws(stream).hardSeriesItems(15)) { p.shown.forEach(::field); field(p.answer); field(p.rule) }
            "estimates" -> { val run = EstimationRun(stream); repeat(40) { val p = run.next(); field(p.kind); field(p.text) } }
            "position" -> for (r in positionGame(stream, 8)) {
                r.fills.forEach { field(it.text) }; field(r.mark); field(r.position); field(r.pnlText); field(r.explanation)
            }
            "wholenumbers" -> for (w in wholeNumbersPaper(stream)) {
                field(w.kind); field(w.prompt); field(w.answer); field(w.working)
            }
        }
    }
    return print
}

private fun checkPorts() {
    for ((key, expected) in portPrints) {
        val print = portPrint(key)
        check(print == expected) { "$key changed: $print" }
    }
    // Spot values from the native tests.
    check(parseQuantity("2.5M") == 2.5e6 && parseQuantity("1,200") == 1200.0 && parseQuantity("2.5MM") == null)
    check(formatQuantity(1234567.0) == "1.23M" && formatQuantity(999950.0) == "1M" && formatQuantity(99.96) == "100")
    check(formatFull(331449281.0) == "331,449,281" && formatFull(9.80665) == "9.80665")
    check(scoreFermiQuote(1.0, 2.0, 1.5).points == 90 && scoreFermiQuote(1.0, 2.0, 2.2).points == 76)
    check(intervalScore(10.0, 20.0, 20.0) == 50 && intervalScore(10.0, 20.0, 21.0) == 0)
    check(fermiChoose(49, 6) == 13983816.0 && fermiFactorial(15) == 1307674368000.0)
    check(cFixed(0.125, 2) == "0.12" && cFixed(0.375, 2) == "0.38" && cFixed(2.5, 0) == "2")
}

fun main() {
    checkPorts()
    checkChain()
    checkEighty()
    checkSizeUp()
    checkRandom()
    checkFocus()
    checkTowers()
    checkPapers()
    checkAttention()
    val plan = challengePlan("maven")
    check(plan.split == 50 && plan.count == 70 && plan.seconds == 300 && plan.secondSeconds == 600)
    val expired = expireSection(arrayOf(1, -1, 2), plan.split)
    val result = attempt(plan.count, 2, expired)
    check(expired.size == 50 && expired.last() == -2)
    check(result.skipped == 1 && result.unreached == 67 && result.historyScore == 20.0 / 70)
    val paper = challengePaper(PracticeRandom("123456789"), "logic")
    val answers = Array(paper.size) { paper[it].correct }
    check(sectionScore(paper, answers, 0, 10, "Stretch") == "4 / 4")
    check(sectionScore(paper, answers, 0, 5, "") == "5 / 5")
    println("Practice checks passed for ${formats.size} paper formats, random draws, 80 in 8, Split Focus, Tower, Size Up, attention, memory and scoring.")
}
