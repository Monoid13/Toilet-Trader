@file:OptIn(ExperimentalJsExport::class)

import kotlin.math.abs
import kotlin.math.pow

// Likelihood List: put five events in order, most likely first. Chances come
// from dice, coins, cards, urns, birthdays, poker hands and random numbers;
// later rounds put them closer together.
@JsExport
class LikelihoodEvent internal constructor(val text: String, val probability: Double, val working: String,
                                           val family: Int)

@JsExport
class LikelihoodRound internal constructor(val tier: Int, val events: Array<LikelihoodEvent>, val ranking: Array<Int>) {
    // How many of the ten pairs `order` (most likely first) puts the right way round.
    fun pairsRight(order: Array<Int>): Int {
        val n = events.size
        if (order.size != n || order.any { it !in 0 until n } || order.toSet().size != n) return 0
        var right = 0
        for (a in 0 until n) for (b in a + 1 until n)
            if (events[order[a]].probability > events[order[b]].probability) right++
        return right
    }
}

internal const val likelihoodFamilies = 14

private fun likelihoodChoose(n: Int, k: Int): Double {
    if (k < 0 || k > n) return 0.0
    var c = 1.0
    for (i in 1..k) c = c * (n - k + i) / i
    return cRound(c)
}

// A chance as a percentage, with three significant figures.
private fun percent(p: Double): String {
    val v = 100.0 * p
    val places = if (v >= 10.0) 1 else if (v >= 1.0) 2 else if (v >= 0.1) 3 else 4
    return cFixed(v, places) + "%"
}

private fun gcdLong(a: Long, b: Long): Long {
    var x = a
    var y = b
    while (y != 0L) {
        val t = x % y
        x = y
        y = t
    }
    return abs(x)
}

private fun exact(text: String, num: Long, den: Long, family: Int, how: String = ""): LikelihoodEvent {
    val p = num.toDouble() / den.toDouble()
    val g = gcdLong(num, den)
    var working = if (how.isEmpty()) "" else "$how = "
    working += "$num/$den"
    if (g > 1) working += " = ${num / g}/${den / g}"
    working += " ≈ " + percent(p)
    return LikelihoodEvent(text, p, working, family)
}

private fun approx(text: String, p: Double, family: Int, how: String) =
    LikelihoodEvent(text, p, "$how ≈ " + percent(p), family)

private fun twoDiceWays(total: Int) = if (total < 2 || total > 12) 0 else 6 - abs(total - 7)

private fun threeDiceWays(total: Int): Int {
    var ways = 0
    for (a in 1..6) for (b in 1..6) for (c in 1..6) if (a + b + c == total) ways++
    return ways
}

private fun powText(base: String, n: Int) = "($base)" + superscript(n)

internal fun Draws.likelihoodEvent(family: Int): LikelihoodEvent = when (family) {
    0 -> {
        val k = int(2, 12)
        exact("Two dice total exactly $k", twoDiceWays(k).toLong(), 36, family, "${twoDiceWays(k)} of 36 rolls")
    }
    1 -> {
        val k = int(5, 12)
        var ways = 0
        for (t in k..12) ways += twoDiceWays(t)
        exact("Two dice total $k or more", ways.toLong(), 36, family, "$ways of 36 rolls")
    }
    2 -> {
        val n = int(1, 8)
        if (n == 1) exact("A die shows a six", 1, 6, family)
        else approx("At least one six in $n rolls of a die", 1.0 - (5.0 / 6.0).pow(n), family,
            "1 − " + powText("5/6", n))
    }
    3 -> {
        val n = int(2, 10)
        val k = int(0, n)
        val ways = likelihoodChoose(n, k).toLong()
        exact("Exactly $k" + (if (k == 1) " head in " else " heads in ") + "$n coin flips", ways, 1L shl n, family,
            "C($n, $k) / 2" + superscript(n))
    }
    4 -> {
        val n = int(3, 10)
        val k = int(1, n)
        var ways = 0L
        for (j in k..n) ways += likelihoodChoose(n, j).toLong()
        exact("At least $k" + (if (k == 1) " head in " else " heads in ") + "$n coin flips", ways, 1L shl n, family,
            "$ways of the 2" + superscript(n) + " sequences")
    }
    5 -> {
        val cards = listOf(
            "A card drawn from a deck is an ace" to 4,
            "A card drawn from a deck is a heart" to 13,
            "A card drawn from a deck is a face card (J, Q, K)" to 12,
            "A card drawn from a deck is red" to 26,
            "A card drawn from a deck is a red king" to 2,
            "A card drawn from a deck is the ace of spades" to 1,
            "A card drawn from a deck is a heart or a face card" to 22,
            "A card drawn from a deck is a 2, 3, 4 or 5" to 16,
            "A card drawn from a deck is not a heart" to 39)
        val (text, count) = cards[int(0, 8)]
        exact(text, count.toLong(), 52, family, "$count of 52 cards")
    }
    6 -> {
        val pairs = listOf(
            Triple("Two cards drawn from a deck are both aces", 12L, "4/52 × 3/51"),
            Triple("Two cards drawn from a deck are the same suit", 12L * 52, "12/51 for the second card"),
            Triple("Two cards drawn from a deck are a pair (same rank)", 3L * 52, "3/51 for the second card"),
            Triple("Two cards drawn from a deck are both red", 26L * 25, "26/52 × 25/51"),
            Triple("Two cards drawn from a deck include at least one ace", 52L * 51 - 48 * 47, "1 − 48/52 × 47/51"),
            Triple("Two cards drawn from a deck are one red, one black", 2L * 26 * 26, "2 × 26/52 × 26/51"),
            Triple("Two cards drawn from a deck are both face cards", 12L * 11, "12/52 × 11/51"))
        val (text, num, how) = pairs[int(0, 6)]
        exact(text, num, 52L * 51, family, how)
    }
    7 -> {
        val r = int(2, 7)
        val b = int(2, 7)
        val n = r + b
        val urn = "An urn has $r red and $b blue balls: two drawn are "
        if (chance(0.5)) exact(urn + "both red", r.toLong() * (r - 1), n.toLong() * (n - 1), family,
            "$r/$n × ${r - 1}/${n - 1}")
        else exact(urn + "one of each colour", 2L * r * b, n.toLong() * (n - 1), family,
            "2 × $r/$n × $b/${n - 1}")
    }
    8 -> when (int(0, 3)) {
        0 -> exact("Three dice all show different numbers", 120, 216, family, "6 × 5 × 4 of 216")
        1 -> exact("Three dice all show the same number", 6, 216, family, "6 of 216 rolls")
        2 -> exact("At least one six in a roll of three dice", 91, 216, family, "216 − 125 of 216 rolls")
        else -> {
            val k = int(4, 17)
            exact("Three dice total exactly $k", threeDiceWays(k).toLong(), 216, family, "${threeDiceWays(k)} of 216 rolls")
        }
    }
    9 -> {
        val n = 5 * int(1, 12)
        var none = 1.0
        for (i in 0 until n) none *= (365.0 - i) / 365.0
        approx("Two of $n people share a birthday", 1.0 - none, family,
            "1 − (365 × 364 × … × ${366 - n}) / 365" + superscript(n))
    }
    10 -> {
        val hands = listOf("exactly one pair" to 1098240L, "two pair" to 123552L, "three of a kind" to 54912L,
            "a straight (not a flush)" to 10200L, "a flush (not a straight)" to 5108L, "a full house" to 3744L,
            "four of a kind" to 624L)
        val (name, count) = hands[int(0, 6)]
        exact("A five-card poker hand is $name", count, 2598960, family, "$count of C(52, 5) hands")
    }
    11 -> {
        val numbers = listOf("is prime" to 25, "is a perfect square" to 10, "is divisible by 3 or 5" to 47,
            "is divisible by 7" to 14, "has a 7 among its digits" to 19, "is a multiple of 4" to 25,
            "is a perfect cube" to 4)
        val (text, count) = numbers[int(0, 6)]
        exact("A random whole number from 1 to 100 $text", count.toLong(), 100, family, "$count of 100")
    }
    12 -> if (chance(0.5)) {
        val k = int(1, 7)
        exact("The first head comes on flip $k exactly", 1, 1L shl k, family, "(1/2)" + superscript(k))
    } else {
        val k = int(2, 12)
        approx("No six in the first $k rolls of a die", (5.0 / 6.0).pow(k), family, powText("5/6", k))
    }
    else -> {
        val n = int(2, 9)
        exact("$n coin flips all land the same way", 2, 1L shl n, family, "2 of the 2" + superscript(n) + " sequences")
    }
}

internal fun likelihoodMinRatio(tier: Int) = if (tier <= 1) 1.6 else if (tier == 2) 1.3 else 1.15

// Five events whose chances differ by a factor of the tier's ratio and by
// 0.3 points or more; different texts and at most two of a family.
internal fun Draws.likelihoodRound(tier: Int): LikelihoodRound {
    val ratio = likelihoodMinRatio(tier)
    while (true) {
        val chosen = mutableListOf<LikelihoodEvent>()
        val texts = mutableSetOf<String>()
        val familyCount = IntArray(likelihoodFamilies)
        var attempt = 0
        while (attempt < 400 && chosen.size < 5) {
            attempt++
            val family = int(0, likelihoodFamilies - 1)
            if (familyCount[family] >= 2) continue
            val e = likelihoodEvent(family)
            if (e.probability <= 0.0 || e.probability >= 1.0 || e.text in texts) continue
            if (chosen.any {
                    val hi = maxOf(e.probability, it.probability)
                    val lo = minOf(e.probability, it.probability)
                    hi / lo < ratio || hi - lo < 0.003
                }) continue
            texts.add(e.text)
            familyCount[family]++
            chosen.add(e)
        }
        if (chosen.size < 5) continue
        shuffle(chosen)
        val ranking = (0 until 5).sortedByDescending { chosen[it].probability }
        return LikelihoodRound(tier, chosen.toTypedArray(), ranking.toTypedArray())
    }
}

@JsExport
fun likelihoodGame(stream: PracticeRandom): Array<LikelihoodRound> {
    val rng = Draws(stream)
    return arrayOf(1, 1, 1, 2, 2, 2, 3, 3).map { rng.likelihoodRound(it) }.toTypedArray()
}
