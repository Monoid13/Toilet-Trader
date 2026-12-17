import java.time.LocalDate
import kotlin.math.abs
import kotlin.math.pow
import kotlin.math.sqrt

// Zetamac settings, as in the original game: which operations, and the ranges of the operands.
internal class ZetamacSettings(
    val ops: List<Boolean> = listOf(true, true, true, true),
    val add: List<Int> = listOf(2, 100, 2, 100),
    val mul: List<Int> = listOf(2, 12, 2, 100),
    val seconds: Int = 120
) {
    val standard get() = ops.all { it } && add == listOf(2, 100, 2, 100) && mul == listOf(2, 12, 2, 100) && seconds == 120

    companion object {
        fun load(data: Notebook?): ZetamacSettings {
            if (data == null) return ZetamacSettings()
            fun ints(key: String, fallback: List<Int>) =
                data.read(key).split(',').mapNotNull { it.toIntOrNull() }.takeIf { it.size == 4 } ?: fallback
            val ops = data.read("zetamac.ops").split(',').map { it == "1" }.takeIf { it.size == 4 } ?: listOf(true, true, true, true)
            return ZetamacSettings(ops, ints("zetamac.add", listOf(2, 100, 2, 100)), ints("zetamac.mul", listOf(2, 12, 2, 100)),
                data.read("zetamac.seconds", "120").toIntOrNull() ?: 120)
        }
    }

    fun save(data: Notebook) {
        data.put("zetamac.ops", ops.joinToString(",") { if (it) "1" else "0" })
        data.put("zetamac.add", add.joinToString(","))
        data.put("zetamac.mul", mul.joinToString(","))
        data.put("zetamac.seconds", seconds.toString())
    }
}

// Subtraction is addition in reverse and division multiplication in reverse, so every answer is whole.
internal fun Draws.sums(count: Int, settings: ZetamacSettings = ZetamacSettings()): List<Card> {
    fun range(values: List<Int>, i: Int) = minOf(values[i], values[i + 1]) to maxOf(values[i], values[i + 1])
    val (addA, addB) = range(settings.add, 0) to range(settings.add, 2)
    val (mulA, mulB) = range(settings.mul, 0) to range(settings.mul, 2)
    val ops = (0..3).filter { settings.ops[it] }.ifEmpty { listOf(0) }
    fun next(): Card {
        val op = pick(ops)
        return when (op) {
            0, 1 -> {
                val a = int(addA.first, addA.second).toLong()
                val b = int(addB.first, addB.second).toLong()
                if (op == 0) Card("Addition", "$a + $b", (a + b).toString())
                else Card("Subtraction", "${a + b} − $a", b.toString())
            }
            2 -> {
                val a = int(mulA.first, mulA.second).toLong()
                val b = int(mulB.first, mulB.second).toLong()
                Card("Multiplication", "$a × $b", (a * b).toString())
            }
            else -> {
                var a = int(mulA.first, mulA.second).toLong()
                if (a == 0L) a = 1
                val b = int(mulB.first, mulB.second).toLong()
                Card("Division", "${a * b} ÷ $a", b.toString())
            }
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

private fun integerText(v: Int) = if (v < 0) "−${-v}" else v.toString()
private fun Series.card() = Card(if (difficulty > 2) "Harder" else if (difficulty > 1) "Hard" else "Medium",
    shown.joinToString("") { integerText(it) + ",  " } + "?", integerText(answer), rule)
private fun Draws.seriesCards(count: Int) = seriesItems(count).map { it.card() }
private fun ArithmeticItem.card() = Card(categoryName, text, answer, options = choices)

internal fun dailySeed(day: Long, section: Int): String {
    val a = 0x9e3779b97f4a7c15uL
    val b = 0xbf58476d1ce4e5b9uL
    var x = ((day.toULong() * a) xor ((section + 1).toULong() * b) xor 0x51504441494c5931uL) + a
    x = (x xor (x shr 30)) * b
    x = (x xor (x shr 27)) * 0x94d049bb133111ebuL
    return (x xor (x shr 31)).toString()
}

private fun Draws.anySequence(): Pair<Int, Series> {
    val kind = int(0, 29)
    while (true) {
        val p = series(kind)
        if (p.usable()) return kind to p
    }
}

// A multiple-choice question on the size of a Fermi quantity: the truth and four powers of ten either side.
private fun Draws.magnitude(q: FermiQuestion): Card {
    val place = int(0, 4)
    val choices = (0 until 5).map { formatQuantity(q.truth * 10.0.pow(it - place)) }
    val unit = if (q.unit.isEmpty()) "" else if (q.unit.startsWith("%")) q.unit else " " + q.unit
    var why = q.explanation
    if (why.isNotEmpty() && !why.endsWith(".")) why += "."
    why += (if (why.isEmpty()) "" else " ") + "Truth: " + formatFull(q.truth) + unit + "."
    return Card(q.category, "Closest to the truth: " + q.prompt + if (q.unit.isEmpty()) "" else " (${q.unit})", choices[place], why, choices)
}

// The Daily Workout: 30 questions in seven sections, each from a seed made from the date alone.
internal fun daily(date: LocalDate) = (0..6).flatMap { section ->
    val stream = PracticeRandom(dailySeed(date.toEpochDay(), section))
    with(Draws(stream)) {
        when (section) {
            0 -> sums(10)
            1 -> {
                val categories = MutableList(8) { it }
                shuffle(categories)
                List(4) { arithmeticItem(categories[it % 8]).card() }
            }
            2 -> {
                val seen = mutableSetOf<List<Int>>()
                val kinds = mutableSetOf<Int>()
                List(4) {
                    var (kind, p) = anySequence()
                    var tries = 0
                    while (tries < 50 && (p.shown in seen || kind in kinds)) {
                        anySequence().let { kind = it.first; p = it.second }
                        tries++
                    }
                    seen.add(p.shown)
                    kinds.add(kind)
                    p.card()
                }
            }
            3 -> probabilitySet(stream, 3).map {
                Card(it.topic, it.text, probabilityAnswer(it.answer) + if (it.percent) "%" else "", it.explanation,
                    tolerance = it.tight, loose = it.loose, exact = it.answer)
            }
            4 -> List(3) { i ->
                val q = optionsQuestion(pick((0 until 8).filter { optionsCategoryTier(it) == 1 + i % 3 }))
                Card(q.categoryName, q.text, q.answer, q.explanation, q.choices.toList())
            }
            5 -> List(3) { i ->
                val q = bookQuestion(pick((0 until 8).filter { bookCategoryTier(it) == 1 + i % 3 }))
                Card(q.categoryName, ladderText(q), q.answer, q.explanation, q.choices.toList())
            }
            else -> {
                val used = BooleanArray(fermiFacts.size)
                List(3) { k ->
                    if (chance(0.4)) {
                        val pick = pick(fermiFacts.indices.filter { !used[it] })
                        used[pick] = true
                        magnitude(fermiFacts[pick])
                    } else magnitude(fermiComputed(1 + k % 3))
                }
            }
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
        "zetamac" -> sums(500, ZetamacSettings.load(data))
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

internal fun planFor(key: String, count: Int, data: Notebook? = null): Plan {
    if (key in formats) return challengePlan(key)
    if (key == "zetamac") return Plan(count, count, ZetamacSettings.load(data).seconds, 0, false)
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
