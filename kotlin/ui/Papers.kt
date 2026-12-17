import java.time.LocalDate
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

internal fun Draws.estimate(index: Int): Card {
    val n = int(127, if (index < 8) 999 else 9999)
    val k = int(13, 97)
    val years = int(3, 12)
    val (text, exact) = when (int(0, if (index < 8) 2 else 4)) {
        0 -> "$n × $k" to n.toDouble() * k
        1 -> "$n ÷ $k" to n.toDouble() / k
        2 -> "$k% of $n" to k * n / 100.0
        3 -> "√$n" to sqrt(n.toDouble())
        else -> "$n growing at ${k / 5}% a year for $years years" to n * (1 + k / 5 / 100.0).pow(years)
    }
    return Card("Within 5%", text, exact.toString(), tolerance = exact * .05, loose = exact * .15)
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
        "estimates" -> List(300) { estimate(it) }
        "sequences" -> seriesCards(20)
        "sequences-hard" -> paper(key, 15, first = 0)
        "counting" -> paper(key, 5, 5, 5)
        "wholenumbers" -> wholeNumbersPaper(stream).map {
            Card(it.kindName, it.prompt, it.answer, it.working, level = it.tier.toString())
        }
        "fairprice" -> fairPricePaper(stream).map {
            Card(it.kindName, it.prompt, it.fair, it.working, it.choices.toList(), level = it.tier.toString())
        }
        "probability" -> paper(key, 10, 10).toMutableList().also { shuffle(it) }
        "options", "orderbook", "stats" -> paper(key, 6, 8, 6)
        "matrix" -> paper(key, 2, 5, 5, 3)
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

internal fun planFor(key: String, count: Int): Plan {
    if (key in formats) return challengePlan(key)
    val seconds = when (key) {
        "eighty", "counting" -> 480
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
