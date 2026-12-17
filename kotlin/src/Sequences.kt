import kotlin.math.abs

internal class Series(val shown: List<Int>, val answer: Int, val rule: String, val difficulty: Int) {
    fun usable() = abs(answer) < 100000 && shown.all { abs(it) < 100000 } &&
        shown.zipWithNext().none { (a, b) -> a == b }
}

private fun terms(count: Int, rule: String, difficulty: Int = 2, term: (Int) -> Int) =
    Series(List(count, term), term(count), rule, difficulty)

private fun recurrence(start: List<Int>, count: Int, rule: String, difficulty: Int = 2,
                       next: List<Int>.() -> Int): Series {
    val all = start.toMutableList()
    while (all.size <= count) all.add(all.next())
    return Series(all.dropLast(1), all.last(), rule, difficulty)
}

private fun signedTerm(n: Int) = if (n < 0) "−${-n}" else "+$n"
private fun Draws.nonZero(lo: Int, hi: Int): Int {
    var n = int(lo, hi)
    while (n == 0) n = int(lo, hi)
    return n
}

private val sequencePrimes = listOf(2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37, 41, 43, 47)

internal fun Draws.series(kind: Int): Series = when (kind) {
    0 -> {
        val a = int(-20, 40)
        val d = nonZero(-9, 15)
        val s = nonZero(-4, 6)
        terms(6, "Differences grow by $s each step (start $d).", 1) { a + d * it + s * it * (it - 1) / 2 }
    }
    1 -> {
        val a = int(1, 9)
        val k = int(2, 3)
        val c = nonZero(-5, 7)
        recurrence(listOf(a), 6, "Each term is the previous × $k ${signedTerm(c)}.", 1) { last() * k + c }
    }
    2 -> recurrence(listOf(int(1, 12), int(1, 15)), 7, "Each term is the sum of the previous two.", 1) {
        last() + this[size - 2]
    }
    3 -> {
        val a = int(1, 50)
        val da = nonZero(-9, 12)
        val b = int(1, 50)
        val db = nonZero(-9, 12)
        terms(8, "Two sequences interleaved: odd places go ${signedTerm(da)}, even places go ${signedTerm(db)}.", 1) {
            if (it % 2 == 0) a + da * (it / 2) else b + db * (it / 2)
        }
    }
    4 -> {
        val a = int(1, 12)
        val add = nonZero(-6, 9)
        val mul = int(2, 3)
        recurrence(listOf(a), 7, "Alternately ${signedTerm(add)} and × $mul.") {
            if (size % 2 == 1) last() + add else last() * mul
        }
    }
    5 -> {
        val cubes = chance(0.35)
        val start = int(1, if (cubes) 4 else 9)
        val c = nonZero(-7, 7)
        val name = if (cubes) "Cubes" else "Squares"
        terms(6, "$name of $start, ${start + 1}, ... ${signedTerm(c)}.", if (cubes) 2 else 1) {
            val m = start + it
            (if (cubes) m * m * m else m * m) + c
        }
    }
    6 -> if (chance()) {
        val a = int(1, 30)
        val offset = int(0, 4)
        recurrence(listOf(a), 6, "Differences are consecutive primes, starting at ${sequencePrimes[offset]}.") {
            last() + sequencePrimes[offset + size - 1]
        }
    } else {
        val a = int(1, 30)
        val d = nonZero(-3, 5)
        val r = int(2, 3)
        recurrence(listOf(a), 6, "Differences multiply by $r (starting $d).") {
            last() + if (size == 1) d else (last() - this[size - 2]) * r
        }
    }
    7 -> recurrence(listOf(int(0, 5), int(1, 6), int(1, 8)), 7, "Each term is the sum of the previous three.") {
        takeLast(3).sum()
    }
    8 -> recurrence(listOf(int(1, 6)), 6, "Multiply by 1, 2, 3, ... then add 1.") { last() * size + 1 }
    9 -> {
        val a = int(1, 6)
        val r = int(2, 3)
        val b = int(10, 60)
        val d = nonZero(-8, 8)
        recurrence(listOf(a, b), 8, "Interleaved: odd places × $r, even places ${signedTerm(d)}.") {
            if (size % 2 == 0) this[size - 2] * r else this[size - 2] + d
        }
    }
    10 -> {
        val k = int(1, 5)
        val c = int(-5, 5)
        terms(6, "n(n + 1) ${signedTerm(c)} for n = $k, ${k + 1}, ...") { (it + k) * (it + k + 1) + c }
    }
    11 -> {
        val start = listOf(int(5, 20), int(5, 25))
        val k = int(1, 6)
        recurrence(start, 7, "Sum of the previous two, minus $k.") { last() + this[size - 2] - k }
    }
    12 -> {
        val a = int(1, 9)
        val r = pick(listOf(2, 3, 4, 5, -2, -3))
        val factor = if (r < 0) "(${signedTerm(r)})" else r.toString()
        recurrence(listOf(a), 6, "Each term is the previous × $factor.", 1) { last() * r }
    }
    13 -> {
        var start = int(1, 9)
        val r = int(2, 3)
        repeat(6) { start *= r }
        recurrence(listOf(start), 6, "Each term is the previous ÷ $r.", 1) { last() / r }
    }
    14 -> {
        val a = int(1, 9)
        val c = nonZero(-4, 5)
        val k = int(2, 3)
        recurrence(listOf(a), 6, "Each term is (the previous ${signedTerm(c)}) × $k.") { (last() + c) * k }
    }
    15 -> {
        val offset = int(0, 8)
        val m = int(1, 2)
        val c = int(-3, 3)
        val name = if (m == 2) "Twice the primes" else "The primes"
        val extra = if (c == 0) "" else ", ${signedTerm(c)}"
        terms(6, "$name from ${sequencePrimes[offset]}$extra.") { m * sequencePrimes[offset + it] + c }
    }
    16 -> recurrence(listOf(int(1, 3)), 6, "Multiply by 2, 3, 4, ... in turn.") { last() * (size + 1) }
    17 -> {
        val a = int(1, 30)
        val s = int(1, 4)
        fun square(n: Int) = n * n
        recurrence(listOf(a), 6, "Differences are the squares ${square(s)}, ${square(s + 1)}, ${square(s + 2)}, ...") {
            last() + square(s + size - 1)
        }
    }
    18 -> recurrence(listOf(int(10, 60)), 6, "Each term is the previous plus the sum of its digits.") {
        last() + last().toString().sumOf { it - '0' }
    }
    19 -> {
        val s = int(1, 4)
        val c = nonZero(-5, 5)
        terms(6, "Powers of 2 from ${1 shl s}, ${signedTerm(c)}.") { (1 shl (it + s)) + c }
    }
    20 -> {
        val a = int(1, 5)
        val p = int(2, 3)
        recurrence(listOf(a), 7, "Alternately × $p and × ${5 - p}.") { last() * if (size % 2 == 1) p else 5 - p }
    }
    21 -> {
        val a = int(1, 4)
        var b = int(2, 6)
        while (b <= a) b = int(2, 6)
        recurrence(listOf(a, b), 7, "Each term is twice the previous plus the one before.") { 2 * last() + this[size - 2] }
    }
    22 -> {
        val s = int(1, 5)
        terms(6, "m × (m + 1) × (m + 2) for m = $s, ${s + 1}, ...") { (s + it) * (s + it + 1) * (s + it + 2) }
    }
    23 -> {
        val a = int(-10, 30)
        val d = nonZero(-5, 8)
        val s = int(-3, 4)
        val u = int(1, 3)
        terms(7, "The third differences are all $u.") { n ->
            a + d * n + s * n * (n - 1) / 2 + u * n * (n - 1) * (n - 2) / 6
        }
    }
    24 -> {
        var puzzle: Series
        do {
            puzzle = recurrence(listOf(int(7, 40)), 7, "Halve when even; otherwise × 3 + 1.") {
                if (last() % 2 == 0) last() / 2 else 3 * last() + 1
            }
        } while (puzzle.answer == 1 || 1 in puzzle.shown)
        puzzle
    }
    25 -> {
        val s = int(1, 6)
        val c = int(-6, 6)
        val extra = if (c == 0) "" else " ${signedTerm(c)}"
        terms(6, "Triangular numbers m(m + 1) / 2 for m = $s, ${s + 1}, ...$extra.", 1) {
            (s + it) * (s + it + 1) / 2 + c
        }
    }
    26 -> {
        val a = int(1, 40)
        val up = int(3, 12)
        var down = int(1, 9)
        while (down == up) down = int(1, 9)
        recurrence(listOf(a), 7, "Alternately +$up and −$down.", 1) {
            if (size % 2 == 1) last() + up else last() - down
        }
    }
    27 -> recurrence(listOf(int(1, 6), int(1, 9)), 6,
        "From the third term on, add all earlier terms. From the fourth term on, this doubles the previous term.") { sum() }
    28 -> {
        val base = int(2, 3)
        val start = int(1, 2)
        terms(6, "n × ${base}ⁿ for n = $start, ${start + 1}, ...") {
            val m = start + it
            var result = m
            repeat(m) { result *= base }
            result
        }
    }
    29 -> recurrence(listOf(int(1, 5), int(1, 7)), 7, "Each term is the previous plus twice the one before it.") {
        last() + 2 * this[size - 2]
    }
    else -> error("Unknown sequence rule")
}

internal fun Draws.seriesItems(count: Int): List<Series> {
    val kinds = mutableListOf<Int>()
    while (kinds.size < count) {
        val cycle = MutableList(30) { it }
        shuffle(cycle)
        kinds.addAll(cycle.take(count - kinds.size))
    }
    val items = mutableListOf<Series>()
    val seen = mutableSetOf<List<Int>>()
    for (kind in kinds) {
        for (attempt in 1..50) {
            val item = series(kind)
            if (item.usable() && seen.add(item.shown)) {
                items.add(item)
                break
            }
        }
    }
    while (items.size < count) {
        val kind = int(0, 29)
        var item = series(kind)
        while (!item.usable()) item = series(kind)
        items.add(item)
    }
    return items
}
