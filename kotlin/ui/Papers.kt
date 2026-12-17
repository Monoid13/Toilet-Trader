import java.time.LocalDate
import kotlin.math.abs
import kotlin.math.pow
import kotlin.math.sqrt

internal fun bank(key: String): List<Card> {
    val input = requireNotNull(Card::class.java.getResourceAsStream("/papers/$key.tsv"))
    return input.bufferedReader().useLines { lines ->
        lines.map { line ->
            val f = line.replace("\\n", "\n").split('\t')
            Card(f[1], f[2], f[3], f[4], f.drop(7), tolerance = f[5].toDouble(),
                loose = f[6].toDouble(), level = f[0])
        }.toList()
    }
}

internal fun Draws.paper(key: String, vararg counts: Int, first: Int = 1): List<Card> {
    val tiers = bank(key).groupBy { it.level.toInt() }
    return counts.flatMapIndexed { i, count ->
        val pool = tiers.getValue(i + first).toMutableList()
        shuffle(pool)
        // Use one of each topic before drawing a second of the same type.
        val seen = mutableSetOf<String>()
        val (fresh, rest) = pool.partition { seen.add(it.topic) }
        require(pool.size >= count)
        (fresh + rest).take(count)
    }
}

internal fun Draws.sums(count: Int): List<Card> {
    fun next(): Card {
        val op = int(0, 3)
        val a = int(2, if (op < 2) 100 else 12)
        val b = int(2, 100)
        return when (op) {
            0 -> Card("Arithmetic", "$a + $b", (a + b).toString())
            1 -> Card("Arithmetic", "${a + b} − $a", b.toString())
            2 -> Card("Arithmetic", "$a × $b", (a * b).toString())
            else -> Card("Arithmetic", "${a * b} ÷ $a", b.toString())
        }
    }
    return buildList {
        repeat(count) {
            var item = next()
            var tries = 0
            while (lastOrNull()?.prompt == item.prompt && tries++ < 5) item = next()
            add(item)
        }
    }
}

private fun Draws.seriesCards(count: Int) = seriesItems(count).map {
    Card("Next term", it.shown.joinToString(",  ") + ",  ?", it.answer.toString(), it.rule)
}
private fun ArithmeticItem.card() = Card(categoryName, text, answer, options = choices)

internal fun dailySeed(day: Long, section: Int): String {
    val a = 0x9e3779b97f4a7c15uL
    val b = 0xbf58476d1ce4e5b9uL
    var x = ((day.toULong() * a) xor ((section + 1).toULong() * b) xor 0x51504441494c5931uL) + a
    x = (x xor (x shr 30)) * b
    x = (x xor (x shr 27)) * 0x94d049bb133111ebuL
    return (x xor (x shr 31)).toString()
}

internal fun daily(date: LocalDate) = (0..6).flatMap { section ->
    with(Draws(PracticeRandom(dailySeed(date.toEpochDay(), section)))) {
        when (section) {
            0 -> sums(10)
            1 -> arithmeticItems(4).map { it.card() }
            2 -> seriesCards(4)
            3 -> paper("probability", 2, 1)
            4 -> paper("options", 1, 1, 1)
            5 -> paper("orderbook", 1, 1, 1)
            else -> paper("magnitude", 3, first = 0)
        }
    }
}

internal val bookTopics = (0 until 8).map { bookCategoryName(it) }.toSet()

// The ladder as text: asks from the top down, then bids, then any orders and tape.
internal fun ladderText(q: BookQuestion) = buildString {
    for (l in q.book.asks.reversed()) appendLine("ASK  " + formatCents(l.price).padStart(8) + "  " + commas(l.size.toLong()).padStart(6))
    for (l in q.book.bids) appendLine("BID  " + formatCents(l.price).padStart(8) + "  " + commas(l.size.toLong()).padStart(6))
    if (q.events.isNotEmpty()) appendLine().also { q.events.forEach { appendLine(it) } }
    if (q.tape.isNotEmpty()) appendLine().also { appendLine("Tape: " + describeTape(q.tape.toList())) }
    appendLine()
    append(q.text)
}

private fun choiceCard(topic: String, text: String, choices: Array<String>, correct: Int, why: String, tier: Int) =
    Card(topic, text, choices[correct], why, choices.toList(), level = tier.toString())

internal fun questions(key: String, stream: PracticeRandom, data: Notebook): List<Card> = with(Draws(stream)) {
    when (key) {
        in formats -> challengePaper(stream, key).map {
            Card(it.kind, it.prompt, it.choices[it.correct], it.working, it.choices.toList(), level = it.level)
        }
        "eighty" -> arithmeticItems(80).map { it.card() }
        "sizeup" -> sizeUpPairs(stream).map {
            Card("Bigger expression", "Which is greater?\n${it.leftText}   or   ${it.rightText}",
                if (it.leftBigger) it.leftText else it.rightText, it.working, listOf(it.leftText, it.rightText))
        }
        "zetamac" -> sums(500)
        "estimates" -> EstimationRun(stream).let { run ->
            List(300) {
                val p = run.next()
                val shown = formatEstimationNumber(p.answer) + if (p.percent) "%" else ""
                Card(p.kindName, p.text, shown, "Exact: $shown. " + p.tip, tolerance = abs(p.answer) * .05,
                    loose = abs(p.answer) * .15, level = p.tier.toString(), exact = p.answer)
            }
        }
        "sequences" -> seriesCards(20)
        "sequences-hard" -> hardSeriesItems(15).map {
            Card("Harder", it.shown.joinToString(",  ") { n -> if (n < 0) "−${-n}" else n.toString() } + ",  ?",
                if (it.answer < 0) "−${-it.answer}" else it.answer.toString(), it.rule)
        }
        "counting" -> countingPaper(stream, 15).map {
            Card(it.kindName, it.text, it.answer, it.explanation, level = it.tier.toString())
        }
        "wholenumbers" -> wholeNumbersPaper(stream).map {
            Card(it.kindName, it.prompt, it.answer, it.working, level = it.tier.toString())
        }
        "fairprice" -> fairPricePaper(stream).map {
            Card(it.kindName, it.prompt, it.fair, it.working, it.choices.toList(), level = it.tier.toString())
        }
        "probability" -> probabilitySet(stream, 12).map {
            Card(it.topic, it.text, probabilityAnswer(it.answer) + if (it.percent) "%" else "", it.explanation,
                tolerance = it.tight, loose = it.loose, points = 2, exact = it.answer)
        }
        "stats" -> statsPaper(stream, 20).map { choiceCard(it.categoryName, it.text, it.choices, it.correct, it.explanation, it.tier) }
        "options" -> optionsPaper(stream, 20).map { choiceCard(it.categoryName, it.text, it.choices, it.correct, it.explanation, it.tier) }
        "orderbook" -> bookPaper(stream, 20).map { choiceCard(it.categoryName, ladderText(it), it.choices, it.correct, it.explanation, it.tier) }
        "matrix" -> matrixPaper(stream, 15).map {
            Card("Pattern matrix", it.cells.take(8).joinToString(" "), it.choices[it.correct], it.explanation.joinToString(" "),
                it.choices.toList(), level = it.tier.toString())
        }
        "daily" -> daily(LocalDate.now())
        "review" -> data.cards(false).ifEmpty { data.cards(false, early = true) }.take(30)
        "arrows" -> arrowTrials(stream, 500).map {
            val f = if (it.flanksLeft) "←" else "→"
            val c = if (it.centreLeft) "←" else "→"
            Card(if (it.red) "Opposite" else "Centre", "$f $f $c $f $f", if (it.answerLeft) "←" else "→",
                options = listOf("←", "→"))
        }
        else -> error("Unknown paper $key")
    }
}

// The answer as the original quiz printed it: fewer decimals for bigger numbers, zeros dropped.
internal fun probabilityAnswer(v: Double): String {
    val a = abs(v)
    val text = trimmed(a, if (a >= 100) 1 else if (a >= 10) 2 else 3)
    return if (v < 0) "−$text" else text
}

internal fun planFor(key: String, count: Int): Plan {
    if (key in formats) return challengePlan(key)
    val seconds = when (key) {
        "eighty", "counting", "probability" -> 480
        "wholenumbers" -> wholeNumbersSeconds()
        "sizeup", "zetamac" -> 120
        "fairprice" -> fairPriceSeconds()
        "estimates" -> 180
        "arrows" -> 60
        "daily", "review" -> 0
        else -> 600
    }
    return Plan(count, count, seconds, 0, false)
}
