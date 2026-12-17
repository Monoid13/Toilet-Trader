@file:OptIn(ExperimentalJsExport::class)

import kotlin.math.abs
import kotlin.math.sqrt

// Stats Sprint: five-choice statistics questions whose wrong answers come
// from named mistakes (n for n − 1, adding SDs instead of variances, ...).
@JsExport
class StatsQuestion internal constructor(
    val text: String, val choices: Array<String>, val correct: Int, val explanation: String, val category: Int,
    val tier: Int, val value: Double, val suffix: String, internal val variant: Int = 0
) {
    val answer get() = choices[correct]
    val categoryName get() = statsCategoryName(category)
    internal fun withVariant(v: Int) = StatsQuestion(text, choices, correct, explanation, category, tier, value, suffix, v)
}

@JsExport
fun statsCategoryName(category: Int) = listOf("Mean & median", "Variance & SD", "Combining variables",
    "Correlation & regression", "Normal distribution", "Distributions", "Sampling & CIs", "Volatility & Sharpe")
    .getOrElse(category) { "" }

internal fun statsCategoryTier(category: Int) = when (category) {
    0, 1 -> 1
    2, 3, 4, 5 -> 2
    else -> 3
}

internal fun statsVariantCount(category: Int) = listOf(4, 4, 6, 6, 5, 5, 5, 7)[category]

// Up to two decimals, trailing zeros dropped, − for negatives.
internal fun formatStatsNumber(value: Double): String {
    val cents = cLround(value * 100)
    if (cents == 0L) return "0"
    val whole = abs(cents) / 100
    val frac = abs(cents) % 100
    var text = (if (cents < 0) "−" else "") + whole
    if (frac != 0L) {
        text += "." + (frac / 10)
        if (frac % 10 != 0L) text += (frac % 10).toString()
    }
    return text
}

private const val minus = "−"
private const val times = "×"
private const val root = "√"
private const val sigmaSign = "σ"
private const val rho = "ρ"
private const val about = "≈"
private const val squared = "²"

private fun n(v: Double) = formatStatsNumber(v)
private fun n(v: Int) = formatStatsNumber(v.toDouble())
private fun list(values: List<Double>) = values.joinToString(", ") { n(it) }
private fun affine(a: Int, v: String, b: Int) =
    (if (a < 0) minus else "") + n(abs(a)) + v + (if (b < 0) " $minus " else " + ") + n(abs(b))

private class StatsStyle(val grid: Double = 0.01, val gap: Double = 0.0, val step: Double = 1.0,
                    val allowNegative: Boolean = false, val suffix: String = "")

private fun percentStyle(grid: Double = 0.01, step: Double = 1.0) = StatsStyle(grid = grid, step = step, suffix = "%")

private fun Draws.place(answer: String, wrong: List<String>): Pair<Array<String>, Int> {
    val correct = int(0, 4)
    val choices = wrong.toMutableList()
    choices.add(correct, answer)
    return choices.toTypedArray() to correct
}

private fun Draws.numeric(category: Int, text: String, explanation: String, answer: Double, mistakes0: List<Double>,
                          style: StatsStyle = StatsStyle()): StatsQuestion {
    fun snap(v: Double) = cRound(v / style.grid) * style.grid
    fun label(v: Double) = formatStatsNumber(v) + style.suffix
    val a = snap(answer)
    val taken = mutableListOf(a)
    val labels = mutableListOf<String>()
    fun tryAdd(v0: Double) {
        if (labels.size >= 4 || !v0.isFinite()) return
        val v = snap(v0)
        if (!style.allowNegative && v < 0) return
        if (taken.any { abs(it - v) < maxOf(style.gap, style.grid * 0.5) }) return
        val s = label(v)
        if (s == label(a) || s in labels) return
        taken.add(v)
        labels.add(s)
    }
    val mistakes = mistakes0.toMutableList()
    shuffle(mistakes)
    for (m in mistakes) tryAdd(m)
    var k = 1
    while (labels.size < 4 && k < 1000) {
        val sign = if (chance(0.5)) 1.0 else -1.0
        tryAdd(a + sign * k * style.step)
        tryAdd(a - sign * k * style.step)
        k++
    }
    val (choices, correct) = place(label(a), labels)
    return StatsQuestion(text, choices, correct, explanation, category, statsCategoryTier(category), a, style.suffix)
}

private fun Draws.textChoices(category: Int, text: String, explanation: String, answer: String,
                              wrong0: List<String>): StatsQuestion {
    val wrong = wrong0.toMutableList()
    shuffle(wrong)
    val picked = mutableListOf<String>()
    for (w in wrong) if (w != answer && w !in picked && picked.size < 4) picked.add(w)
    val (choices, correct) = place(answer, picked)
    return StatsQuestion(text, choices, correct, explanation, category, statsCategoryTier(category), Double.NaN, "")
}

// Five whole numbers around a mean: four drawn, the fifth making them add to zero.
private fun Draws.deviations(spread: Int, limit: Int, modulus: Int): List<Int> {
    val d = IntArray(5)
    while (true) {
        var sum = 0
        for (i in 0 until 4) {
            d[i] = int(-spread, spread)
            sum += d[i]
        }
        d[4] = -sum
        val squares = d.sumOf { it * it }
        if (abs(d[4]) <= limit && squares > 0 && squares % modulus == 0) return d.toList()
    }
}

private fun Draws.shifted(mean: Int, d: List<Int>, scale: Int = 1): List<Double> {
    val xs = d.map { (mean + scale * it).toDouble() }.toMutableList()
    shuffle(xs)
    return xs
}

private fun Draws.centre(variant: Int): StatsQuestion {
    val cat = 0
    return when (variant) {
        0 -> {
            val m = int(20, 60)
            val d = deviations(9, 15, 1)
            val xs = shifted(m, d)
            val sorted = xs.sorted()
            numeric(cat, "What is the mean of " + list(xs) + "?",
                "Add them up: " + n(5 * m) + ". Divide by how many there are: " + n(5 * m) + " / 5 = " + n(m) + ".",
                m.toDouble(), listOf(sorted[2], m + 1.0, m - 1.0, 5 * m / 4.0))
        }
        1 -> {
            val xs = List(6) { int(1, 60).toDouble() }
            val s = xs.sorted()
            val total = xs.sum()
            val median = (s[2] + s[3]) / 2
            numeric(cat, "What is the median of " + list(xs) + "?",
                "Sort them: " + list(s) + ". With six values the median is halfway between the middle two: (" + n(s[2]) +
                    " + " + n(s[3]) + ") / 2 = " + n(median) + ".",
                median, listOf(s[2], s[3], total / 6, (xs[2] + xs[3]) / 2, (s[0] + s[5]) / 2), StatsStyle(step = 0.5))
        }
        2 -> {
            val m = int(12, 40)
            var k = m
            var x = 0
            while (k == m || x < 1) {
                k = int(m - 5, m + 5)
                x = 8 * m - 7 * k
            }
            numeric(cat, "Eight numbers have a mean of " + n(m) + ". One of them, " + n(x) + ", is removed. What is the mean of the other seven?",
                "The eight add up to 8 $times " + n(m) + " = " + n(8 * m) + ". Without " + n(x) + " they add up to " + n(8 * m - x) +
                    ", and " + n(8 * m - x) + " / 7 = " + n(k) + ".",
                k.toDouble(), listOf(m - x / 8.0, (8.0 * m + x) / 7, m.toDouble(), (8.0 * m - x) / 8))
        }
        else -> {
            val mu = int(10, 50)
            val sd = int(2, 9)
            val k = int(2, 5)
            val c = int(3, 20)
            fun pair(mean: Int, spread: Int) = "Mean " + n(mean) + ", SD " + n(spread)
            textChoices(cat, "A data set has mean " + n(mu) + " and standard deviation " + n(sd) + ". Every value is multiplied by " +
                n(k) + ", then " + n(c) + " is added. What are the new mean and SD?",
                "Multiplying by " + n(k) + " scales both: the mean becomes " + n(k * mu) + " and the SD " + n(k * sd) + ". Adding " +
                    n(c) + " moves the mean to " + n(k * mu + c) + " but doesn't change the spread, so the SD stays " + n(k * sd) + ".",
                pair(k * mu + c, k * sd),
                listOf(pair(k * mu + c, k * sd + c), pair(k * mu, k * sd), pair(k * (mu + c), k * sd),
                    pair(k * mu + c, k * k * sd), pair(k * mu + c, sd), pair(mu + c, sd)))
        }
    }
}

private fun Draws.spread(variant: Int): StatsQuestion {
    val cat = 1
    return when (variant) {
        0, 3 -> {
            val sample = variant == 3
            val m = int(10, 50)
            val d = deviations(6, 8, if (sample) 4 else 5)
            val xs = shifted(m, d)
            val ss = d.sumOf { it * it }
            var meanAbs = 0.0
            for (v in d) meanAbs += abs(v) / 5.0
            val v = if (sample) ss / 4.0 else ss / 5.0
            val working = "The mean is " + n(m) + ". The squared deviations from it add up to " + n(ss) + ", so the " +
                if (sample) "sample variance is " + n(ss) + " / (5 $minus 1) = " + n(v) + "." else "variance is " + n(ss) + " / 5 = " + n(v) + "."
            if (sample) numeric(cat, "Find the sample variance (divide by n $minus 1) of " + list(xs) + ".", working, v,
                listOf(ss / 5.0, sqrt(v), ss.toDouble(), ss / 6.0, meanAbs))
            else numeric(cat, "Find the population variance (divide by n) of " + list(xs) + ".", working, v,
                listOf(ss / 4.0, sqrt(v), meanAbs, ss.toDouble()))
        }
        1 -> {
            val templates = listOf(listOf(-3, -1, -1, -1, 0, 0, 2, 4), listOf(-4, -2, 0, 0, 0, 2, 2, 2), listOf(-3, -3, -1, 1, 1, 1, 1, 3))
            val t = int(0, 2)
            val k = int(1, 4)
            val c = int(10, 50)
            val d = templates[t]
            val xs = shifted(c, d, k)
            val range = k * (d.max() - d.min())
            val sd = 2.0 * k
            numeric(cat, "Find the standard deviation (population, divide by n) of " + list(xs) + ".",
                "The mean is " + n(c) + ". The squared deviations add up to " + n(32 * k * k) + ", so the variance is " +
                    n(32 * k * k) + " / 8 = " + n(4 * k * k) + " and the SD is " + root + n(4 * k * k) + " = " + n(sd) + ".",
                sd, listOf(4.0 * k * k, k.toDouble(), sd * sqrt(8.0 / 7.0), range / 4.0))
        }
        else -> {
            val sd = int(2, 9)
            val a = int(2, 5)
            val negative = chance(0.35)
            val b = int(1, 20)
            val sa = if (negative) -a else a
            numeric(cat, "X has standard deviation " + n(sd) + ". What is the standard deviation of Y = " + affine(sa, "X", b) + "?",
                "Adding a constant doesn't change the spread, and multiplying by a number scales the SD by its size: " +
                    n(a) + " $times " + n(sd) + " = " + n(a * sd) + ".",
                (a * sd).toDouble(), listOf((sa * sd + b).toDouble(), (a * a * sd).toDouble(), sd.toDouble(),
                    (a * a * sd * sd).toDouble(), (a * sd + b).toDouble()))
        }
    }
}

private fun Draws.combining(variant: Int): StatsQuestion {
    val cat = 2
    val rhos = listOf(-0.5, 0.25, 0.5)
    val counts = listOf(4, 9, 16, 25, 36, 64, 100)
    return when (variant) {
        0 -> {
            val triples = listOf(listOf(3, 4, 5), listOf(5, 12, 13), listOf(8, 15, 17), listOf(7, 24, 25))
            val t = int(0, 3)
            val k = if (t == 0) int(1, 4) else 1
            val swap = chance(0.5)
            val a = k * triples[t][if (swap) 1 else 0]
            val b = k * triples[t][if (swap) 0 else 1]
            val c = k * triples[t][2]
            numeric(cat, "X and Y are independent, with standard deviations " + n(a) + " and " + n(b) + ". What is the SD of X + Y?",
                "For independent variables the variances add: " + n(a) + squared + " + " + n(b) + squared + " = " + n(a * a) + " + " +
                    n(b * b) + " = " + n(c * c) + ", so the SD is " + root + n(c * c) + " = " + n(c) + ".",
                c.toDouble(), listOf((a + b).toDouble(), abs(a - b).toDouble(), (a * a + b * b).toDouble(), (a + b) / 2.0))
        }
        1, 4 -> {
            val difference = variant == 4
            val r = if (difference) (if (chance(0.5)) 0.25 else 0.5) else rhos[int(0, 2)]
            val sx = int(2, 10)
            val sy = int(2, 10)
            val sign = if (difference) -1.0 else 1.0
            val cross = 2 * r * sx * sy
            val v = sx * sx + sy * sy + sign * cross
            val op = if (difference) " $minus " else " + "
            numeric(cat, "X and Y have standard deviations " + n(sx) + " and " + n(sy) + " and correlation " + n(r) +
                ". What is the SD of X" + op + "Y, to one decimal place?",
                "Var(X" + op + "Y) = " + sigmaSign + "x" + squared + " + " + sigmaSign + "y" + squared + op + "2" + rho + sigmaSign + "x" +
                    sigmaSign + "y = " + n(sx * sx) + " + " + n(sy * sy) + (if (sign * cross < 0) " $minus " else " + ") +
                    n(abs(cross)) + " = " + n(v) + ", so the SD is " + root + n(v) + " $about " + n(cRound(sqrt(v) * 10) / 10) + ".",
                sqrt(v), listOf(sqrt(sx * sx + sy * sy - sign * cross), (sx + sy).toDouble(), sqrt((sx * sx + sy * sy).toDouble()),
                    abs(sx - sy).toDouble(), v), StatsStyle(grid = 0.1, step = 0.5))
        }
        2 -> {
            val count = counts[int(0, 6)]
            val sigma = int(2, 30)
            val rt = sqrt(count.toDouble())
            numeric(cat, "Each of " + n(count) + " independent measurements has standard deviation " + n(sigma) +
                ". What is the standard deviation of their average?",
                "Averaging n independent values divides the SD by " + root + "n: " + n(sigma) + " / " + root + n(count) + " = " +
                    n(sigma) + " / " + n(rt) + " = " + n(sigma / rt) + ".",
                sigma / rt, listOf(sigma.toDouble() / count, sigma * rt, sigma.toDouble(), (sigma * sigma).toDouble() / count))
        }
        3 -> {
            val count = counts[int(0, 6)]
            val sigma = int(2, 15)
            val rt = sqrt(count.toDouble())
            numeric(cat, "A trader's daily P&L has standard deviation " + n(sigma) +
                ", independent from day to day. What is the SD of the total over " + n(count) + " days?",
                "Variances add, so the SD of a sum of n grows like " + root + "n: " + n(sigma) + " $times " + root + n(count) + " = " +
                    n(sigma) + " $times " + n(rt) + " = " + n(sigma * rt) + ".",
                sigma * rt, listOf((sigma * count).toDouble(), sigma.toDouble(), sigma / rt, (sigma * sigma * count).toDouble()))
        }
        else -> {
            val w10 = int(2, 8)
            val s1 = int(10, 40)
            val s2 = int(10, 40)
            val w = w10 / 10.0
            val a = w * s1
            val b = (1 - w) * s2
            val vol = sqrt(a * a + b * b)
            numeric(cat, "A portfolio has " + n(10 * w10) + "% in asset A (volatility " + n(s1) + "%) and the rest in asset B (volatility " +
                n(s2) + "%). The two are uncorrelated. What is the portfolio's volatility, to one decimal place?",
                "With no correlation the weighted variances add: (" + n(w) + " $times " + n(s1) + ")" + squared + " + (" + n(1 - w) +
                    " $times " + n(s2) + ")" + squared + " = " + n(a * a) + " + " + n(b * b) + " = " + n(a * a + b * b) + ", and " +
                    root + n(a * a + b * b) + " $about " + n(cRound(vol * 10) / 10) + "%. Diversifying makes it less than the weighted average.",
                vol, listOf(a + b, sqrt(w * s1 * s1 + (1 - w) * s2 * s2), (s1 + s2) / 2.0, sqrt((s1 * s1 + s2 * s2).toDouble())),
                percentStyle(0.1, 1.0))
        }
    }
}

private fun Draws.regression(variant: Int): StatsQuestion {
    val cat = 3
    return when (variant) {
        0 -> {
            val sxs = listOf(1, 2, 5, 10)
            val r = int(2, 9) / 10.0
            val sx = sxs[int(0, 3)]
            val sy = int(2, 20)
            val beta = r * sy / sx
            numeric(cat, "You regress y on x. Their correlation is " + n(r) + ", the SD of x is " + n(sx) + " and the SD of y is " +
                n(sy) + ". What is the slope?",
                "The slope is β = $rho $times ${sigmaSign}y / ${sigmaSign}x = " + n(r) + " $times " + n(sy) + " / " + n(sx) + " = " + n(beta) + ".",
                beta, listOf(r * sx / sy, r, sy.toDouble() / sx, r * sy))
        }
        1 -> {
            val r10 = int(1, 9)
            val negative = chance(0.4)
            val r = (if (negative) -r10 else r10) / 10.0
            val rsq = 100 * r * r
            numeric(cat, "Two variables have correlation " + n(r) + ". What share of the variance of y does a regression on x explain (R" +
                squared + ")?",
                "For a regression on one variable R" + squared + " = " + rho + squared + " = (" + n(r) + ")" + squared + " = " +
                    n(r * r) + ", or " + n(rsq) + "%.",
                rsq, listOf(10.0 * r10, 100 - rsq, 100 - 10.0 * r10, 5.0 * r10), percentStyle(0.01, 5.0))
        }
        2 -> {
            val xbar = int(10, 50)
            val ybar = int(20, 80)
            val b2 = int(1, 6)
            var dx = 0
            while (dx == 0) dx = int(-10, 10)
            val beta = b2 / 2.0
            val x = xbar + dx
            numeric(cat, "A regression of y on x has slope " + n(beta) + " and passes through the means: x averages " + n(xbar) +
                " and y averages " + n(ybar) + ". What does it predict for y when x = " + n(x) + "?",
                "The line goes through the means, so y = " + n(ybar) + " + " + n(beta) + " $times (" + n(x) + " $minus " + n(xbar) +
                    ") = " + n(ybar) + (if (dx < 0) " $minus " else " + ") + n(abs(beta * dx)) + " = " + n(ybar + beta * dx) + ".",
                ybar + beta * dx, listOf(ybar + beta * x, ybar - beta * dx, beta * x, ybar + dx / beta, ybar.toDouble()),
                StatsStyle(allowNegative = true))
        }
        3 -> {
            val r10 = int(1, 9)
            val rNegative = chance(0.3)
            val a0 = int(2, 5)
            val aNegative = chance(0.4)
            val c0 = int(2, 5)
            val cNegative = chance(0.4)
            val b = int(1, 9)
            val d = int(1, 9)
            val r = (if (rNegative) -r10 else r10) / 10.0
            val a = if (aNegative) -a0 else a0
            val c = if (cNegative) -c0 else c0
            val answer = (if (a * c > 0) 1.0 else -1.0) * r
            numeric(cat, "corr(X, Y) = " + n(r) + ". What is corr(" + affine(a, "X", b) + ", " + affine(c, "Y", d) + ")?",
                "Adding constants doesn't change a correlation, and scaling only matters through its sign. " +
                    if (a * c > 0) "Both factors have the same sign, so it stays " + n(answer) + "."
                    else "The factors have opposite signs, so it flips to " + n(answer) + ".",
                answer, listOf(-answer, r * a * c, r * a, r * c, r * a * c / 10.0), StatsStyle(allowNegative = true, step = 0.1))
        }
        4 -> {
            val vars = listOf(1, 2, 4, 5)
            val k = int(1, 9)
            val j = vars[int(0, 3)]
            val beta = k.toDouble() / j
            val cov = "0.000$k"
            val v = "0.000$j"
            numeric(cat, "Daily returns: Cov(stock, market) = $cov and Var(market) = $v. What is the stock's beta?",
                "Beta is the regression slope of the stock on the market: Cov / Var = $cov / $v = " + n(beta) + ".",
                beta, listOf(j.toDouble() / k, sqrt(beta), beta / 2, 2 * beta, 1.0), StatsStyle(step = 0.25))
        }
        else -> {
            val r10 = int(1, 9)
            val negative = chance(0.3)
            val sx = int(2, 10)
            val sy = int(2, 10)
            val r = (if (negative) -r10 else r10) / 10.0
            val cov = r * sx * sy
            numeric(cat, "X and Y have standard deviations " + n(sx) + " and " + n(sy) + " and correlation " + n(r) +
                ". What is their covariance?",
                "Cov(X, Y) = " + rho + sigmaSign + "x" + sigmaSign + "y = " + n(r) + " $times " + n(sx) + " $times " + n(sy) + " = " + n(cov) + ".",
                cov, listOf(r, r * sx, (sx * sy).toDouble(), r * (sx + sy), -cov), StatsStyle(allowNegative = true))
        }
    }
}

private fun ruleTail(k: Int) = if (k == 1) 16.0 else if (k == 2) 2.5 else 0.15
private fun ruleHalf(k: Int) = if (k == 1) 34.0 else if (k == 2) 47.5 else 49.85

private fun Draws.normal(variant: Int): StatsQuestion {
    val cat = 4
    val rule = "By 68-95-99.7, about 68% of a normal lies within 1 SD of the mean, 95% within 2 and 99.7% within 3."
    return when (variant) {
        0 -> {
            val k = int(1, 3)
            val upper = chance(0.5)
            val mu = int(20, 100)
            val sd = int(2, 15)
            val threshold = if (upper) mu + k * sd else mu - k * sd
            val inside = if (k == 1) 68.0 else if (k == 2) 95.0 else 99.7
            numeric(cat, "X is normal with mean " + n(mu) + " and SD " + n(sd) + ". Using 68-95-99.7, about what is P(X " +
                (if (upper) ">" else "<") + " " + n(threshold) + ")?",
                n(threshold) + " is " + n(k) + " SD" + (if (k > 1) "s " else " ") + (if (upper) "above" else "below") + " the mean. " + rule +
                    " So (100 $minus " + n(inside) + ") / 2 = " + n(ruleTail(k)) + "% lies beyond it on each side.",
                ruleTail(k), listOf(ruleTail(if (k == 1) 2 else 1), ruleTail(if (k == 3) 2 else 3), 100 - inside, inside,
                    2 * ruleTail(k) + 0.0, 50.0 - ruleTail(k)), percentStyle(0.01, 5.0))
        }
        1 -> {
            val mu = int(20, 100)
            val sd = int(2, 10)
            var z2 = 0
            while (z2 == 0) z2 = int(-6, 6)
            val z = z2 / 2.0
            val x = mu + z * sd
            numeric(cat, "Scores have mean " + n(mu) + " and SD " + n(sd) + ". What is the z-score of " + n(x) + "?",
                "z = (x $minus mean) / SD = (" + n(x) + " $minus " + n(mu) + ") / " + n(sd) + " = " + n(z) + ".",
                z, listOf(-z, x - mu, (x - mu) / (sd * sd), x / sd), StatsStyle(allowNegative = true, step = 0.5))
        }
        2 -> {
            val a = int(1, 3)
            var b = int(1, 3)
            while (b == a) b = int(1, 3)
            val mu = int(20, 100)
            val sd = int(2, 15)
            val p = ruleHalf(a) + ruleHalf(b)
            numeric(cat, "X is normal with mean " + n(mu) + " and SD " + n(sd) + ". Using 68-95-99.7, about what is P(" + n(mu - a * sd) +
                " < X < " + n(mu + b * sd) + ")?",
                "That is from " + n(a) + " SD below the mean to " + n(b) + " above. " + rule + " Half of each band is on each side: " +
                    n(ruleHalf(a)) + "% + " + n(ruleHalf(b)) + "% = " + n(p) + "%.",
                p, listOf(68.0, 95.0, 2 * ruleHalf(a), 2 * ruleHalf(b), 100 - p, 99.7), percentStyle(0.01, 2.5))
        }
        3 -> {
            val shifts = listOf(1, 2, -1, -2)
            val names = listOf("84th", "97.5th", "16th", "2.5th")
            val which = int(0, 3)
            val mu = int(40, 100)
            val sd = int(2, 15)
            val k = shifts[which]
            numeric(cat, "Exam scores are normal with mean " + n(mu) + " and SD " + n(sd) + ". Roughly what score marks the " +
                names[which] + " percentile? (Use 2 for 1.96.)",
                "The " + names[which] + " percentile has " + n(ruleTail(abs(k))) + "% of scores " + (if (k > 0) "above" else "below") +
                    " it, which by 68-95-99.7 is " + n(abs(k)) + " SD" + (if (abs(k) > 1) "s " else " ") + (if (k > 0) "above" else "below") +
                    " the mean: " + n(mu) + (if (k > 0) " + " else " $minus ") + n(abs(k * sd)) + " = " + n(mu + k * sd) + ".",
                (mu + k * sd).toDouble(), listOf((mu - k * sd).toDouble(), (mu + 3 * sd).toDouble(), (mu - 3 * sd).toDouble(),
                    (mu + (if (k > 0) 1 else -1) * (3 - abs(k)) * sd).toDouble(), mu.toDouble()))
        }
        else -> {
            val triples = listOf(listOf(3, 4, 5), listOf(5, 12, 13), listOf(8, 15, 17), listOf(7, 24, 25))
            val t = int(0, 3)
            val scale = if (t == 0) int(1, 3) else 1
            val z = int(1, 2)
            val above = chance(0.5)
            val mx = int(-10, 10)
            val a = scale * triples[t][0]
            val b = scale * triples[t][1]
            val c = scale * triples[t][2]
            val total = if (above) z * c else -z * c
            val my = total - mx
            val p = if (above) 100 - ruleTail(z) else ruleTail(z)
            numeric(cat, "X is normal with mean " + n(mx) + " and SD " + n(a) + "; Y is normal with mean " + n(my) + " and SD " + n(b) +
                "; they are independent. About what is P(X + Y > 0)?",
                "X + Y is normal with mean " + n(total) + " and SD " + root + "(" + n(a) + squared + " + " + n(b) + squared + ") = " +
                    n(c) + ". So 0 is " + n(z) + " SD" + (if (z > 1) "s " else " ") + (if (above) "below" else "above") +
                    " the mean, and by 68-95-99.7 the chance of landing above it is about " + n(p) + "%.",
                p, listOf(16.0, 2.5, 84.0, 97.5, 50.0, 5.0, 32.0, 68.0), percentStyle(0.01, 5.0))
        }
    }
}

private fun Draws.distributions(variant: Int): StatsQuestion {
    val cat = 5
    return when (variant) {
        0 -> {
            val trials = 10 * int(2, 20)
            val p10 = int(1, 9)
            val askMean = chance(0.5)
            val p = p10 / 10.0
            val mean = trials * p
            val v = trials * p * (1 - p)
            numeric(cat, "X is binomial: " + n(trials) + " trials, each a success with probability " + n(p) + ". What is the " +
                (if (askMean) "mean" else "variance") + " of X?",
                if (askMean) "The mean of a binomial is np = " + n(trials) + " $times " + n(p) + " = " + n(mean) + "."
                else "The variance of a binomial is np(1 $minus p) = " + n(trials) + " $times " + n(p) + " $times " + n(1 - p) + " = " + n(v) + ".",
                if (askMean) mean else v, listOf(mean, v, sqrt(v), trials * p * p, trials * (1 - p), p * (1 - p)))
        }
        1 -> {
            val lambdas = listOf(4, 9, 16, 25, 36, 49)
            val lambda = lambdas[int(0, 5)]
            val askSd = chance(0.5)
            val rt = sqrt(lambda.toDouble())
            numeric(cat, "The number of trades in a minute is Poisson with mean " + n(lambda) + ". What is its " +
                (if (askSd) "standard deviation" else "variance") + "?",
                "A Poisson's variance equals its mean, " + n(lambda) + if (askSd) ", so its SD is " + root + n(lambda) + " = " + n(rt) + "." else ".",
                if (askSd) rt else lambda.toDouble(), listOf(lambda.toDouble(), rt, (lambda * lambda).toDouble(), lambda / 2.0))
        }
        2 -> {
            val widths = listOf(6, 12, 18)
            val w = widths[int(0, 2)]
            val a = int(-5, 20)
            val b = a + w
            val v = w * w / 12.0
            numeric(cat, "X is uniformly distributed on the continuous interval [" + n(a) + ", " + n(b) + "]. What is its variance?",
                "A uniform on [a, b] has variance (b $minus a)" + squared + " / 12 = " + n(w) + squared + " / 12 = " + n(w * w) +
                    " / 12 = " + n(v) + ".",
                v, listOf(w / 12.0, w * w / 4.0, w / sqrt(12.0), (a + b) / 2.0), StatsStyle(allowNegative = true))
        }
        3 -> {
            val rates = listOf(2, 3, 4, 5, 6, 10, 12)
            val waits = listOf(5, 10, 15, 20)
            val rate = rates[int(0, 6)]
            val already = chance(0.5)
            val waited = if (already) waits[int(0, 3)] else 0
            val mean = 60.0 / rate
            numeric(cat, "Buses arrive as a Poisson process, " + n(rate) + " an hour on average. " +
                if (already) "You have already waited " + n(waited) + " minutes. How many more minutes do you expect to wait?"
                else "You have just got to the stop. How many minutes do you expect to wait?",
                "The gaps are exponential with mean 1 / rate = 60 / " + n(rate) + " = " + n(mean) + " minutes. " +
                    if (already) "The exponential is memoryless: the time already waited changes nothing."
                    else "That is the expected wait from any moment.",
                mean, listOf(mean - waited, mean + waited, 30.0 / rate, rate.toDouble(), 120.0 / rate))
        }
        else -> {
            val sides = listOf(4, 6, 8, 10, 12, 20)
            val k = sides[int(0, 5)]
            val failures = chance(0.4)
            numeric(cat, "You roll a fair " + n(k) + "-sided die until it shows a 1. What is the expected number of " +
                if (failures) "rolls before the first 1 (not counting it)?" else "rolls, counting the last one?",
                "The number of rolls is geometric with p = 1/" + n(k) + ", so it averages 1/p = " + n(k) + " rolls" +
                    if (failures) "; take off the successful one: " + n(k - 1) + "." else ".",
                (if (failures) k - 1 else k).toDouble(),
                listOf((k - 1).toDouble(), k.toDouble(), (k + 1).toDouble(), k / 2.0, (k * k).toDouble()))
        }
    }
}

private fun Draws.sampling(variant: Int): StatsQuestion {
    val cat = 6
    return when (variant) {
        0 -> {
            val sizes = listOf(16, 25, 36, 64, 100, 400)
            val sigma = int(2, 30)
            val size = sizes[int(0, 5)]
            val rt = sqrt(size.toDouble())
            numeric(cat, "A random sample of " + n(size) + " comes from a normal population with SD " + n(sigma) +
                ". Find the half-width of a 95% confidence interval for the mean. Use 2 for 1.96 and round to two decimal places.",
                "The half-width is about twice the standard error. Round only at the end: 2 $times " + n(sigma) + " / " + root +
                    n(size) + " $about " + n(2 * sigma / rt) + ".",
                2 * sigma / rt, listOf(sigma / rt, 2.0 * sigma / size, 2.0 * sigma, 4 * sigma / rt))
        }
        1 -> {
            val m = int(2, 10)
            val h = int(1, 5)
            val sigma = m * h / 2.0
            numeric(cat, "Measurements have standard deviation " + n(sigma) + ". How many do you need for a 95% confidence interval of " +
                "±" + n(h) + " around the mean? (Use 2 for 1.96.)",
                "You need 2 $times " + n(sigma) + " / " + root + "n = " + n(h) + ", so " + root + "n = " + n(2 * sigma) + " / " + n(h) +
                    " = " + n(m) + " and n = " + n(m * m) + ".",
                (m * m).toDouble(), listOf(m.toDouble(), 2.0 * m * m, m * m / 4.0, 4.0 * m * m, m * m / 2.0))
        }
        2 -> {
            val n0 = 10 * int(5, 40)
            val f = int(2, 3)
            numeric(cat, "A poll of " + n(n0) + " people gives a 95% confidence interval. How many people would make the interval " +
                (if (f == 2) "half" else "a third") + " as wide?",
                "The width shrinks like 1/" + root + "n, so to divide it by " + n(f) + " you need " + n(f) + squared + " = " + n(f * f) +
                    " times as many: " + n(f * f * n0) + ".",
                (f * f * n0).toDouble(), listOf((f * n0).toDouble(), cRound(sqrt(f.toDouble()) * n0), n0.toDouble() / f, 2.0 * f * n0),
                StatsStyle(grid = 1.0, step = n0.toDouble()))
        }
        3 -> {
            val polls = listOf(50 to 100, 50 to 400, 50 to 64, 20 to 100, 80 to 100, 10 to 100, 90 to 100, 20 to 400, 10 to 900, 40 to 600)
            val (pc, size) = polls[int(0, 9)]
            val p = pc / 100.0
            val se = 100 * sqrt(p * (1 - p) / size)
            numeric(cat, "In a poll of " + n(size) + " people, " + n(pc) + "% say yes. What is the standard error of that percentage?",
                "In percentage points, SE = " + root + "(p(100 $minus p) / n) = " + root + "(" + n(pc) + " $times " + n(100 - pc) + " / " +
                    n(size) + ") = " + n(se) + ".",
                se, listOf(2 * se, se / 2, 100 * sqrt(p / size), 100 * p * (1 - p) / sqrt(size.toDouble())), percentStyle(0.01, 0.5))
        }
        else -> {
            val flips = listOf(100, 400, 900, 2500)
            val size = flips[int(0, 3)]
            val sd = (cLround(sqrt(size.toDouble())) / 2).toInt()
            var z2 = int(2, 6)
            while ((z2 * sd) % 2 != 0) z2 = int(2, 6)
            val heads = size / 2 + z2 * sd / 2
            val z = z2 / 2.0
            numeric(cat, "You flip a coin " + n(size) + " times and get " + n(heads) +
                " heads. How many standard deviations is that above what a fair coin would average?",
                "A fair coin averages " + n(size / 2) + " heads with SD " + root + "(n/4) = " + root + n(size / 4) + " = " + n(sd) + ". " +
                    n(heads) + " is " + n(heads - size / 2) + " above, so z = " + n(heads - size / 2) + " / " + n(sd) + " = " + n(z) + ".",
                z, listOf((heads - size / 2.0) / sqrt(size.toDouble()), 2 * z, z / 2, z * z, (heads - size / 2.0) / (size / 4.0)),
                StatsStyle(step = 0.5))
        }
    }
}

private fun Draws.tradingStats(variant: Int): StatsQuestion {
    val cat = 7
    return when (variant) {
        0 -> {
            val d = int(5, 30) / 10.0
            numeric(cat, "A stock's daily volatility is " + n(d) + "%. Roughly what is its annual volatility? (Use ${root}252 $about 16.)",
                "Volatility grows with the square root of time: " + n(d) + "% $times ${root}252 $about " + n(d) + " $times 16 = " + n(16 * d) + "%.",
                16 * d, listOf(252 * d, 12 * d, d * sqrt(12.0), 7.2 * d), percentStyle(0.1, 2.0))
        }
        1 -> {
            val a = 8 * int(1, 10)
            numeric(cat, "A stock's annual volatility is " + n(a) + "%. Roughly what is its daily volatility? (Use ${root}252 $about 16.)",
                "Divide by the square root of the number of trading days: " + n(a) + "% / 16 = " + n(a / 16.0) + "%.",
                a / 16.0, listOf(a / 252.0, a / 12.0, a / sqrt(12.0), a / 4.0, a / 8.0), percentStyle(0.01, 0.5))
        }
        2 -> {
            val s = int(1, 20) / 100.0
            numeric(cat, "A strategy's daily Sharpe ratio is " + n(s) + ". Roughly what is its annual Sharpe ratio? (252 trading days; " +
                "${root}252 $about 16.)",
                "The mean grows with time and the SD with its square root, so the Sharpe ratio scales by ${root}252 $about 16: " +
                    n(s) + " $times 16 = " + n(16 * s) + ".",
                16 * s, listOf(252 * s, s, 12 * s, 4 * s), StatsStyle(step = 0.1))
        }
        3 -> {
            val d = int(5, 30) / 10.0
            numeric(cat, "Daily volatility is " + n(d) + "%. Roughly what is the weekly volatility? (Five trading days; ${root}5 $about 2.24.)",
                "Scale by the square root of the number of days: " + n(d) + "% $times ${root}5 $about " + n(d) + " $times 2.24 = " +
                    n(cRound(224 * d) / 100) + "%.",
                2.24 * d, listOf(5 * d, sqrt(7.0) * d, d, 7 * d), percentStyle(0.01, 0.5))
        }
        4 -> {
            val prices = listOf(40, 50, 80, 100, 120, 150, 200)
            val vols = listOf(12, 18, 24, 30, 36, 48)
            val price = prices[int(0, 6)]
            val vol = vols[int(0, 5)]
            val annual = price * vol / 100.0
            val month = annual / sqrt(12.0)
            numeric(cat, "A stock at $" + n(price) + " has annual volatility " + n(vol) +
                "%. About how many dollars is a one-standard-deviation move over a month, to one decimal place? (A month is 1/12 of a year; " +
                "${root}12 $about 3.46.)",
                "A year's 1-SD move is " + n(vol) + "% of $" + n(price) + " = $" + n(annual) + ". Over a month divide by " + root + "12: " +
                    n(annual) + " / 3.46 $about $" + n(cRound(month * 10) / 10) + ".",
                month, listOf(annual / 12, annual, annual / sqrt(52.0), annual / 16), StatsStyle(grid = 0.1, step = 0.5))
        }
        5 -> {
            val k = int(1, 3)
            numeric(cat, "A strategy's yearly returns are normal with an annual Sharpe ratio of " + n(k) +
                " (mean return / SD). About how often does it have a losing year?",
                "A loss means a return more than " + n(k) + " SD" + (if (k > 1) "s" else "") + " below the mean. By 68-95-99.7 that is about " +
                    n(ruleTail(k)) + "% of years.",
                ruleTail(k), listOf(16.0, 2.5, 0.15, 32.0, 5.0, 50.0, 84.0), percentStyle(0.01, 5.0))
        }
        else -> when (int(0, 2)) {
            0 -> textChoices(cat, "X and Y have zero correlation. Which is true?",
                "Correlation only measures straight-line dependence. If X is standard normal and Y = X" + squared +
                    ", Y depends on X completely, yet their correlation is zero.",
                "They can still be dependent", listOf("They must be independent", "One of them must be constant",
                    "Their covariance is positive", "Var(X + Y) > Var(X) + Var(Y)", "Y can't be a function of X"))
            1 -> textChoices(cat, "X and Y are independent with finite, positive variances. Which statement must be true?",
                "Independence means E[XY] = E[X]E[Y], so the covariance, and with it the correlation, is zero. The converse fails.",
                "Their correlation is zero", listOf("Their correlation could be anything", "Var(X $minus Y) = Var(X) $minus Var(Y)",
                    "E[XY] = E[X] + E[Y]", "Their covariance is 1", "Var(X + Y) = Var(X) + Var(Y) + 2"))
            else -> textChoices(cat, "X is standard normal and Y = X" + squared + ". What is corr(X, Y)?",
                "Cov(X, X" + squared + ") = E[X³] $minus E[X]E[X" + squared +
                    "] = 0 because X is symmetric. So the correlation is 0, although Y is a function of X.",
                "0", listOf("1", minus + "1", "0.5", "It is undefined", root + "2 / 2"))
        }
    }
}

internal fun Draws.statsQuestion(category: Int, variant: Int = int(0, statsVariantCount(category) - 1)): StatsQuestion {
    val q = when (category) {
        0 -> centre(variant)
        1 -> spread(variant)
        2 -> combining(variant)
        3 -> regression(variant)
        4 -> normal(variant)
        5 -> distributions(variant)
        6 -> sampling(variant)
        else -> tradingStats(variant)
    }
    return q.withVariant(variant)
}

// 30% tier 1, 40% tier 2, the rest tier 3; no template or text twice while there are spares.
@JsExport
fun statsPaper(stream: PracticeRandom, count0: Int = 20): Array<StatsQuestion> {
    val rng = Draws(stream)
    val count = maxOf(0, count0)
    val first = cLround(count * 0.3).toInt()
    val second = cLround(count * 0.4).toInt()
    val sizes = listOf(first, second, count - first - second)
    val tiers = listOf(listOf(0, 1), listOf(2, 3, 4, 5), listOf(6, 7))
    val paper = mutableListOf<StatsQuestion>()
    val templates = mutableSetOf<Pair<Int, Int>>()
    val texts = mutableSetOf<String>()
    for (t in tiers.indices) {
        val cats = tiers[t].toMutableList()
        rng.shuffle(cats)
        val plan = MutableList(sizes[t]) { cats[it % cats.size] }
        rng.shuffle(plan)
        for (c in plan) {
            var q = rng.statsQuestion(c)
            var tries = 0
            while (tries < 20 && ((c to q.variant) in templates || q.text in texts)) {
                q = rng.statsQuestion(c)
                tries++
            }
            templates.add(c to q.variant)
            texts.add(q.text)
            paper.add(q)
        }
    }
    return paper.toTypedArray()
}
