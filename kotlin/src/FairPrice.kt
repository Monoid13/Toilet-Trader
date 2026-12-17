@file:OptIn(ExperimentalJsExport::class)

import kotlin.math.abs

// Fair Price: 20 bets in 10 minutes. Each describes a game on dice, cards,
// coins or a bag of balls; pick its fair price (the expected payoff) from five.
@JsExport
class FairBet internal constructor(
    val tier: Int, val kind: Int, val params: Array<Int>, val prompt: String, internal val fairValue: Rational,
    internal val prices: List<Rational>, val correct: Int, val mistakes: Array<String>, val working: String
) {
    val kindName get() = fairKindName(kind)
    val fair get() = formatFairPrice(fairValue)
    val choices get() = prices.map { formatFairPrice(it) }.toTypedArray()
}

internal const val fairKinds = 22

@JsExport
fun fairPriceSeconds() = 600

private class Built(val params: List<Int>, val prompt: String, val fair: Rational,
                    val mistakes: MutableList<Pair<Rational, String>>, val working: String)

private fun r(n: Int, d: Int = 1) = Rational(n, d)
private fun r(n: Long, d: Long = 1) = Rational(n, d)
private fun frac(n: Long, d: Long) = "$n/$d"
private fun frac(n: Int, d: Int) = "$n/$d"
private fun absR(x: Rational) = if (x < r(0)) -x else x

private fun Draws.pickInt(vararg items: Int) = items[int(0, items.size - 1)]

private fun binom(n: Int, k: Int): Long {
    var c = 1L
    for (i in 1..k) c = c * (n - k + i) / i
    return c
}

private fun ipow(b: Long, e: Int): Long {
    var x = 1L
    repeat(e) { x *= b }
    return x
}

private fun ways2(t: Int) = if (t < 2 || t > 12) 0 else 6 - abs(t - 7)
private fun ways3(t: Int): Int {
    var w = 0
    for (f in 1..6) w += ways2(t - f)
    return w
}

private val suitNames = listOf("heart", "diamond", "club", "spade")
private fun groupSize(g: Int, both: Boolean) = if (both) listOf(12, 4, 13, 16)[g] else listOf(12, 4, 16, 20)[g]
private fun sided(s: Int) = (if (s == 8 || s == 11 || s == 18) "an " else "a ") + "$s-sided"
private fun mul(m: Int, what: String) = "$$m × $what"

private fun Draws.diceThreshold(): Built {
    val k = int(4, 11)
    val p = pickInt(12, 18, 24, 30, 36, 48, 72)
    var count = 0
    for (t in k..12) count += ways2(t)
    val strict = count - ways2(k)
    return Built(listOf(p, k), "Pays $$p if two dice total $k or more.", r(p * count, 36), mutableListOf(
        r(p * (36 - count), 36) to "the chance of missing",
        r(p * strict, 36) to "counted totals above $k only",
        r(p * (13 - k), 11) to "treated all 11 totals as equally likely",
        r(p * (count + ways2(k - 1)), 36) to "off by one: counted ${k - 1} too"),
        "$count of the 36 rolls total $k or more: $$p × " + frac(count, 36))
}

private fun Draws.cardPair(): Built {
    val rel = int(0, 2)
    val same = if (rel == 0) 25 else if (rel == 1) 12 else 3
    val p = when (rel) {
        0 -> pickInt(10, 20, 30, 50)
        1 -> pickInt(20, 30, 40, 50, 60)
        else -> pickInt(51, 68, 85, 100, 102)
    }
    val what = listOf("colour", "suit", "rank")[rel]
    val replaced = if (rel == 0) r(p, 2) else if (rel == 1) r(p, 4) else r(p, 13)
    return Built(listOf(p, rel), "Pays $$p if the top two cards of a shuffled deck are the same $what.", r(p * same, 51),
        mutableListOf(replaced to "with replacement: the first card is not out of the deck",
            r(p * (51 - same), 51) to "the chance they differ",
            r(p * (same + 1), 51) to "off by one: counted the first card again",
            r(p * same, 52) to "divided by 52, not 51"),
        "Whatever the first card, $same of the other 51 match its $what: $$p × " + frac(same, 51))
}

private fun Draws.coinsExactly(): Built {
    val n = int(3, 6)
    val k = int(1, n - 1)
    val all = ipow(2, n)
    val p = all.toInt() * pickInt(1, 2, 3, 5)
    val c = binom(n, k)
    var atLeast = 0L
    for (j in k..n) atLeast += binom(n, j)
    return Built(listOf(p, n, k), "Pays $$p if $n coins show exactly $k" + (if (k == 1) " head." else " heads."),
        r(p * c, all), mutableListOf(r(p * atLeast, all) to "priced at least $k heads",
            r(p, n + 1) to "treated 0 to $n heads as equally likely",
            r(p * (all - c), all) to "the chance of anything else",
            r(p.toLong(), all) to "counted one order only"),
        "C($n, $k) = $c of the $all sequences: $$p × " + frac(c, all))
}

private fun Draws.cardUnion(): Built {
    val g = int(0, 3)
    val suit = int(0, 3)
    val names = listOf("a face card", "an ace", "an ace or face card", "an even number card")
    val rr = groupSize(g, false)
    val both = rr / 4
    val count = rr + 13 - both
    val p = pickInt(13, 20, 26, 40, 52)
    return Built(listOf(p, g, suit), "Pays $$p if a card drawn from a deck is ${names[g]}, or a ${suitNames[suit]}.",
        r(p * count, 52), mutableListOf(r(p * (rr + 13), 52) to "counted the $both cards in both twice",
            r(p * (52 - count), 52) to "the chance of neither",
            r(p * rr, 52) to "forgot the ${suitNames[suit]}s",
            r(p * both, 52) to "needed both at once"),
        "$rr + 13 − $both (in both) = $count cards: $$p × " + frac(count, 52))
}

private fun Draws.anyFace(): Built {
    val n = int(2, 4)
    val v = int(1, 6)
    val all = ipow(6, n)
    val none = ipow(5, n)
    val p = pickInt(12, 18, 24, 30, 36)
    return Built(listOf(p, n, v), "Pays $$p if at least one of $n dice shows a $v.", r(p * (all - none), all),
        mutableListOf(r(p * n, 6) to "added the chances: $n × 1/6",
            r(p * none, all) to "the chance of no $v",
            r(p * n * ipow(5, n - 1), all) to "priced exactly one $v",
            r(p.toLong(), ipow(6, n)) to "needed every die to show it"),
        "1 − (5/6)" + (if (n == 2) "²" else if (n == 3) "³" else "⁴") + " = " + frac(all - none, all) + ": $$p × " +
            frac(all - none, all))
}

private fun Draws.threeDiceTotal(): Built {
    val k = int(5, 16)
    val w = ways3(k)
    val p = pickInt(54, 72, 108, 144, 216)
    return Built(listOf(p, k), "Pays $$p if three dice total exactly $k.", r(p * w, 216), mutableListOf(
        r(p, 16) to "treated the 16 totals as equally likely",
        r(p * ways3(k + if (k <= 10) 1 else -1), 216) to "counted the ways for the total next to it",
        r(p * ways2(minOf(12, maxOf(2, k - 3))), 36) to "two dice and the third as 3.5",
        r(p * w, 216) * r(3, 2) to "counted some orders twice"),
        "$w of the 216 rolls total $k: $$p × " + frac(w, 216))
}

private fun Draws.bothFromGroup(): Built {
    val g = int(0, 3)
    val names = listOf("face cards", "aces", "hearts", "aces or face cards (any mix)")
    val s = groupSize(g, true)
    val p = if (g == 1) pickInt(442, 663, 884) else pickInt(26, 51, 52, 100, 102)
    return Built(listOf(p, g), "Pays $$p if the top two cards of a shuffled deck are both ${names[g]}.",
        r(p * s * (s - 1), 52 * 51), mutableListOf(
            r(p * s * s, 52 * 52) to "with replacement: (" + frac(s, 52) + ")²",
            r(p * (52 * 51 - (52 - s) * (51 - s)), 52 * 51) to "priced at least one",
            r(p * s, 52) to "priced only the first card",
            r(p * s * (s - 1), 52 * 51 * 2) to "halved it for the order"),
        "(" + frac(s, 52) + ") × (" + frac(s - 1, 51) + ") = " + frac(s * (s - 1), 52 * 51) + ": $$p × that")
}

private fun Draws.diceProduct(): Built {
    val k = int(6, 24)
    val p = pickInt(12, 18, 24, 36, 72)
    var count = 0
    var strict = 0
    for (x in 1..6) for (y in 1..6) {
        if (x * y >= k) count++
        if (x * y > k) strict++
    }
    return Built(listOf(p, k), "Pays $$p if the product of two dice is $k or more.", r(p * count, 36), mutableListOf(
        r(p * (36 - count), 36) to "the chance of missing",
        r(p * strict, 36) to "counted products above $k only",
        r(p * (count + 2), 36) to "off by one pair, counted both ways",
        r(p * count, 21) to "counted unordered pairs: out of 21"),
        "$count of the 36 rolls have a product of $k or more: $$p × " + frac(count, 36))
}

private fun Draws.diceDifference(): Built {
    val s = pickInt(4, 6, 6, 8)
    val m = int(2, 6)
    val e = r(s * s - 1, 3 * s)
    return Built(listOf(m, s), "Two $s-sided dice: pays " + mul(m, "the difference between them") + ".", r(m) * e,
        mutableListOf(r(m * (s - 1), 2) to "averaged 0 to ${s - 1} as if equally likely",
            r(m) * e * r(s, s - 1) to "left out the doubles",
            r(m) * r(s + 1, 2) to "priced one die instead",
            r(m) * e / r(2) to "halved it for the order"),
        "E|difference| = ($s² − 1) / (3 × $s) = $e: " + mul(m, e.toString()))
}

private fun Draws.diceMinMax(): Built {
    val s = pickInt(4, 6, 8, 10)
    val which = int(0, 1)
    val m = int(1, 5)
    var sumMax = 0
    for (k in 1..s) sumMax += k * (2 * k - 1)
    val eMax = r(sumMax, s * s)
    val eMin = r(s + 1) - eMax
    val e = if (which == 0) eMin else eMax
    val pairs = s * (s - 1) / 2
    var sumDistinct = 0
    for (x in 1..s) for (y in x + 1..s) sumDistinct += if (which == 0) x else y
    val side = if (which == 0) "smaller" else "larger"
    return Built(listOf(m, s, which), "Two $s-sided dice: pays " + mul(m, "the $side") + ".", r(m) * e, mutableListOf(
        r(m) * r(s + 1, 2) to "used the mean of one die",
        r(m) * (if (which == 0) eMax else eMin) to "priced the " + (if (which == 0) "larger" else "smaller"),
        r(m * sumDistinct, pairs) to "left out the doubles",
        r(m) * r(if (which == 0) s + 1 else 2 * (s + 1), 3) to "used the rule for a continuous spread"),
        "E[$side] = sum over k of P($side ≥ k) = $e: " + mul(m, e.toString()))
}

private fun Draws.distinctFaces(): Built {
    val n = int(2, 4)
    val m = pickInt(2, 3, 5, 6, 10)
    val all = ipow(6, n)
    val e = r(6) * r(all - ipow(5, n), all)
    val sups = listOf("²", "³", "⁴")
    return Built(listOf(m, n), "Roll $n dice: pays $$m for each different number showing.", r(m) * e, mutableListOf(
        r(m * n) to "assumed every die differs",
        r(m) * r(6) * r(all - 1, all) to "used 1 − (1/6)ⁿ",
        r(m) * (r(n) - r(n * (n - 1), 12)) to "took off pairs at 1/6 each, once",
        r(m) * r(7, 2) to "paid the average face"),
        "Each of the 6 numbers shows with chance 1 − (5/6)" + sups[n - 2] + ", so E = 6 × that = $e: " + mul(m, e.toString()))
}

private fun Draws.diceCall(): Built {
    val k = int(3, 10)
    val m = int(2, 6)
    var num = 0
    var above = 0
    for (t in k + 1..12) {
        num += (t - k) * ways2(t)
        above += ways2(t)
    }
    return Built(listOf(m, k), "Two dice: pays $$m for each point the total is above $k, else nothing.", r(m * num, 36),
        mutableListOf(r(m * (7 - k)) to "forgot the floor: E[total] − $k",
            r(m * above, 36) to "paid $$m a win, not a point",
            r(m * num, 36) + r(m * ways2(k), 36) to "counted the total of $k as a point",
            r(m * num, 11) to "treated the 11 totals as equally likely"),
        "Sum (total − $k) × ways over totals above $k = $num, out of 36: " + mul(m, frac(num, 36)))
}

private fun Draws.diePut(): Built {
    val s = pickInt(6, 8, 10, 12)
    val k = int(3, s)
    val m = int(2, 6)
    return Built(listOf(m, k, s), "One $s-sided die: pays $$m for each point the roll is below $k, else nothing.",
        r(m * k * (k - 1), 2 * s), mutableListOf(
            r(m) * (r(k) - r(s + 1, 2)) to "forgot the floor: $k − E[roll]",
            r(m * k * (k + 1), 2 * s) to "off by one: counted the roll of $k",
            r(m * (k - 1), s) to "paid $$m a win, not a point",
            r(m * k * (k - 1), 2 * (if (k - 1 > 0) k - 1 else 1)) to "averaged over the winning rolls only"),
        "Rolls 1 to ${k - 1} pay ${k - 1} down to 1 points, ${k * (k - 1) / 2} in all, over $s faces: " +
            mul(m, frac(k * (k - 1) / 2, s)))
}

private fun Draws.twoSided(): Built {
    val winSize = listOf(26, 13, 6)
    val loseSize = listOf(13, 2, 13, 26)
    val winName = listOf("red", "a heart", "a red face card")
    val loseName = listOf("a club", "a black ace", "a spade", "black")
    var a: Int
    var b: Int
    var w: Int
    var l: Int
    var e: Rational
    do {
        w = int(0, 2)
        l = int(0, 3)
        a = pickInt(4, 6, 8, 10, 12, 20, 26)
        b = pickInt(2, 3, 4, 5, 6, 8, 10, 13)
        e = r(a * winSize[w] - b * loseSize[l], 52)
    } while (absR(e) < r(1, 2))
    return Built(listOf(a, b, w, l), "Draw a card: win $$a if it is ${winName[w]}, lose $$b if it is ${loseName[l]}.", e,
        mutableListOf(r(a * winSize[w], 52) to "forgot the loss",
            r(a - b, 2) to "treated each side as a coin flip",
            -e to "got the sign the wrong way round",
            r(a * winSize[w] + b * loseSize[l], 52) to "added the loss"),
        "(${winSize[w]} × $$a − ${loseSize[l]} × $$b) / 52; a negative price means you should be paid to take it")
}

private fun Draws.urnPair(): Built {
    val n = int(4, 9)
    val which = int(0, 1)
    val m = int(1, 5)
    val e = if (which == 0) r(2 * (n + 1), 3) else r(n + 1, 3)
    var sumMax = 0
    for (k in 1..n) sumMax += k * (2 * k - 1)
    val withMax = r(sumMax, n * n)
    val with = if (which == 0) withMax else r(n + 1) - withMax
    val side = if (which == 0) "larger" else "smaller"
    return Built(listOf(m, n, which),
        "Balls numbered 1 to $n in a bag; draw two without replacement. Pays " + mul(m, "the $side") + ".", r(m) * e,
        mutableListOf(r(m) * with to "drew with replacement",
            r(m) * r(n + 1, 2) to "used the mean of one ball",
            r(m) * (if (which == 0) r(n + 1, 3) else r(2 * (n + 1), 3)) to "priced the " + (if (which == 0) "smaller" else "larger"),
            r(m) * (if (which == 0) r(n) else r(1)) * r(5, 6) to "anchored on the extreme ball"),
        "Without replacement E[$side] = " + (if (which == 0) "2" else "") + "($n + 1)/3 = $e: " + mul(m, e.toString()))
}

private fun Draws.cardPoints(): Built {
    val ace = pickInt(1, 11)
    val face = pickInt(0, 10)
    val m = pickInt(1, 2, 3, 5)
    val e = r(ace + 54 + 3 * face, 13)
    return Built(listOf(m, ace, face), "Draw a card: pays $$m a point. Ace $ace, J, Q, K $face each, others their number.",
        r(m) * e, mutableListOf(r(m * 7) to "averaged 1 to 13",
            r(m) * r(ace + 54, 10) to "averaged only the ten number ranks",
            r(m) * r((if (ace == 1) 11 else 1) + 54 + 3 * face, 13) to "gave the ace the other value",
            r(m) * r(ace + 54 + 3 * (10 - face), 13) to "gave J, Q, K the other value"),
        "Per suit: $ace + (2 + … + 10 = 54) + 3 × $face = ${ace + 54 + 3 * face} over 13 cards: " + mul(m, e.toString()))
}

private fun Draws.callAfterReveal(): Built {
    val v = int(1, 6)
    val x = int(1, 5)
    val k = v + x
    val m = int(2, 6)
    var num = 0
    for (d in x + 1..6) num += d - x
    var uncond = 0
    for (t in k + 1..12) uncond += (t - k) * ways2(t)
    return Built(listOf(m, k, v), "Two dice; the first shows $v. Pays $$m for each point the total is above $k.",
        r(m * num, 6), mutableListOf(r(m * uncond, 36) to "ignored the first die",
            r(m) * (r(v) + r(7, 2) - r(k)) to "forgot the floor: $v + 3.5 − $k",
            r(m * (6 - x), 6) to "paid $$m a win, not a point",
            r(m * (num + (6 - x)), 6) to "off by one in each point"),
        "The second die must beat $x: it pays $num points in all over 6 faces: " + mul(m, frac(num, 6)))
}

private fun Draws.keepOrTake(): Built {
    val s = pickInt(6, 6, 8)
    val m = int(2, 5)
    val first = int(2, s - 2)
    val c = m * first + int(1, m - 1)
    var num = 0
    var keep = 0
    for (f in 1..s) {
        num += maxOf(m * f, c)
        keep += f
    }
    val die = r(m * keep, s)
    return Built(listOf(m, c, s), "Roll " + sided(s) + " die, then take $$m × the roll or a fixed $$c instead.",
        r(num, s), mutableListOf((if (die < r(c)) r(c) else die) to "chose before seeing the roll",
            die to "always kept the roll",
            r(c) to "always took the fixed amount",
            r(num + c, s + 1) to "averaged over one outcome too many"),
        "Take the $$c when $m × the roll is less; average the better of the two over the $s faces: " +
            formatFairPrice(r(num, s)))
}

private fun Draws.untilAce(): Built {
    val aces = int(1, 3)
    val n = int(aces + 4, 12)
    val m = int(1, 5)
    return Built(listOf(m, n, aces), "$n cards, $aces" + (if (aces == 1) " of them an ace" else " of them aces") +
        ", are shuffled. Turn them over until the first ace: $$m a card, the ace included.", r(m * (n + 1), aces + 1),
        mutableListOf(r(m * n, aces) to "with replacement: $n/$aces cards",
            r(m * (n - aces), aces + 1) to "left out the ace",
            r(m * (n + 1), aces) to "divided by $aces, not ${aces + 1}",
            r(m * (n + 1), 2) to "the middle of the deck"),
        (if (aces == 1) "The ace splits the other " else "The $aces aces split the other ") + "${n - aces} cards into " +
            "${aces + 1} equal gaps on average: ($n + 1)/($aces + 1) cards = " + r(n + 1, aces + 1) + ", × $$m")
}

private fun Draws.untilHigh(): Built {
    val s = pickInt(6, 6, 8)
    val t = int(s - 3, s)
    val m = int(1, 4)
    val good = s + 1 - t
    val rolls = r(s, good)
    val e = rolls * r(s + 1, 2)
    return Built(listOf(m, t, s), "Roll " + sided(s) + " die until it shows $t or more. Pays $$m a point for all the rolls added up.",
        r(m) * e, mutableListOf(r(m) * rolls to "paid the number of rolls",
            r(m) * r(t + s, 2) to "paid only the last roll",
            r(m) * (e - r(t + s, 2)) to "left out the last roll",
            r(m) * (r(s, good) - r(1)) * r(t, 2) + r(m) * r(t + s, 2) to "averaged the misses wrongly"),
        "E[rolls] = $s/$good = $rolls, each " + r(s + 1, 2) + " on average: E = $e, × $$m")
}

private fun Draws.rerollFee(): Built {
    val s = pickInt(6, 8, 10)
    val m = int(2, 5)
    val c = int(1, (m * (s - 1) - 1) / 2)
    val reroll = r(m * (s + 1), 2) - r(c)
    var sum = r(0)
    var free = r(0)
    for (f in 1..s) {
        val keep = r(m * f)
        sum += if (keep < reroll) reroll else keep
        free += if (keep < r(m * (s + 1), 2)) r(m * (s + 1), 2) else keep
    }
    return Built(listOf(m, c, s), "Roll " + sided(s) + " die for $$m × the roll. You may pay $$c once to reroll, and keep the new roll.",
        sum / r(s), mutableListOf(r(m * (s + 1), 2) to "never rerolled",
            free / r(s) to "forgot the fee",
            reroll to "always rerolled",
            sum / r(s) - r(c) to "charged the fee every time"),
        "A reroll is worth " + formatFairPrice(reroll) + "; keep rolls worth more, reroll the rest: E = " +
            formatFairPrice(sum / r(s)))
}

private fun Draws.atLeastOneGiven(): Built {
    val v = int(1, 6)
    val m = int(1, 5)
    return Built(listOf(m, v), "Two dice are rolled and you learn at least one shows a $v. Pays " + mul(m, "the total") + ".",
        r(m * (10 * v + 42), 11), mutableListOf(r(m * 7) to "ignored what you learnt",
            r(m) * (r(v) + r(7, 2)) to "treated it as the first die showing $v",
            r(m * (12 * v + 42), 12) to "counted the double ${v}s twice",
            r(m * 2 * v) to "assumed both show it"),
        "11 of the 36 rolls have a $v; their totals add to ${10 * v + 42}: " + mul(m, frac(10 * v + 42, 11)))
}

private fun Draws.build(kind: Int): Built = when (kind) {
    0 -> diceThreshold()
    1 -> cardPair()
    2 -> coinsExactly()
    3 -> cardUnion()
    4 -> anyFace()
    5 -> threeDiceTotal()
    6 -> bothFromGroup()
    7 -> diceProduct()
    8 -> diceDifference()
    9 -> diceMinMax()
    10 -> distinctFaces()
    11 -> diceCall()
    12 -> diePut()
    13 -> twoSided()
    14 -> urnPair()
    15 -> cardPoints()
    16 -> callAfterReveal()
    17 -> keepOrTake()
    18 -> untilAce()
    19 -> untilHigh()
    20 -> rerollFee()
    else -> atLeastOneGiven()
}

// At least $0.25 and 8% of the larger apart, so the closest is never in doubt.
private fun farApart(x: Rational, y: Rational): Boolean {
    val d = absR(x - y)
    val big = if (absR(x) < absR(y)) absR(y) else absR(x)
    return d >= r(1, 4) && d * r(100) >= big * r(8)
}

private fun toCents(x: Rational) = Rational(cLround(x.toDouble() * 100.0), 100)

internal fun fairKindTier(kind: Int) = if (kind < 8) 1 else if (kind < 16) 2 else 3

@JsExport
fun fairKindName(kind: Int) = listOf("Dice total", "Two cards", "Coins", "Card or suit", "Any die",
    "Three dice", "Both cards", "Dice product", "Dice difference", "Smaller or larger",
    "Different faces", "Call on dice", "Put on a die", "Win or lose", "Balls in a bag",
    "Card points", "After a reveal", "Keep or take", "Until an ace", "Roll until high",
    "Pay to reroll", "Given a face").getOrElse(kind) { "" }

internal fun Draws.fairBet(kind: Int): FairBet {
    repeat(200) {
        val built = build(kind)
        val picked = mutableListOf(built.fair to "")
        fun tryAdd(value: Rational, label: String) {
            if (picked.size >= 5 || picked.any { !farApart(it.first, value) }) return
            picked.add(value to label)
        }
        shuffle(built.mistakes)
        for ((value, label) in built.mistakes) tryAdd(value, label)
        val f = built.fair
        for (s in listOf(r(5, 4), r(4, 5), r(3, 2), r(2, 3), r(7, 4), r(1, 2), r(2), r(1, 3)))
            tryAdd(toCents(f * s), "a misjudged size")
        for (d in listOf(1, -1, 2, -2, 3, -3)) tryAdd(toCents(f + r(d)), "a misjudged size")
        if (picked.size < 5) return@repeat
        shuffle(picked)
        var correct = 0
        picked.forEachIndexed { i, p -> if (p.second.isEmpty() && p.first == built.fair) correct = i }
        return FairBet(fairKindTier(kind), kind, built.params.toTypedArray(), built.prompt, built.fair,
            picked.map { it.first }, correct, picked.map { it.second }.toTypedArray(), built.working)
    }
    error("Fair Price: could not build the choices")
}

// Seven bets of tier 1, seven of tier 2 and six of tier 3, each kind at most once.
@JsExport
fun fairPricePaper(stream: PracticeRandom): Array<FairBet> {
    val rng = Draws(stream)
    val paper = mutableListOf<FairBet>()
    val perTier = listOf(7, 7, 6)
    for (tier in 1..3) {
        val kinds = (0 until fairKinds).filter { fairKindTier(it) == tier }.toMutableList()
        rng.shuffle(kinds)
        for (i in 0 until minOf(perTier[tier - 1], kinds.size)) paper.add(rng.fairBet(kinds[i]))
    }
    return paper.toTypedArray()
}

// "$4.17", "−$1.50", to the cent.
internal fun formatFairPrice(x: Rational): String {
    val negative = x < r(0)
    val cents = cLround(absR(x).toDouble() * 100.0)
    return (if (negative && cents > 0) "−" else "") + "$" + (cents / 100) + "." + (cents % 100).toString().padStart(2, '0')
}
