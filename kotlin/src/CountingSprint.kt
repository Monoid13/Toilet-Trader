@file:OptIn(ExperimentalJsExport::class)

import kotlin.math.abs

// Counting Sprint: combinatorics with exact whole-number answers, in three tiers.
@JsExport
class CountingQuestion internal constructor(val kind: Int, val tier: Int, internal val params: List<Int>,
                                            val text: String, internal val value: Long, val explanation: String) {
    val kindName get() = countingKindName(kind)
    val answer get() = formatCount(value)
}

internal const val countingKinds = 16

@JsExport
fun countingKindName(kind: Int) = listOf("Arrangements", "Ordered picks", "Combinations", "Pairs", "Two dice",
    "Repeated letters", "Round table", "Grid paths", "Stars and bars", "Inclusion-exclusion",
    "At least one", "Derangements", "No two adjacent", "Paths through a point", "Three dice", "Side by side")
    .getOrElse(kind) { "" }

internal fun countingKindTier(kind: Int) = if (kind < 5) 1 else if (kind < 10) 2 else 3

// 1234567 -> "1,234,567"
internal fun formatCount(value: Long): String {
    val digits = abs(value).toString()
    val out = StringBuilder()
    for (i in digits.indices) {
        if (i > 0 && (digits.length - i) % 3 == 0) out.append(',')
        out.append(digits[i])
    }
    return (if (value < 0) "−" else "") + out
}

private const val times = " × "
private const val divide = " ÷ "
private const val minus = " − "

private fun factorial(n: Int): Long {
    var f = 1L
    for (i in 2..n) f *= i
    return f
}

private fun choose(n: Int, k0: Int): Long {
    if (k0 < 0 || n < 0 || k0 > n) return 0
    val k = minOf(k0, n - k0)
    var c = 1L
    for (i in 1..k) c = c * (n - k + i) / i
    return c
}

private fun num(v: Long) = formatCount(v)
private fun falling(n: Int, k: Int) = (0 until k).joinToString(times) { (n - it).toString() }

private fun chooseWorking(n: Int, k: Int): String {
    val kk = minOf(k, n - k)
    val s = "C($n, $k) = "
    if (kk <= 1) return s + num(choose(n, k))
    return s + falling(n, kk) + divide + "$kk! = " + num(choose(n, k))
}

private fun derangements(n: Int): Long {
    if (n == 0) return 1
    if (n == 1) return 0
    var a = 1L
    var b = 0L
    for (i in 2..n) {
        val c = (i - 1) * (a + b)
        a = b
        b = c
    }
    return b
}

private fun gcd(a: Long, b: Long): Long {
    var x = a
    var y = b
    while (y != 0L) {
        val t = x % y
        x = y
        y = t
    }
    return x
}

private fun threeDiceWays(total: Int): Long {
    var ways = 0L
    for (a in 1..6) for (b in 1..6) for (c in 1..6) if (a + b + c == total) ways++
    return ways
}

private val repeatWords = listOf("LEVEL", "BANANA", "LETTER", "STREET", "COFFEE", "PEPPER",
    "TOFFEE", "BUBBLE", "ASSESS", "ARRAY", "MISSISSIPPI", "SUCCESS",
    "TATTOO", "ALABAMA", "CANNON", "GIGGLE", "PARALLEL", "BOOKKEEPER")

internal fun Draws.countingQuestion(kind: Int): CountingQuestion {
    var params = listOf<Int>()
    val answer: Long
    val text: String
    val explanation: String
    when (kind) {
        0 -> {
            val n = int(4, 7)
            params = listOf(n)
            answer = factorial(n)
            text = pick(listOf("In how many different orders can $n runners finish a race, with no ties?",
                "In how many ways can $n different books be arranged on a shelf?",
                "How many different orders are there to play $n songs, each once?",
                "In how many ways can $n people line up in a queue?"))
            explanation = "$n! = " + falling(n, n) + " = " + num(answer) + "."
        }
        1 -> {
            val n = int(6, 10)
            val k = int(2, 3)
            params = listOf(n, k)
            answer = factorial(n) / factorial(n - k)
            text = pick(listOf("In how many ways can the top $k places (in order) be filled from $n runners?",
                "A club of $n members picks $k officers for $k different posts. In how many ways can it do this?",
                "How many $k-letter codes can be made from $n different letters, using each letter at most once?",
                "$n horses run a race. How many different orders are there for the first $k to finish?"))
            explanation = "${n}P$k = " + falling(n, k) + " = " + num(answer) + ": any of $n first, then any of the " +
                "${n - 1} left, and so on."
        }
        2 -> {
            val n = int(6, 12)
            val k = int(2, 4)
            params = listOf(n, k)
            answer = choose(n, k)
            text = pick(listOf("How many ways are there to choose a committee of $k from $n people?",
                "A pizza place has $n toppings. How many different pizzas have exactly $k different toppings?",
                "In how many ways can you pick $k cards from $n different cards, if the order doesn't matter?",
                "A coach picks $k of $n players for a training squad. How many different squads are possible?"))
            explanation = chooseWorking(n, k) + ". Order doesn't matter, so divide the ordered picks by $k!."
        }
        3 -> {
            val variant = int(0, 1)
            val n = int(6, 20)
            params = listOf(n)
            if (variant == 0) {
                answer = choose(n, 2)
                text = pick(listOf("$n people meet and everyone shakes hands with everyone else once. How many handshakes are there?",
                    "$n teams play a league in which every team meets every other once. How many matches are played?",
                    "$n points lie on a circle. How many straight lines join two of them?"))
                explanation = "One per pair: C($n, 2) = $n" + times + (n - 1) + divide + "2 = " + num(answer) + "."
            } else {
                answer = n.toLong() * (n - 3) / 2
                text = "How many diagonals does a convex polygon with $n sides have?"
                explanation = "Each corner joins to ${n - 3} others that aren't neighbours, and each diagonal has two ends: " +
                    "$n" + times + (n - 3) + divide + "2 = " + num(answer) + "."
            }
        }
        4 -> {
            val s = int(3, 11)
            params = listOf(s)
            answer = (6 - abs(s - 7)).toLong()
            text = pick(listOf("Two dice are rolled. In how many of the 36 ordered outcomes is the total $s?",
                "A red die and a blue die are rolled. In how many of the 36 outcomes do they add up to $s?"))
            explanation = "Totals rise 1, 2, ... 6 ways up to 7, then fall: 6" + minus + "|$s" + minus + "7| = " + num(answer) + "."
        }
        5 -> {
            val word = pick(repeatWords)
            val counts = IntArray(26)
            for (c in word) counts[c - 'A']++
            var denominator = 1L
            var below = ""
            for (i in 0 until 26) if (counts[i] > 1) {
                denominator *= factorial(counts[i])
                below += (if (below.isEmpty()) "" else " ") + counts[i] + "!"
            }
            val n = word.length
            answer = factorial(n) / denominator
            text = "How many different arrangements are there of the letters of $word?"
            explanation = "$n letters, with repeats: $n!" + divide + "($below) = " + num(factorial(n)) + divide +
                num(denominator) + " = " + num(answer) + "."
        }
        6 -> {
            val n = int(4, 7)
            params = listOf(n)
            answer = factorial(n - 1)
            text = pick(listOf("In how many ways can $n people sit around a round table, if rotations of the same seating count as one?",
                "In how many ways can $n children stand in a ring for a game, if turning the whole ring round gives the same ring?",
                "In how many ways can $n guests be seated at a round dinner table, if only who sits next to whom on each side " +
                    "matters (rotations count as the same)?"))
            explanation = "Fix one person's seat, then arrange the rest: ($n" + minus + "1)! = ${n - 1}! = " + num(answer) + "."
        }
        7 -> {
            val a = int(2, 6)
            val b = int(2, 6)
            params = listOf(a, b)
            answer = choose(a + b, a)
            text = pick(listOf("Moving one step right or up at a time, how many shortest paths go from (0, 0) to ($a, $b)?",
                "A city has a grid of streets. You walk $a blocks east and $b blocks north, never going west or south. " +
                    "How many different routes are there?",
                "How many different strings can be made from $a letters R and $b letters U?"))
            explanation = "${a + b} steps, $a of them right: " + chooseWorking(a + b, a) + "."
        }
        8 -> {
            val variant = int(0, 1)
            val n = int(5, 10)
            val k = int(2, 4)
            params = listOf(n, k)
            if (variant == 0) {
                answer = choose(n + k - 1, k - 1)
                text = pick(listOf("In how many ways can $n identical sweets be shared among $k children, if some may get none?",
                    "In how many ways can $n identical coins be put into $k different boxes, if some boxes may stay empty?"))
                explanation = "Stars and bars: $n sweets and ${k - 1} dividers in a row, " + chooseWorking(n + k - 1, k - 1) + "."
            } else {
                answer = choose(n - 1, k - 1)
                text = pick(listOf("In how many ways can $n identical sweets be shared among $k children, if every child gets at least one?",
                    "In how many ways can $n identical coins be put into $k different boxes, if every box gets at least one?"))
                explanation = "Put ${k - 1} dividers in the ${n - 1} gaps between the sweets: " + chooseWorking(n - 1, k - 1) + "."
            }
        }
        9 -> {
            val top = pick(listOf(60, 100, 120, 200, 300, 360, 1000))
            val a = int(2, 7)
            var b = int(2, 7)
            while (b == a) b = int(2, 7)
            val l = a.toLong() / gcd(a.toLong(), b.toLong()) * b
            params = listOf(top, a, b)
            answer = top / a + top / b - top / l
            text = pick(listOf("How many of the whole numbers from 1 to $top are divisible by $a or by $b?",
                "Lockers are numbered 1 to $top. How many have a number that is a multiple of $a or a multiple of $b (or both)?"))
            explanation = "Inclusion-exclusion: ${top / a} + ${top / b}" + minus + (top / l) +
                " (divisible by both, i.e. by $l) = " + num(answer) + "."
        }
        10 -> {
            val m = int(4, 7)
            val w = int(3, 6)
            val k = int(3, 4)
            params = listOf(m, w, k)
            answer = choose(m + w, k) - choose(m, k)
            text = pick(listOf("A committee of $k is chosen from $m men and $w women. How many committees include at least one woman?",
                "A team of $k is picked from $m juniors and $w seniors. How many teams have at least one senior?",
                "A bag holds $m plain and $w striped marbles, all different. How many ways are there to take $k marbles " +
                    "that include at least one striped one?"))
            explanation = "All committees minus the all-men ones: C(${m + w}, $k)" + minus + "C($m, $k) = " +
                num(choose(m + w, k)) + minus + num(choose(m, k)) + " = " + num(answer) + "."
        }
        11 -> {
            val n = int(3, 6)
            params = listOf(n)
            answer = derangements(n)
            text = pick(listOf("$n people leave their hats at the door and get them back at random. In how many ways can " +
                "nobody get their own hat?",
                "$n letters are put into their $n addressed envelopes at random. In how many ways can every letter end up " +
                    "in a wrong envelope?",
                "$n friends draw names for a gift swap. In how many ways can the draw go so that nobody draws their own name?"))
            explanation = "Derangements: D(n) = (n" + minus + "1)(D(n" + minus + "1) + D(n" + minus +
                "2)), giving 1, 2, 9, 44, 265 for n = 2 to 6. D($n) = " + num(answer) + "."
        }
        12 -> {
            var n = int(6, 10)
            var k = int(2, 4)
            var tries = 0
            while (tries < 20 && n - k + 1 < k) {
                n = int(6, 10)
                k = int(2, 4)
                tries++
            }
            params = listOf(n, k)
            answer = choose(n - k + 1, k)
            text = pick(listOf("How many strings of $n bits have exactly $k ones, with no two ones next to each other?",
                "In how many ways can $k people sit in a row of $n seats so that no two of them sit side by side? " +
                    "(Only which seats are taken counts.)",
                "In how many ways can you pick $k of $n fence posts in a line to paint red, with no two red posts next to each other?"))
            explanation = "Lay out the ${n - k} zeros; the ones go in $k of the ${n - k + 1} gaps: " + chooseWorking(n - k + 1, k) + "."
        }
        13 -> {
            val a = int(3, 6)
            val b = int(3, 6)
            val p = int(1, a - 1)
            val r = int(1, b - 1)
            params = listOf(a, b, p, r)
            val first = choose(p + r, p)
            val second = choose(a + b - p - r, a - p)
            answer = first * second
            text = pick(listOf("Moving one step right or up at a time, how many shortest paths from (0, 0) to ($a, $b) " +
                "pass through ($p, $r)?",
                "On a grid of streets you walk $a blocks east and $b blocks north, never west or south, and stop for coffee " +
                    "at the corner $p east and $r north of the start. How many routes are there?"))
            explanation = "Paths to ($p, $r) times paths on from there: C(${p + r}, $p)" + times + "C(${a + b - p - r}, ${a - p}) = " +
                num(first) + times + num(second) + " = " + num(answer) + "."
        }
        14 -> {
            val s = int(5, 16)
            params = listOf(s)
            answer = threeDiceWays(s)
            text = pick(listOf("Three dice are rolled. In how many of the 216 ordered outcomes is the total $s?",
                "A red, a blue and a green die are rolled. In how many of the 216 outcomes do they add up to $s?"))
            explanation = "Count the ordered triples (or use C(t" + minus + "1, 2) for totals t up to 8, and symmetry " +
                "about 10.5 above): " + num(answer) + "."
        }
        else -> {
            val n = int(4, 7)
            params = listOf(n)
            answer = 2 * factorial(n - 1)
            text = pick(listOf("In how many ways can $n people stand in a row if two of them, Ann and Bob, must stand next to each other?",
                "In how many ways can $n different books go on a shelf if two of them, a dictionary and an atlas, must be side by side?",
                "$n runners line up in a row of lanes for a photo. In how many ways can they stand if the two twins insist on " +
                    "standing next to each other?"))
            explanation = "Glue Ann and Bob into one block: ($n" + minus + "1)! = " + num(factorial(n - 1)) +
                " rows, times 2 for their order = " + num(answer) + "."
        }
    }
    return CountingQuestion(kind, countingKindTier(kind), params, text, answer, explanation)
}

// A third of each tier, different kinds first, no repeated text where avoidable.
@JsExport
fun countingPaper(stream: PracticeRandom, count: Int = 15): Array<CountingQuestion> {
    val rng = Draws(stream)
    val paper = mutableListOf<CountingQuestion>()
    val seen = mutableSetOf<String>()
    val perTier = maxOf(1, count / 3)
    for (tier in 1..3) {
        val kinds = (0 until countingKinds).filter { countingKindTier(it) == tier }.toMutableList()
        rng.shuffle(kinds)
        val want = if (tier == 3) count - 2 * perTier else perTier
        for (i in 0 until want) {
            val kind = kinds[i % kinds.size]
            var q = rng.countingQuestion(kind)
            var tries = 0
            while (tries < 20 && q.text in seen) {
                q = rng.countingQuestion(kind)
                tries++
            }
            seen.add(q.text)
            paper.add(q)
        }
    }
    return paper.toTypedArray()
}
