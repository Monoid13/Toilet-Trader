@file:OptIn(ExperimentalJsExport::class)

import kotlin.math.cbrt
import kotlin.math.exp
import kotlin.math.ln
import kotlin.math.log10
import kotlin.math.pow
import kotlin.math.sqrt

// Fermi Markets: quote a bid and an ask on an unknown positive quantity, aiming
// at an honest 80% range. Scored in log10 space: the width in decades plus ten
// times each decade the truth falls outside, 0 at a penalty of 3 or more.
@JsExport
class FermiQuestion internal constructor(
    val category: String, val prompt: String, val unit: String, val truth: Double,
    val explanation: String, val computed: Boolean, val tier: Int, val kind: Int = 0
) {
    internal fun withKind(k: Int) = FermiQuestion(category, prompt, unit, truth, explanation, computed, tier, k)
}

internal const val fermiQuestions = 10
internal const val fermiShotSeconds = 60

private class Fact(val category: String, val prompt: String, val unit: String, val truth: Double, val note: String)

private val factBank = listOf(
    Fact("Earth & space", "Mean distance from the Earth to the Moon", "km", 384400.0, "About 30 Earth diameters"),
    Fact("Earth & space", "Mean distance from the Earth to the Sun, 1 astronomical unit", "km", 149600000.0, "149.6 million km"),
    Fact("Earth & space", "Speed of light in a vacuum", "km per second", 299792.0, "299,792,458 m/s exactly"),
    Fact("Earth & space", "Time for sunlight to reach the Earth", "seconds", 499.0, "1 AU ÷ c ≈ 8 min 19 s"),
    Fact("Earth & space", "Earth's circumference at the equator", "km", 40075.0,
        "The metre was once defined as 1/10,000,000 of pole-to-equator"),
    Fact("Earth & space", "Earth's mean radius", "km", 6371.0, ""),
    Fact("Earth & space", "Mean diameter of the Moon", "km", 3474.0, "About 27% of Earth's"),
    Fact("Earth & space", "Earth's average orbital speed around the Sun", "km per second", 29.8, "2π × 1 AU ÷ 1 year"),
    Fact("Earth & space", "One light-year", "km", 9461000000000.0, "c × seconds in a year ≈ 3×10^5 × 3.16×10^7"),
    Fact("Earth & space", "Diameter of the Sun as a multiple of Earth's", "times", 109.0, ""),
    Fact("Earth & space", "Mass of the Earth as a multiple of the Moon's", "times", 81.3, ""),
    Fact("Earth & space", "Time for Jupiter to orbit the Sun", "Earth years", 11.86, ""),
    Fact("Earth & space", "Synodic month, new moon to new moon", "days", 29.53, ""),
    Fact("Earth & space", "Tilt of Earth's axis", "degrees", 23.44, ""),
    Fact("Science", "Speed of sound in dry air at 20 °C", "metres per second", 343.0, "About 1 km in 3 s"),
    Fact("Science", "Standard gravity at Earth's surface", "m/s²", 9.80665, "Usually rounded to 9.81"),
    Fact("Science", "Chemical elements in the periodic table (named as of 2016)", "elements", 118.0, ""),
    Fact("Science", "Atomic number of gold", "protons", 79.0, ""),
    Fact("Science", "Density of gold", "grams per cubic centimetre", 19.32, "About 19× water"),
    Fact("Science", "Melting point of pure iron", "°C", 1538.0, ""),
    Fact("Science", "Boiling point of water at 1 atmosphere", "kelvin", 373.15, "100 °C + 273.15"),
    Fact("Human body", "Bones in an adult human skeleton", "bones", 206.0, ""),
    Fact("Human body", "Teeth in a full adult set, including wisdom teeth", "teeth", 32.0, ""),
    Fact("Human body", "Chromosomes in a typical human body cell", "chromosomes", 46.0, "23 pairs"),
    Fact("Places & records", "Height of Mount Everest, 2020 survey", "metres", 8849.0, ""),
    Fact("Places & records", "Official height of the Burj Khalifa", "metres", 828.0, ""),
    Fact("Places & records", "Floors in the Empire State Building", "floors", 102.0, ""),
    Fact("Places & records", "Length of the Channel Tunnel", "km", 50.45, ""),
    Fact("Places & records", "Length of a marathon", "km", 42.195, "26.2 miles"),
    Fact("Places & records", "Keys on a standard modern piano", "keys", 88.0, ""),
    Fact("Places & records", "Member states of the United Nations (since 2011)", "states", 193.0, ""),
    Fact("Places & records", "US resident population in the 2020 census", "people", 331449281.0, ""),
    Fact("Markets", "Trading days in a year, the usual volatility convention", "days", 252.0, "√252 ≈ 15.9"),
    Fact("Markets", "Minutes in the regular NYSE session, 9:30 to 16:00 ET", "minutes", 390.0, "6.5 hours"),
    Fact("Markets & misc", "Coloured stickers on a standard 3×3×3 Rubik's cube", "stickers", 54.0, "6 faces × 9"),
    Fact("Markets & misc", "Mass of a US 5-cent coin, the nickel", "grams", 5.0, ""),
    Fact("Markets & misc", "Different first moves White can make in chess", "moves", 20.0, "16 pawn moves and 4 knight moves"),
    Fact("Markets & misc", "Squares of any size on an 8×8 chessboard", "squares", 204.0, "1² + 2² + ... + 8²"),
    Fact("Markets & misc", "Pounds in a kilogram", "pounds", 2.20462, "A pound is exactly 0.45359237 kg"),
    Fact("Places & records", "Height of the Statue of Liberty, ground to torch", "metres", 93.0, "About 305 feet"),
    Fact("Science", "Boiling point of water at 1 atmosphere, in Fahrenheit", "°F", 212.0, "Water freezes at 32 °F"),
    Fact("Places & records", "Height of Mount Kilimanjaro", "metres", 5895.0, "Africa's highest mountain"),
    Fact("Markets & misc", "One mile in kilometres", "km", 1.609344, "Exact by definition"),
    Fact("Markets & misc", "Feet in a mile", "feet", 5280.0, ""),
)

internal val fermiFacts: List<FermiQuestion> =
    factBank.map { FermiQuestion(it.category, it.prompt, it.unit, it.truth, it.note, false, 0) }

private val computedKinds = intArrayOf(10, 11, 12)
internal fun fermiComputedKindCount(tier: Int) = computedKinds[tier.coerceIn(1, 3) - 1]

internal fun fermiChoose(n: Int, k0: Int): Double {
    if (k0 < 0 || k0 > n) return 0.0
    val k = minOf(k0, n - k0)
    var c = 1.0
    for (i in 1..k) c = c * (n - k + i) / i
    return cRound(c)
}

internal fun fermiFactorial(n: Int): Double {
    var f = 1.0
    for (i in 2..n) f *= i
    return f
}

internal fun couponCollector(n: Int): Double {
    var h = 0.0
    for (i in 1..n) h += 1.0 / i
    return n * h
}

// Conway: the sum of 2^k over each k where the k-letter prefix equals the suffix.
internal fun expectedTossesForPattern(pattern: String): Double {
    var total = 0.0
    val n = pattern.length
    for (k in 1..n) if (pattern.substring(0, k) == pattern.substring(n - k)) total += 2.0.pow(k)
    return total
}

private fun twoFigures(v: Double): Double {
    if (v <= 0) return v
    var scale = 1.0
    while (v / scale >= 100) scale *= 10
    return cRound(v / scale) * scale
}

private fun article(n: Int) = if (n == 8 || n == 11 || n == 18) "an" else "a"
private fun fixed(v: Double, d: Int) = roundedFixed(v, d)
private fun full(v: Double) = formatFull(v)

private fun arrangements(word: String): Pair<Double, String> {
    val n = IntArray(26)
    for (c in word) if (c in 'A'..'Z') n[c - 'A']++
    var t = fermiFactorial(word.length)
    var text = ""
    for (i in 0 until 26) {
        t /= fermiFactorial(n[i])
        if (n[i] > 1) text += (if (text.isEmpty()) "" else ", ") + ('A' + i) + " ×" + n[i]
    }
    return t to text
}

private fun make(category: String, prompt: String, unit: String, truth: Double, explanation: String, tier: Int) =
    FermiQuestion(category, prompt, unit, truth, explanation, true, tier)

private fun Draws.computed(tier: Int, kind: Int): FermiQuestion {
    if (tier <= 1) return when (kind) {
        0 -> {
            val n = int(2, 30)
            make("Time", "Seconds in $n days", "seconds", 86400.0 * n,
                "A day has 86,400 seconds (about 10⁵), so $n × 86,400 = " + full(86400.0 * n) + ".", 1)
        }
        1 -> {
            val n = int(2, 52)
            make("Time", "Minutes in $n weeks", "minutes", 10080.0 * n,
                "A week has 60 × 24 × 7 = 10,080 minutes (about 10⁴), so $n × 10,080 = " + full(10080.0 * n) + ".", 1)
        }
        2 -> {
            val n = int(2, 50)
            make("Time", "Hours in $n years of 365 days", "hours", 8760.0 * n,
                "A year has 24 × 365 = 8,760 hours (about 10⁴), so $n × 8,760 = " + full(8760.0 * n) + ".", 1)
        }
        3 -> {
            val a = int(11, 99)
            val b = int(11, 99)
            val c = int(11, 99)
            val t = a.toDouble() * b * c
            fun round1(v: Int) = cLround(v / 10.0).toInt() * 10
            val rough = round1(a).toDouble() * round1(b) * round1(c)
            make("Products", "$a × $b × $c", "", t,
                "Round each to the nearest ten: ${round1(a)} × ${round1(b)} × ${round1(c)} = " + full(rough) +
                    ". Exactly $a × $b = " + full(a.toDouble() * b) + ", × $c = " + full(t) + ".", 1)
        }
        4 -> {
            val n = int(16, 40)
            val q = n / 10
            val r = n % 10
            val t = 2.0.pow(n)
            val split = if (r == 0) "(2¹⁰)" + superscript(q) + " ≈ 10" + superscript(3 * q)
            else "2" + superscript(r) + " × 2" + superscript(10 * q) + " ≈ " + (1 shl r) + " × 10" + superscript(3 * q)
            make("Powers & roots", "2" + superscript(n), "", t,
                "2¹⁰ = 1,024 ≈ 1,000, so 2" + superscript(n) + " = " + split + ". Exactly " + full(t) +
                    " (each 1,024 adds 2.4%).", 1)
        }
        5 -> {
            val n = int(2, 40)
            val t = 31536000.0 * n
            make("Time", "Seconds in $n years of 365 days", "seconds", t,
                "A year of 365 days has 31,536,000 seconds (about π × 10⁷), so $n × 31,536,000 = " + full(t) + ".", 1)
        }
        6 -> {
            val days = int(2, 30)
            val rate = int(60, 80)
            val t = rate * 1440.0 * days
            make("Time", "Heartbeats in $days days at $rate beats a minute", "beats", t,
                "A day has 1,440 minutes: $rate × 1,440 × $days = " + full(t) + ".", 1)
        }
        7 -> {
            var a = int(101, 999)
            while (a % 10 == 0) a = int(101, 999)
            var b = int(101, 999)
            while (b % 10 == 0) b = int(101, 999)
            val t = a.toDouble() * b
            val ra = twoFigures(a.toDouble())
            val rb = twoFigures(b.toDouble())
            make("Products", "$a × $b", "", t,
                "To two figures: " + full(ra) + " × " + full(rb) + " = " + full(ra * rb) + ". Exactly " + full(t) + ".", 1)
        }
        8 -> {
            val n = int(13, 97)
            val t = 1e6 / n
            make("Products", "1,000,000 ÷ $n", "", t,
                "1,000,000 ÷ $n: 1,000,000 ÷ " + full(twoFigures(n.toDouble())) + " ≈ " +
                    full(cRound(1e6 / twoFigures(n.toDouble()))) + ". Exactly " + full(t) + ".", 1)
        }
        else -> {
            val km = int(2, 42)
            val t = km * 1000.0 / 0.75
            make("Time", "Steps to walk $km km at 0.75 m a step", "steps", t,
                "1,000 ÷ 0.75 ≈ 1,333 steps a kilometre, so $km × 1,333 ≈ " + full(t) + ".", 1)
        }
    }
    if (tier == 2) return when (kind) {
        0 -> {
            val n = int(8, 16)
            make("Counting", "$n!", "", fermiFactorial(n),
                "Anchor: 10! = 3,628,800 ≈ 3.6 million; each step multiplies by the next number. $n! = " +
                    full(fermiFactorial(n)) + ".", 2)
        }
        1 -> {
            val picks = listOf(
                Triple(52, 5, "Five-card poker hands from a 52-card deck"), Triple(52, 2, "Two-card starting hands from a 52-card deck"),
                Triple(52, 3, "Three-card hands from a 52-card deck"), Triple(49, 6, "Lottery tickets choosing 6 numbers from 49"),
                Triple(40, 20, "Ways to choose 20 of 40 people"), Triple(30, 15, "Ways to choose 15 of 30 people"),
                Triple(20, 10, "Ways to choose 10 of 20 people"), Triple(100, 3, "Ways to choose 3 of 100 people"),
                Triple(36, 6, "Ways to choose 6 numbers from 36"))
            val (n, k, what) = pick(picks)
            val t = fermiChoose(n, k)
            var top = ""
            for (i in 0 until minOf(k, 3)) top += (if (i > 0) " × " else "") + (n - i)
            if (k > 3) top += " × …"
            make("Counting", "$what, C($n, $k)", "ways", t,
                "C(n, k) = n × (n − 1) × … ÷ k!: $top ÷ $k! = " + full(t) + ".", 2)
        }
        2 -> {
            val n = int(10, 29)
            val t = 3.0.pow(n)
            make("Powers & roots", "3" + superscript(n), "", t,
                "log₁₀ 3 ≈ 0.477, so 3" + superscript(n) + " ≈ 10 to the " + fixed(0.4771 * n, 2) +
                    " (3⁵ = 243, 3¹⁰ ≈ 59,000). Exactly " + full(t) + ".", 2)
        }
        3 -> {
            val n = int(5, 16)
            val t = 7.0.pow(n)
            make("Powers & roots", "7" + superscript(n), "", t,
                "7² = 49 ≈ 50, or log₁₀ 7 ≈ 0.845, so 7" + superscript(n) + " ≈ 10 to the " + fixed(0.8451 * n, 2) +
                    ". Exactly " + full(t) + ".", 2)
        }
        4 -> {
            val digits = int(6, 10)
            val lo = 10.0.pow(digits - 1).toLong()
            val n = long(lo, lo * 10 - 1)
            val t = sqrt(n.toDouble())
            make("Powers & roots", "√" + commas(n), "", t,
                "Pair the digits from the right: " + article(digits) + " $digits-digit number has a square root with " +
                    (digits + 1) / 2 + " digits before the point. √" + commas(n) + " ≈ " + full(t) + ".", 2)
        }
        5 -> {
            val digits = int(7, 12)
            val lo = 10.0.pow(digits - 1).toLong()
            val n = long(lo, lo * 10 - 1)
            val t = cbrt(n.toDouble())
            make("Powers & roots", "∛" + commas(n), "", t,
                "Group the digits in threes from the right: " + article(digits) + " $digits-digit number has a cube root with " +
                    (digits + 2) / 3 + " digits before the point. ∛" + commas(n) + " ≈ " + full(t) + ".", 2)
        }
        6 -> {
            val n = int(8, 40)
            val t = n.toDouble() * (n - 1) * (n - 2)
            make("Counting", "Ways to award gold, silver and bronze among $n runners", "ways", t,
                "$n for gold, ${n - 1} for silver, ${n - 2} for bronze: " + full(t) + ".", 2)
        }
        7 -> {
            val word = pick(listOf("MISSISSIPPI", "BANANA", "STATISTICS", "BOOKKEEPER", "PEPPER",
                "ARRANGEMENT", "COMMITTEE", "PROBABILITY"))
            val (t, counts) = arrangements(word)
            make("Counting", "Different arrangements of the letters of $word", "arrangements", t,
                "${word.length}! divided by the factorial of each repeat ($counts): " + full(t) + ".", 2)
        }
        8 -> {
            val a = int(5, 15)
            val b = int(5, 15)
            val t = fermiChoose(a + b, a)
            make("Counting", "Shortest paths along the lines of a $a × $b grid, corner to opposite corner", "paths", t,
                "Every path is ${a + b} steps, $a of them across: C(${a + b}, $a) = " + full(t) + ".", 2)
        }
        9 -> {
            val bases = listOf(5, 6, 11, 12)
            val highest = listOf(20, 17, 13, 12)
            val i = int(0, 3)
            val base = bases[i]
            val n = int(5, highest[i])
            var t = 1.0
            repeat(n) { t *= base }
            val logs = listOf("0.699", "0.778", "1.041", "1.079")
            make("Powers & roots", "$base" + superscript(n), "", t,
                "log₁₀ $base ≈ ${logs[i]}, so about 10 to the " + fixed(log10(base.toDouble()) * n, 2) +
                    ". Exactly " + full(t) + ".", 2)
        }
        else -> {
            val n = int(50, 5000)
            val t = fermiChoose(n, 2)
            make("Counting", "Handshakes when each of " + commas(n.toLong()) + " people shakes hands with every other once",
                "handshakes", t,
                "C(" + commas(n.toLong()) + ", 2) = " + commas(n.toLong()) + " × " + commas(n - 1L) + " ÷ 2 = " + full(t) + ".", 2)
        }
    }
    return when (kind) {
        0 -> {
            val r = int(3, 12)
            val n = int(10, 40)
            val t = 1000.0 * (1.0 + r / 100.0).pow(n)
            make("Compounding & vol", "$1,000 invested at $r% a year for $n years, compounded yearly", "dollars", t,
                "Rule of 72: money doubles about every 72 ÷ $r = " + fixed(72.0 / r, 1) + " years, so $n years is about " +
                    fixed(n * r / 72.0, 1) + " doublings. Exactly 1,000 × " + fixed(1 + r / 100.0, 2) + superscript(n) +
                    " = " + full(t) + ".", 3)
        }
        1 -> {
            val r = int(2, 15)
            val t = ln(2.0) / ln(1.0 + r / 100.0)
            make("Compounding & vol", "Years for money to double at $r% a year, compounded yearly", "years", t,
                "Rule of 72: 72 ÷ $r ≈ " + fixed(72.0 / r, 2) + ". Exactly ln 2 ÷ ln " + fixed(1 + r / 100.0, 2) +
                    " = " + full(t) + ".", 3)
        }
        2 -> {
            val s = int(16, 80)
            val t = s / sqrt(252.0)
            make("Compounding & vol", "Daily volatility of a stock with $s% annual volatility", "% a day", t,
                "Volatility grows with the square root of time and a year has 252 trading days: $s ÷ √252 = " + full(t) +
                    " (√252 ≈ 15.9). A handy anchor: 16% a year ≈ 1% a day.", 3)
        }
        3 -> {
            val d = 0.5 * int(1, 8)
            val t = d * sqrt(252.0)
            make("Compounding & vol", "Annual volatility of a stock whose daily moves have a standard deviation of " +
                fixed(d, 1) + "%", "% a year", t,
                "Scale by the square root of the 252 trading days: " + fixed(d, 1) + " × √252 = " + full(t) +
                    " (√252 ≈ 15.9). 1% a day ≈ 16% a year.", 3)
        }
        4 -> {
            val n = int(5, 30)
            val t = exp(n.toDouble())
            make("Powers & roots", "e" + superscript(n), "", t,
                "ln 10 ≈ 2.303, so e" + superscript(n) + " = 10 to the $n ÷ 2.303 = 10 to the " + fixed(n / ln(10.0), 2) +
                    " (e³ ≈ 20, e⁷ ≈ 1,100). Exactly " + full(t) + ".", 3)
        }
        5 -> {
            val n = int(5, 15)
            val t = 2.0.pow(n + 1) - 2
            make("Expectations", "Expected tosses of a fair coin until $n heads in a row", "tosses", t,
                "For n heads in a row the expected wait is 2" + superscript(n + 1) + " − 2 (each extra head doubles it, " +
                    "plus 2): " + full(t) + ".", 3)
        }
        6 -> {
            val n = pick(listOf(6, 10, 20, 52, 100))
            val t = couponCollector(n)
            val prompt = when (n) {
                6 -> "Expected rolls of a fair die to see all six faces"
                52 -> "Expected draws from a shuffled deck, with replacement, to see all 52 cards"
                else -> "Expected random draws, with replacement, to see all of $n equally likely coupons"
            }
            make("Expectations", prompt, if (n == 6) "rolls" else "draws", t,
                "Coupon collector: n × (1 + 1/2 + … + 1/n) ≈ n × (ln n + 0.58) = $n × " +
                    fixed(ln(n.toDouble()) + 0.5772, 2) + " ≈ " + formatQuantity(n * (ln(n.toDouble()) + 0.5772)) +
                    ". Exactly " + full(t) + ".", 3)
        }
        7 -> {
            val r = int(3, 12)
            val n = int(10, 40)
            val t = 1000.0 * (1.0 + r / 1200.0).pow(12.0 * n)
            make("Compounding & vol", "$1,000 invested at $r% a year for $n years, compounded monthly", "dollars", t,
                "Monthly compounding is close to continuous: about 1,000 × e^(" + fixed(r / 100.0, 2) + " × $n) = " +
                    full(1000.0 * exp(r / 100.0 * n)) + ". Exactly 1,000 × (1 + " + fixed(r / 1200.0, 4) + ")" +
                    superscript(12 * n) + " = " + full(t) + ".", 3)
        }
        8 -> {
            val pattern = pick(listOf("HTHT", "HHTT", "HTTH", "HHHH", "HTHH", "HHHHH", "HTHTHT", "HHHHHH", "HHHHHHHH"))
            val t = expectedTossesForPattern(pattern)
            make("Expectations", "Expected tosses of a fair coin until $pattern first appears", "tosses", t,
                "Add 2^k for every k where the first k letters of $pattern equal its last k: " + full(t) + ".", 3)
        }
        9 -> {
            val n = pick(listOf(5, 21, 63))
            val vol = int(10, 80)
            val t = vol * sqrt(n / 252.0)
            val name = if (n == 5) "a week" else if (n == 21) "a month" else "three months"
            make("Compounding & vol", "Standard deviation of a stock's return over $name ($n trading days) at $vol% annual volatility",
                "%", t, "Scale by the square root of time: $vol × √($n/252) = " + full(t) + ".", 3)
        }
        10 -> {
            val flushes = 4 * fermiChoose(13, 5) - 40
            val hands = listOf("four of a kind" to 13.0 * 48, "a full house" to 13.0 * 4 * 12 * 6,
                "a flush (not a straight flush)" to 0.0, "a straight (not a straight flush)" to 10.0 * 1024 - 40,
                "three of a kind" to 13.0 * 4 * 66 * 16, "two pair" to 78.0 * 36 * 44)
            val (name, raw) = pick(hands)
            val count = if (raw > 0) raw else flushes
            val t = fermiChoose(52, 5) / count
            make("Expectations", "One in how many five-card hands is $name?", "hands", t,
                "There are 2,598,960 hands and " + full(count) + " of them are $name: 2,598,960 ÷ " + full(count) +
                    " = " + full(t) + ".", 3)
        }
        else -> {
            val m = pick(listOf(365, 1000, 10000, 1000000))
            var none = 1.0
            var n = 1
            while (none > 0.5) {
                none *= (m - n).toDouble() / m
                ++n
            }
            make("Expectations", "People needed for an even chance that two share a birthday, with " + commas(m.toLong()) +
                " equally likely days", "people", n.toDouble(),
                "The chance of no match falls below a half once n ≈ 1.18 × √" + commas(m.toLong()) + " = " +
                    full(cRound(1.1774 * sqrt(m.toDouble()))) + ". Exactly $n.", 3)
        }
    }
}

internal fun Draws.fermiComputed(tier: Int, kind: Int) = computed(tier.coerceIn(1, 3), kind).withKind(kind)
internal fun Draws.fermiComputed(tier: Int): FermiQuestion {
    val t = tier.coerceIn(1, 3)
    return fermiComputed(t, int(0, computedKinds[t - 1] - 1))
}

// Facts at positions 2, 4, 7 and 9; two different computed kinds of each tier elsewhere.
@JsExport
fun fermiPaper(stream: PracticeRandom): Array<FermiQuestion> {
    val rng = Draws(stream)
    val order = fermiFacts.indices.toMutableList()
    rng.shuffle(order)
    val computed = mutableListOf<FermiQuestion>()
    for (tier in 1..3) {
        val kinds = (0 until computedKinds[tier - 1]).toMutableList()
        rng.shuffle(kinds)
        computed.add(rng.fermiComputed(tier, kinds[0]))
        computed.add(rng.fermiComputed(tier, kinds[1]))
    }
    var fact = 0
    var next = 0
    return Array(fermiQuestions) {
        val position = it + 1
        if (position == 2 || position == 4 || position == 7 || position == 9) fermiFacts[order[fact++]] else computed[next++]
    }
}

@JsExport
class FermiScore internal constructor(val quoted: Boolean, val hit: Boolean, val widthDecades: Double,
                                      val missDecades: Double, val penalty: Double, val points: Int)

// Needs 0 < bid ≤ ask and truth > 0; a truth on the bid or the ask counts as inside.
@JsExport
fun scoreFermiQuote(bid: Double, ask: Double, truth: Double): FermiScore {
    if (!(bid > 0) || !(ask >= bid) || !(truth > 0) || !ask.isFinite()) return FermiScore(false, false, 0.0, 0.0, 0.0, 0)
    val width = log10(ask / bid)
    val miss = if (truth < bid) log10(bid / truth) else if (truth > ask) log10(truth / ask) else 0.0
    val penalty = width + (2.0 / 0.2) * miss
    return FermiScore(true, truth >= bid && truth <= ask, width, miss, penalty,
        cLround(100 * maxOf(0.0, 1.0 - penalty / 3.0)).toInt())
}

@JsExport
class FermiRound internal constructor(val question: FermiQuestion, val bid: Double, val ask: Double, val score: FermiScore)

@JsExport
class FermiGame(stream: PracticeRandom) {
    private val paper = fermiPaper(stream)
    val history = mutableListOf<FermiRound>()
    val round get() = history.size
    val total get() = paper.size
    val finished get() = round >= paper.size
    val current get() = paper[minOf(round, paper.size - 1)]
    val points get() = history.sumOf { it.score.points }
    val hits get() = history.count { it.score.hit }
    val quoted get() = history.count { it.score.quoted }

    // False, changing nothing, for an invalid market or once finished.
    fun quote(bid: Double, ask: Double): Boolean {
        if (finished || !bid.isFinite() || !ask.isFinite() || !(bid > 0) || !(ask >= bid)) return false
        history.add(FermiRound(current, bid, ask, scoreFermiQuote(bid, ask, current.truth)))
        return true
    }

    // The shot clock ran out: no quote, no points.
    fun timeout() {
        if (!finished) history.add(FermiRound(current, 0.0, 0.0, FermiScore(false, false, 0.0, 0.0, 0.0, 0)))
    }

    // Median of ask / bid over the quoted rounds; 0 when none were quoted.
    val medianWidthFactor: Double get() {
        val widths = history.filter { it.score.quoted }.map { it.ask / it.bid }.sorted()
        if (widths.isEmpty()) return 0.0
        val m = widths.size / 2
        return if (widths.size % 2 == 1) widths[m] else (widths[m - 1] + widths[m]) / 2
    }
}
