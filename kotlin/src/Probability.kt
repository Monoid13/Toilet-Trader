@file:OptIn(ExperimentalJsExport::class)

import kotlin.math.abs
import kotlin.math.exp
import kotlin.math.ln
import kotlin.math.pow
import kotlin.math.sqrt

// Probability & EV: half need an exact answer, half a good estimate.
@JsExport
class ProbabilityQuestion internal constructor(
    val text: String, val answer: Double, val percent: Boolean, val tight: Double, val loose: Double,
    val explanation: String, val topic: String, val estimate: Boolean, val kind: Int = 0
) {
    internal fun withKind(k: Int) = ProbabilityQuestion(text, answer, percent, tight, loose, explanation, topic, estimate, k)
    // 0 exact, 1 close, 2 wrong.
    fun grade(attempt: Double): Int {
        val err = abs(attempt - answer)
        return if (err <= tight + 1e-9) 0 else if (err <= loose + 1e-9) 1 else 2
    }
}

// erf by its everywhere-positive series, then the upper tail; accurate to
// about 1e-15 for the moderate z used here.
internal fun normalUpperTail(z: Double): Double {
    val x = z / sqrt(2.0)
    if (x > 5) return 0.0
    if (x < -5) return 1.0
    val ax = abs(x)
    var term = ax
    var sum = ax
    var n = 0
    while (term > 1e-17 * sum) {
        n++
        term *= 2 * ax * ax / (2 * n + 1)
        sum += term
    }
    val erf = 2 / sqrt(kotlin.math.PI) * exp(-ax * ax) * sum
    return 0.5 * (1 - if (x < 0) -erf else erf)
}

internal fun probabilityChoose(n: Int, k: Int): Double {
    if (k < 0 || k > n) return 0.0
    var r = 1.0
    for (i in 1..k) r = r * (n - k + i) / i
    return r
}

internal fun rerollValue(sides: Int, rerolls: Int): Double {
    var value = (sides + 1) / 2.0
    repeat(rerolls) {
        var next = 0.0
        for (f in 1..sides) next += maxOf(f.toDouble(), value)
        value = next / sides
    }
    return value
}

// "%.*f" with trailing zeros dropped.
internal fun trimmed(v: Double, decimals: Int = 2): String {
    val s = cFixed(v, decimals)
    return if ('.' in s) s.trimEnd('0').removeSuffix(".") else s
}

private fun pct(p: Double) = trimmed(p * 100.0, 1) + "%"
private const val minus = "−"

private fun percentQuestion(text: String, p: Double, explanation: String, topic: String, tight: Double, loose: Double,
                            estimate: Boolean) =
    ProbabilityQuestion(text, p * 100.0, true, tight, loose, explanation, topic, estimate)

private fun exactPercent(text: String, p: Double, explanation: String, topic: String) =
    percentQuestion(text, p, explanation, "Exact · $topic", 0.1, 1.0, false)

private fun exactValue(text: String, v: Double, explanation: String, topic: String) =
    ProbabilityQuestion(text, v, false, maxOf(0.01, abs(v) * 0.002), maxOf(0.05, abs(v) * 0.03), explanation,
        "Exact · $topic", false)

private fun estimatePercent(text: String, p: Double, explanation: String, topic: String): ProbabilityQuestion {
    val answer = p * 100.0
    return percentQuestion(text, p, explanation, "Estimate · $topic", maxOf(5.0, 0.20 * answer), maxOf(10.0, 0.40 * answer), true)
}

private fun estimateValue(text: String, v: Double, explanation: String, topic: String) =
    ProbabilityQuestion(text, v, false, maxOf(0.05, abs(v) * 0.10), maxOf(0.15, abs(v) * 0.25), explanation,
        "Estimate · $topic", true)

private fun threeDice(k: Int): Int {
    var ways = 0
    for (a in 1..6) for (b in 1..6) for (c in 1..6) if (a + b + c == k) ways++
    return ways
}

private fun frac(num: Long, den: Long) = "$num/$den"
private fun frac(num: Int, den: Int) = "$num/$den"
private fun choose(n: Int, k: Int) = probabilityChoose(n, k)

private fun Draws.exactQuestion(kind: Int): ProbabilityQuestion = when (kind) {
    0 -> if (chance(0.4)) {
        val k = int(8, 11)
        var ways = 0
        for (t in k..12) ways += 6 - abs(t - 7)
        exactPercent("Roll two fair dice. Chance the total is $k or more?", ways / 36.0,
            "Add the ways for each total from $k to 12: $ways/36 = " + pct(ways / 36.0), "Dice")
    } else {
        val k = int(3, 11)
        val ways = 6 - abs(k - 7)
        exactPercent("Roll two fair dice. Chance the total is exactly $k?", ways / 36.0,
            "$ways of the 36 outcomes give $k: $ways/36 = " + pct(ways / 36.0), "Dice")
    }
    1 -> {
        val pat = pick(listOf("HH", "HT", "HHH", "HTH", "HHT", "THH", "HTT"))
        val e = expectedTossesForPattern(pat)
        exactValue("Expected number of fair coin tosses until $pat first appears?", e,
            "Add 2^k for every k where the first k letters equal the last k: " + trimmed(e, 0), "Coins")
    }
    2 -> {
        val sides = pick(listOf(4, 6, 8, 10, 12, 20))
        val v = rerollValue(sides, 1)
        exactValue("You are paid the face of a fair $sides-sided die, and may reroll once (keeping the second roll). " +
            "Fair value of the game?", v, "Reroll when the first roll is below " + trimmed((sides + 1) / 2.0, 1) +
            ", the value of a fresh roll. Value = " + trimmed(v, 3), "Games")
    }
    3 -> {
        val pc = pick(listOf(55, 60, 65, 70, 75))
        val b = int(1, 3)
        val p = pc / 100.0
        val f = p - (1 - p) / b
        exactPercent("A bet wins with probability $pc% and pays $b to 1. What percentage of your bankroll does the Kelly " +
            "criterion stake?", f, "f = p $minus q/b = " + trimmed(p, 2) + " $minus " + trimmed(1 - p, 2) + "/$b = " + pct(f), "Betting")
    }
    4 -> {
        val target = pick(listOf(8, 10, 16, 20, 25, 40))
        val start = int(1, target - 1)
        exactPercent("You have $$start and make fair $1 coin-flip bets. Chance you reach $$target before going broke?",
            start.toDouble() / target, "A fair game is a martingale, so P(win) = start / target = $start/$target", "Games")
    }
    5 -> {
        val sick = pick(listOf(10, 20, 40, 50, 100))
        val caught = sick * pick(listOf(8, 9)) / 10
        val falsePos = pick(listOf(18, 27, 36, 45, 60, 90))
        val p = caught.toDouble() / (caught + falsePos)
        exactPercent("Out of 1,000 people, $sick have a condition. A test flags $caught of them, and also flags $falsePos " +
            "healthy people. You are flagged: chance you have it?", p,
            "Only the flagged people matter: $caught / ($caught + $falsePos) = " + pct(p), "Bayes")
    }
    6 -> when (int(0, 4)) {
        3 -> exactPercent("Draw two cards from a shuffled deck. Chance one is red and the other black?", 26.0 / 51,
            "Whatever the first card, 26 of the 51 left are the other colour: 26/51 = " + pct(26.0 / 51), "Cards")
        4 -> exactPercent("Draw two cards from a shuffled deck. Chance both are aces?", 4.0 / 52 * 3.0 / 51,
            "4/52 × 3/51 = 1/221 = " + pct(4.0 / 52 * 3.0 / 51), "Cards")
        0 -> exactPercent("Draw two cards from a shuffled deck. Chance they are the same suit?", 12.0 / 51,
            "Whatever the first card, 12 of the 51 left match its suit: 12/51 = " + pct(12.0 / 51), "Cards")
        1 -> exactPercent("Draw two cards from a shuffled deck. Chance they are a pair (same rank)?", 3.0 / 51,
            "3 of the 51 cards left match the first card's rank: 3/51 = " + pct(3.0 / 51), "Cards")
        else -> exactPercent("Draw two cards from a shuffled deck. Chance both are hearts?", 13.0 / 52 * 12.0 / 51,
            "13/52 × 12/51 = " + pct(13.0 / 52 * 12.0 / 51), "Cards")
    }
    7 -> {
        val sides = pick(listOf(4, 6, 8, 10))
        if (chance(0.5)) exactValue("Roll a fair $sides-sided die until two rolls in a row show the same face. " +
            "Expected number of rolls?", sides + 1.0,
            "One roll to start, then each roll matches the last with chance 1/$sides: 1 + $sides = ${sides + 1}", "Expectation")
        else exactValue("Roll a fair $sides-sided die until you roll two ${sides}s in a row. Expected number of rolls?",
            sides * (sides + 1.0), "E = n + n² for a 1/n event twice running: ${sides * (sides + 1)}", "Expectation")
    }
    8 -> if (chance(0.35)) {
        val n = pick(listOf(4, 10, 20, 50, 100))
        exactValue("Flip a fair coin $n times. Variance of the number of heads?", n / 4.0,
            "Each flip adds p(1 $minus p) = 1/4, and independent variances add: $n/4 = " + trimmed(n / 4.0, 3), "Expectation")
    } else {
        val n = pick(listOf(2, 3, 4, 6, 12))
        val v = n * 35.0 / 12
        exactValue("Roll $n fair dice. Variance of the total?", v,
            "One die has variance 35/12; independent variances add: $n × 35/12 = " + trimmed(v, 3), "Expectation")
    }
    9 -> {
        val sides = pick(listOf(2, 4, 6, 8, 10))
        val p = sides.toDouble() / (2 * sides - 1)
        exactPercent("You and a friend take turns rolling a fair $sides-sided die; the first to roll a $sides wins. " +
            "You go first. Chance you win?", p, "p = s / (1 $minus (1 $minus s)²) with s = 1/$sides, which is " +
            "$sides/${2 * sides - 1} = " + pct(p), "Games")
    }
    10 -> {
        val k = int(4, 17)
        val ways = threeDice(k)
        exactPercent("Roll three fair dice. Chance the total is exactly $k?", ways / 216.0,
            "$ways of the 216 outcomes give $k: " + frac(ways, 216) + " = " + pct(ways / 216.0), "Dice")
    }
    11 -> {
        val k = int(6, 11)
        var total = 0
        var doubles = 0
        for (a in 1..6) for (b in 1..6) if (a + b >= k) {
            total++
            if (a == b) doubles++
        }
        exactPercent("Roll two fair dice. Given the total is at least $k, chance it is a double?", doubles.toDouble() / total,
            "$total outcomes total $k or more, and $doubles of them are doubles: " + frac(doubles, total) + " = " +
                pct(doubles.toDouble() / total), "Dice")
    }
    12 -> {
        val r = int(2, 8)
        val b = int(2, 8)
        val which = int(0, 2)
        val n = r + b
        val pairs = n * (n - 1)
        val urn = "An urn holds $r red and $b blue balls. Draw two without replacement. "
        when (which) {
            0 -> exactPercent(urn + "Chance both are red?", (r * (r - 1)).toDouble() / pairs,
                "$r/$n × ${r - 1}/${n - 1} = " + pct((r * (r - 1)).toDouble() / pairs), "Urns")
            1 -> exactPercent(urn + "Chance of one of each colour?", 2.0 * r * b / pairs,
                "Red then blue or blue then red: 2 × $r × $b / ($n × ${n - 1}) = " + pct(2.0 * r * b / pairs), "Urns")
            else -> {
                val same = (r * (r - 1) + b * (b - 1)).toDouble() / pairs
                exactPercent(urn + "Chance they are the same colour?", same,
                    "Both red or both blue: (${r * (r - 1)} + ${b * (b - 1)}) / $pairs = " + pct(same), "Urns")
            }
        }
    }
    13 -> {
        val s = pick(listOf(4, 6, 8, 10, 12, 20))
        val v = (s + 1.0) * (2.0 * s + 1.0) / 6.0
        exactValue("You win \$f², where f is the face of a fair $s-sided die. Fair value of the game?", v,
            "E[f²] = (1² + ... + s²)/s = (s + 1)(2s + 1)/6 = " + trimmed(v, 3), "Expectation")
    }
    14 -> {
        val s = pick(listOf(6, 8, 10, 12, 20))
        val k = int(2, s)
        val e = s.toDouble() / (s - k + 1)
        exactValue("Roll a fair $s-sided die until you get $k or more. Expected number of rolls?", e,
            "Each roll succeeds with chance " + frac(s - k + 1, s) + ", so on average " + frac(s, s - k + 1) + " = " +
                trimmed(e, 3) + " rolls", "Expectation")
    }
    15 -> if (chance(0.5)) {
        val n = int(4, 8)
        val k = int(1, n - 1)
        val p = choose(n, k) / (1L shl n).toDouble()
        exactPercent("Flip $n fair coins. Chance of exactly $k" + (if (k == 1) " head?" else " heads?"), p,
            "C($n,$k) / 2^$n = " + trimmed(choose(n, k), 0) + "/" + (1L shl n) + " = " + pct(p), "Coins")
    } else {
        val n = int(3, 6)
        val p = 1.0 / ((1L shl n) - 1).toDouble()
        exactPercent("Flip $n fair coins. Given at least one is heads, chance all are heads?", p,
            "Of the ${1L shl n} outcomes, ${(1L shl n) - 1} have a head and one is all heads: " + pct(p), "Coins")
    }
    16 -> when (int(0, 2)) {
        0 -> {
            val k = int(2, 3)
            val p = choose(13, k) / choose(52, k)
            exactPercent("Deal $k cards from a shuffled deck. Chance " + (if (k == 2) "both" else "all") + " are hearts?", p,
                "C(13,$k) / C(52,$k) = " + pct(p), "Cards")
        }
        1 -> {
            val k = int(2, 4)
            val p = choose(26, k) / choose(52, k)
            exactPercent("Deal $k cards from a shuffled deck. Chance " + (if (k == 2) "both" else "all") + " are red?", p,
                "C(26,$k) / C(52,$k) = " + pct(p), "Cards")
        }
        else -> {
            val k = int(2, 5)
            val p = choose(48, k) / choose(52, k)
            exactPercent("Deal $k cards from a shuffled deck. Chance none is an ace?", p, "C(48,$k) / C(52,$k) = " + pct(p), "Cards")
        }
    }
    17 -> when (int(0, 5)) {
        0 -> {
            val k = int(5, 26)
            exactValue("Deal $k cards from a shuffled deck. Expected number of aces?", 4.0 * k / 52,
                "Each card is an ace with chance 4/52, and expectations add: $k × 4/52 = " + trimmed(4.0 * k / 52, 3), "Expectation")
        }
        1 -> {
            val n = pick(listOf(9, 12, 15, 30))
            exactValue("Roll a fair die $n times. Expected number of sixes?", n / 6.0, "$n × 1/6 = " + trimmed(n / 6.0, 3), "Expectation")
        }
        2 -> {
            val r = int(3, 10)
            val b = int(3, 10)
            val k = int(2, r + b - 1)
            val e = k.toDouble() * r / (r + b)
            exactValue("An urn holds $r red and $b blue balls. Draw $k without replacement. Expected number of red balls?", e,
                "Each draw is red with chance " + frac(r, r + b) + ", replacement or not: $k × " + frac(r, r + b) + " = " +
                    trimmed(e, 3), "Expectation")
        }
        3 -> exactValue("Turn over the cards of a shuffled deck one at a time. Expected position of the first ace?", 53.0 / 5,
            "The 4 aces split the 48 other cards into 5 equal gaps on average: 1 + 48/5 = 53/5 = 10.6", "Expectation")
        4 -> exactValue("Turn over the cards of a shuffled deck one at a time. Expected position of the first heart?", 53.0 / 14,
            "The 13 hearts split the 39 other cards into 14 gaps: 1 + 39/14 = 53/14 = " + trimmed(53.0 / 14, 3), "Expectation")
        else -> exactValue("Turn over the cards of a shuffled deck one at a time. Expected position of the first king?", 53.0 / 5,
            "The 4 kings split the 48 other cards into 5 gaps: 1 + 48/5 = 10.6", "Expectation")
    }
    18 -> {
        val tenths = int(2, 8)
        val p = tenths / 10.0
        val q = 1.0 - p
        if (chance(0.5)) exactValue("A coin lands heads with probability " + trimmed(p, 1) +
            ". Expected number of flips until the first head?", 1.0 / p, "A geometric wait: 1/p = " + trimmed(1.0 / p, 3), "Coins")
        else {
            val e = 1.0 + p / q + q / p
            exactValue("A coin lands heads with probability " + trimmed(p, 1) +
                ". Expected number of flips until you have seen both faces?", e,
                "After the first flip, wait for the other face: 1 + p ÷ q + q ÷ p = " + trimmed(e, 3), "Coins")
        }
    }
    else -> {
        val which = int(0, 4)
        var total = 0
        for (a in 1..6) for (b in 1..6) total += when (which) {
            0 -> maxOf(a, b)
            1 -> minOf(a, b)
            2 -> abs(a - b)
            3 -> a * b
            else -> a * a + b * b
        }
        val what = listOf("the higher face", "the lower face", "the higher face minus the lower face",
            "the product of the faces", "the sum of the squares of the faces")
        val e = total / 36.0
        exactValue("Roll two fair dice. Expected value of ${what[which]}?", e,
            "Add it up over the 36 outcomes: $total/36 = " + trimmed(e, 3), "Dice")
    }
}

private fun Draws.estimateQuestion(kind: Int): ProbabilityQuestion = when (kind) {
    0 -> if (chance(0.35)) {
        val n = pick(listOf(2, 3, 4, 6, 8, 12))
        val p = 1.0 - (5.0 / 6.0).pow(n)
        estimatePercent("Roll a pair of fair dice $n times. Estimate the chance of at least one double.", p,
            "A double comes up with chance 6/36 = 1/6 each time: 1 $minus (5/6)^$n = " + pct(p) + ".", "Dice")
    } else {
        val n = pick(listOf(3, 4, 6, 8, 10, 12, 18, 24))
        val p = 1.0 - (5.0 / 6.0).pow(n)
        estimatePercent("Roll a fair die $n times. Estimate the chance of at least one six.", p,
            "1 $minus (5/6)^$n = " + pct(p) + ". Handy: (5/6)^4 ≈ 0.48, (5/6)^6 ≈ 1/3.", "Dice")
    }
    1 -> {
        val n = pick(listOf(10, 15, 20, 23, 30, 40, 50))
        var none = 1.0
        for (i in 0 until n) none *= (365.0 - i) / 365.0
        estimatePercent("In a room of $n people, estimate the chance at least two share a birthday.", 1.0 - none,
            "1 $minus e^(${minus}n²/730) is close: exact " + pct(1.0 - none) + ". At 23 people it passes 50%.", "Birthdays")
    }
    2 -> {
        val k = pick(listOf(55, 58, 60, 62, 65))
        var p = 0.0
        for (i in k..100) p += exp(ln(choose(100, i)) - 100 * ln(2.0))
        val z = (k - 0.5 - 50.0) / 5.0
        estimatePercent("Flip a fair coin 100 times. Estimate the chance of at least $k heads.", p,
            "Mean 50, sd 5. z = ($k $minus 0.5 $minus 50)/5 = " + trimmed(z, 1) + ", so about " + pct(normalUpperTail(z)) +
                ". Exact: " + pct(p) + ". Remember 1 sd → 16%, 2 sd → 2.3%.", "Coins")
    }
    3 -> {
        val sides = pick(listOf(4, 6, 8, 10, 12))
        var h = 0.0
        for (i in 1..sides) h += 1.0 / i
        estimateValue("Estimate the expected number of rolls of a fair $sides-sided die until every face has appeared.",
            sides * h, "Coupon collector: n(1 + 1/2 + ... + 1/n) ≈ n(ln n + 0.58) = " + trimmed(sides * h, 1), "Expectation")
    }
    4 -> {
        val sides = pick(listOf(6, 10, 20))
        val n = sides * pick(listOf(1, 2))
        val e = sides * (1.0 - ((sides - 1.0) / sides).pow(n))
        estimateValue("Roll a fair $sides-sided die $n times. Estimate the expected number of different faces seen.", e,
            "Each face is missed with chance (1 $minus 1/n)^rolls ≈ e^(${minus}rolls/n): $sides × (1 $minus that) = " +
                trimmed(e, 1), "Expectation")
    }
    5 -> {
        val prev = pick(listOf(0.01, 0.02, 0.05, 0.10))
        val sens = pick(listOf(0.90, 0.95, 0.99))
        val fp = pick(listOf(0.05, 0.10))
        val post = prev * sens / (prev * sens + (1 - prev) * fp)
        estimatePercent("A condition affects " + trimmed(prev * 100, 0) + "% of people. A test catches " + trimmed(sens * 100, 0) +
            "% of cases and flags " + trimmed(fp * 100, 0) + "% of healthy people. You test positive: estimate the chance you have it.",
            post, "Think of 1,000 people: " + trimmed(1000 * prev * sens, 1) + " true positives against " +
                trimmed(1000 * (1 - prev) * fp, 1) + " false ones, so " + pct(post), "Bayes")
    }
    6 -> if (chance(0.35)) {
        val h = pick(listOf(2, 3, 4, 5, 6))
        val p = 1.0 - choose(39, h) / choose(52, h)
        estimatePercent("Deal $h cards from a shuffled deck. Estimate the chance of at least one heart.", p,
            "1 $minus C(39,$h)/C(52,$h) = " + pct(p) + ". Roughly 1 $minus (3/4)^$h.", "Cards")
    } else {
        val h = pick(listOf(2, 4, 5, 7, 10, 13))
        val p = 1.0 - choose(48, h) / choose(52, h)
        estimatePercent("Deal $h cards from a shuffled deck. Estimate the chance of at least one ace.", p,
            "1 $minus C(48,$h)/C(52,$h) = " + pct(p) + ". Roughly 1 $minus (12/13)^$h.", "Cards")
    }
    7 -> {
        val pc = pick(listOf(45, 47, 48, 52, 53, 55))
        val target = pick(listOf(10, 20))
        val start = target / 2
        val p = pc / 100.0
        val r = (1 - p) / p
        val prob = (1 - r.pow(start)) / (1 - r.pow(target))
        estimatePercent("You have $$start and bet $1 at a time, winning each bet with probability $pc%. Estimate the chance " +
            "you reach $$target before going broke.", prob,
            "From halfway, P = 1/(1 + r^$start) with r = q/p = " + trimmed(r, 3) + ": " + pct(prob) +
                ". A small edge matters a lot over many bets.", "Games")
    }
    8 -> {
        val n = pick(listOf(10, 20, 50, 100))
        val p = exp(ln(choose(n, n / 2)) - n * ln(2.0))
        estimatePercent("Flip a fair coin $n times. Estimate the chance of exactly ${n / 2} heads.", p,
            "About √(2/(πn)) = 0.8/√n: " + pct(sqrt(2.0 / (3.14159265358979 * n))) + ". Exact: " + pct(p), "Coins")
    }
    9 -> {
        val sides = pick(listOf(6, 10, 20))
        val n = int(2, 5)
        var e = 0.0
        for (k in 1..sides) e += 1.0 - ((k - 1.0) / sides).pow(n)
        estimateValue("Roll $n fair $sides-sided dice. Estimate the expected value of the highest.", e,
            "Roughly n/(n + 1) of the way up the range: E = Σ P(max ≥ k) = " + trimmed(e, 2), "Expectation")
    }
    10 -> {
        val n = pick(listOf(50, 100, 365, 1000))
        val halves = pick(listOf(1, 2, 4, 6))
        val tries = halves * n / 2
        val p = 1.0 - (1.0 - 1.0 / n).pow(tries)
        estimatePercent("Something has a 1 in $n chance each try. Estimate the chance it happens at least once in $tries tries.", p,
            "1 $minus (1 $minus 1/$n)^$tries ≈ 1 $minus e^$minus" + trimmed(tries.toDouble() / n, 2) + " = " + pct(p), "Approximations")
    }
    11 -> if (chance(0.5)) {
        val n = pick(listOf(20, 36, 50, 100))
        val zHalves = int(1, 4)
        val mean = 3.5 * n
        val sd = sqrt(35.0 * n / 12.0)
        val m = cLround(mean + zHalves * 0.5 * sd).toInt()
        var dist = DoubleArray(6 * n + 1)
        dist[0] = 1.0
        repeat(n) {
            val next = DoubleArray(dist.size)
            for (t in dist.indices) if (dist[t] > 0) {
                var f = 1
                while (f <= 6 && t + f < dist.size) {
                    next[t + f] += dist[t] / 6.0
                    f++
                }
            }
            dist = next
        }
        var p = 0.0
        for (t in m until dist.size) p += dist[t]
        estimatePercent("Roll $n fair dice. Estimate the chance the total is at least $m.", p,
            "Mean " + trimmed(mean, 1) + ", sd √($n × 35/12) = " + trimmed(sd, 2) + ", so $m is about " + trimmed(zHalves * 0.5, 1) +
                " sd up: about " + pct(normalUpperTail(zHalves * 0.5)) + ". Exact: " + pct(p), "Normal")
    } else {
        val sigmaHalves = int(2, 4)
        val zHalves = int(2, 5)
        val sigma = sigmaHalves * 0.5
        val z = zHalves * 0.5
        val p = normalUpperTail(z)
        estimatePercent("A stock's daily returns are roughly normal with mean 0 and standard deviation " + trimmed(sigma, 1) +
            "%. Estimate the chance of a day worse than $minus" + trimmed(sigma * z, 2) + "%.", p,
            "That is " + trimmed(z, 1) + " sd down: " + pct(p) + ". Remember 1 sd → 16%, 2 sd → 2.3%.", "Normal")
    }
    12 -> {
        val n = pick(listOf(16, 36, 64, 100))
        var e = 0.0
        for (k in 0..n) e += exp(ln(choose(n, k)) - n * ln(2.0)) * abs(2 * k - n)
        estimateValue("Flip a fair coin $n times. Estimate the expected size of the gap between heads and tails.", e,
            "About √(2n/π) = " + trimmed(sqrt(2.0 * n / 3.14159265358979), 2) + ". Exact: " + trimmed(e, 2), "Coins")
    }
    13 -> {
        val n = pick(listOf(20, 30, 50, 100))
        val m = pick(listOf(365, 1000))
        val e = n * (n - 1) / 2.0 / m
        estimateValue("$n people each pick one of $m days at random. Estimate the expected number of pairs who picked the same day.",
            e, "C($n,2) = ${n * (n - 1) / 2} pairs, each matching with chance 1/$m: " + trimmed(e, 2), "Birthdays")
    }
    14 -> {
        val k = pick(listOf(3, 4, 5))
        val n = pick(listOf(10, 20, 50))
        var run = DoubleArray(k)
        run[0] = 1.0
        repeat(n) {
            val next = DoubleArray(k)
            for (r in 0 until k) {
                next[0] += run[r] / 2
                if (r + 1 < k) next[r + 1] += run[r] / 2
            }
            run = next
        }
        var none = 0.0
        for (v in run) none += v
        estimatePercent("Flip a fair coin $n times. Estimate the chance of a run of at least $k heads in a row.", 1.0 - none,
            "Track the current run length step by step: " + pct(1.0 - none) + ". Rough guide: about n/2^(k+1) runs start in n flips.",
            "Coins")
    }
    15 -> {
        val n = pick(listOf(52, 100, 365, 1000))
        var e = 0.0
        var distinct = 1.0
        var k = 0
        while (k <= n && distinct > 1e-15) {
            e += distinct
            distinct *= (n - k).toDouble() / n
            k++
        }
        estimateValue("Draw with replacement from $n equally likely items. Estimate the expected number of draws until one repeats.",
            e, "About √(πn/2) + 2/3 = " + trimmed(sqrt(3.14159265358979 * n / 2) + 2.0 / 3, 1) + ". Exact: " + trimmed(e, 2), "Birthdays")
    }
    16 -> {
        val n = pick(listOf(10, 100, 1000))
        val k = int(3, 10)
        val w = (1L shl k).toDouble()
        val p = w / (w + n - 1)
        estimatePercent("One of $n coins is double-headed; the rest are fair. You pick one at random and flip it $k times: " +
            "all heads. Estimate the chance it is the double-headed coin.", p,
            "Odds 1 : ${n - 1} before, times 2^$k = ${1L shl k} for the evidence: ${1L shl k} / (${1L shl k} + ${n - 1}) = " + pct(p),
            "Bayes")
    }
    17 -> {
        val s = pick(listOf(6, 10, 20))
        val r = int(2, 3)
        val v = rerollValue(s, r)
        estimateValue("You are paid the face of a fair $s-sided die and may reroll up to $r times, keeping the last roll. " +
            "Estimate the fair value of the game.", v,
            "Work back from the last roll: keep a roll only when it beats the value of rolling on. Value = " + trimmed(v, 2), "Games")
    }
    18 -> {
        val k = int(2, 6)
        var ways = choose(13, k)
        repeat(k) { ways *= 4 }
        val p = ways / choose(52, k)
        estimatePercent("Deal $k cards from a shuffled deck. Estimate the chance they are all different ranks.", p,
            "C(13,$k) × 4^$k / C(52,$k) = " + pct(p), "Cards")
    }
    else -> {
        val n = pick(listOf(4, 5, 6, 10, 52))
        var p = 0.0
        var term = 1.0
        for (i in 0..n) {
            if (i > 0) term /= -i.toDouble()
            p += term
        }
        estimatePercent("$n people throw their hats in a pile and each takes one at random. Estimate the chance nobody gets their own hat.",
            p, "1 $minus 1 + 1/2! $minus 1/3! + ... → 1/e ≈ 36.8%. For $n people: " + pct(p), "Matching")
    }
}

internal fun Draws.probabilityQuestion(kind0: Int): ProbabilityQuestion {
    val kind = kind0 % 40
    return (if (kind < 20) exactQuestion(kind) else estimateQuestion(kind - 20)).withKind(kind)
}

// Half exact and half estimates, each a different kind, shuffled.
@JsExport
fun probabilitySet(stream: PracticeRandom, count: Int = 12): Array<ProbabilityQuestion> {
    val rng = Draws(stream)
    val exact = (0 until 20).toMutableList()
    val estimates = (20 until 40).toMutableList()
    rng.shuffle(exact)
    rng.shuffle(estimates)
    val kinds = mutableListOf<Int>()
    var i = 0
    while (kinds.size < count) {
        val from = if (i % 2 == 0) exact else estimates
        kinds.add(from[(i / 2) % from.size])
        i++
    }
    rng.shuffle(kinds)
    return kinds.map { rng.probabilityQuestion(it) }.toTypedArray()
}
