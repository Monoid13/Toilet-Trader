import kotlin.math.abs

// Harder Sequences: rules that take two or three looks to see.
private val hardPrimes = listOf(2L, 3L, 5L, 7L, 11L, 13L, 17L, 19L, 23L, 29L, 31L, 37L, 41L, 43L, 47L, 53L, 59L, 61L, 67L, 71L)

private class Long7(val shown: List<Long>, val answer: Long, val rule: String) {
    fun usable() = abs(answer) < 100000 && shown.all { abs(it) < 100000 } && shown.zipWithNext().none { (a, b) -> a == b }
    fun series() = Series(shown.map { it.toInt() }, answer.toInt(), rule, 3)
}

private fun fromTerms(shown: Int, rule: String, term: (Int) -> Long) = Long7(List(shown, term), term(shown), rule)

private fun fromRecurrence(start: List<Long>, shown: Int, rule: String, next: (List<Long>) -> Long): Long7 {
    val terms = start.toMutableList()
    while (terms.size <= shown) terms.add(next(terms))
    return Long7(terms.take(shown), terms[shown], rule)
}

private fun signed(v: Long) = if (v < 0) "−${-v}" else "+$v"

private fun Draws.nonZeroLong(lo: Int, hi: Int): Long {
    while (true) {
        val v = int(lo, hi)
        if (v != 0) return v.toLong()
    }
}

private fun nonZeroDigitProduct(v: Long): Long {
    var product = 1L
    var x = abs(v)
    while (x > 0) {
        if (x % 10 != 0L) product *= x % 10
        x /= 10
    }
    return product
}

private const val hardKinds = 18

private fun Draws.makeHard(kind: Int): Long7 = when (kind) {
    0 -> {
        val a = int(1, 30).toLong()
        val skip = int(0, 3)
        fromTerms(7, "The differences are Fibonacci numbers: each difference is the sum of the previous two.") { n ->
            var v = a
            var f0 = 1L
            var f1 = 1L
            repeat(skip) { val f2 = f0 + f1; f0 = f1; f1 = f2 }
            repeat(n) { v += f0; val f2 = f0 + f1; f0 = f1; f1 = f2 }
            v
        }
    }
    1 -> {
        val a = int(1, 30).toLong()
        val b = int(1, 30).toLong()
        val c = int(1, 30).toLong()
        val da = nonZeroLong(-6, 9)
        val db = nonZeroLong(-6, 9)
        val dc = nonZeroLong(-6, 9)
        fromTerms(9, "Three sequences take turns: every third term goes " + signed(da) + ", " + signed(db) + " and " + signed(dc) + ".") { n ->
            val k = (n / 3).toLong()
            when (n % 3) {
                0 -> a + da * k
                1 -> b + db * k
                else -> c + dc * k
            }
        }
    }
    2 -> {
        val a = int(2, 9).toLong()
        val add = int(1, 6).toLong()
        val mul = int(2, 3).toLong()
        val sub = int(1, 7).toLong()
        fromRecurrence(listOf(a), 8, "A cycle of three steps: +$add, × $mul, −$sub.") { t ->
            when ((t.size - 1) % 3) {
                0 -> t.last() + add
                1 -> t.last() * mul
                else -> t.last() - sub
            }
        }
    }
    3 -> {
        val a = int(1, 4).toLong()
        val b = a + int(1, 5)
        fromRecurrence(listOf(a, b), 7, "Each term is three times the previous minus the one before it.") { t ->
            3 * t[t.size - 1] - t[t.size - 2]
        }
    }
    4 -> {
        val offset = int(0, 4)
        fromTerms(7, "Running totals of the primes from ${hardPrimes[offset]}.") { n -> (0..n).sumOf { hardPrimes[offset + it] } }
    }
    5 -> {
        val c = int(-5, 5).toLong()
        fromTerms(6, "Running totals of the squares 1, 4, 9, 16, ..." + (if (c != 0L) " " + signed(c) else "") + ".") { n ->
            (1L..(n + 1)).sumOf { it * it } + c
        }
    }
    6 -> {
        val c = nonZeroLong(-6, 6)
        fromTerms(6, "Factorials 1!, 2!, 3!, ... " + signed(c) + ".") { n ->
            var f = 1L
            for (m in 2L..(n + 1)) f *= m
            f + c
        }
    }
    7 -> {
        val offset = int(0, 3)
        val c = int(-4, 4).toLong()
        fromTerms(6, "Squares of the primes from ${hardPrimes[offset]}" + (if (c != 0L) ", " + signed(c) else "") + ".") { n ->
            val p = hardPrimes[offset + n]
            p * p + c
        }
    }
    8 -> {
        val a = int(1, 20).toLong()
        val s = int(1, 3).toLong()
        fromTerms(6, "The differences are the cubes ${s * s * s}, ${(s + 1) * (s + 1) * (s + 1)}, ...") { n ->
            var v = a
            for (i in 0L until n) v += (s + i) * (s + i) * (s + i)
            v
        }
    }
    9 -> {
        val a = int(1, 5).toLong()
        val b = int(1, 6).toLong()
        val g = int(1, 5).toLong()
        fromTerms(9, "Interleaved: odd places add the two before them (Fibonacci-style), even places double.") { n ->
            if (n % 2 == 1) {
                var v = g
                repeat(n / 2) { v *= 2 }
                v
            } else {
                var x = a
                var y = b
                repeat(n / 2) { val z = x + y; x = y; y = z }
                x
            }
        }
    }
    10 -> {
        val a = int(1, 6).toLong()
        val add = chance(0.6)
        fromRecurrence(listOf(a), 6, "Term n is twice the previous " + (if (add) "plus n" else "minus n") + " (n = 2, 3, 4, ...).") { t ->
            val n = t.size.toLong() + 1
            if (add) 2 * t.last() + n else 2 * t.last() - n
        }
    }
    11 -> {
        val s = int(1, 4).toLong()
        fromTerms(6, "A square plus a prime: $s² + 2, ${s + 1}² + 3, ${s + 2}² + 5, ...") { n ->
            val m = s + n
            m * m + hardPrimes[n]
        }
    }
    12 -> {
        val a = int(-10, 30).toLong()
        val d = nonZeroLong(-3, 3)
        fromTerms(7, "The differences multiply by −2 each time (starting " + signed(d) + ").") { n ->
            var v = a
            var step = d
            repeat(n) { v += step; step *= -2 }
            v
        }
    }
    13 -> {
        val offset = int(0, 4)
        fromTerms(6, "Products of neighbouring primes: ${hardPrimes[offset]} × ${hardPrimes[offset + 1]}, " +
            "${hardPrimes[offset + 1]} × ${hardPrimes[offset + 2]}, ...") { n -> hardPrimes[offset + n] * hardPrimes[offset + n + 1] }
    }
    14 -> {
        val s = int(1, 3).toLong()
        fromTerms(8, "Each number squared, then cubed: $s², $s³, ${s + 1}², ${s + 1}³, ...") { n ->
            val m = s + n / 2
            if (n % 2 == 0) m * m else m * m * m
        }
    }
    15 -> {
        val a = int(1, 20).toLong()
        val d = int(1, 6).toLong()
        val s = int(1, 3).toLong()
        fromTerms(7, "The differences grow by $s, ${2 * s}, ${4 * s}, ...: the second differences double.") { n ->
            var v = a
            var step = d
            var inc = s
            repeat(n) { v += step; step += inc; inc *= 2 }
            v
        }
    }
    16 -> {
        val a = int(1, 9).toLong()
        val s = int(2, 4).toLong()
        fromRecurrence(listOf(a), 7, "Each term is the next square minus the previous term: $s² − $a, then ${s + 1}² − that, ...") { t ->
            val m = s + t.size - 1
            m * m - t.last()
        }
    }
    else -> {
        val a = int(11, 49).toLong()
        fromRecurrence(listOf(a), 6, "Each term is the previous plus the product of its digits (ignoring zeros).") { t ->
            t.last() + nonZeroDigitProduct(t.last())
        }
    }
}

private fun Draws.hardSequence(kind: Int): Long7 {
    while (true) {
        val p = makeHard(kind)
        if (p.usable()) return p
    }
}

// Whole shuffled rounds of the 18 kinds, then one usable puzzle of each, avoiding repeats.
internal fun Draws.hardSeriesItems(count: Int): List<Series> {
    val kinds = mutableListOf<Int>()
    while (kinds.size < count) {
        val round = MutableList(hardKinds) { it }
        shuffle(round)
        for (k in round) if (kinds.size < count) kinds.add(k)
    }
    val set = mutableListOf<Series>()
    val seen = mutableSetOf<List<Long>>()
    for (kind in kinds) {
        var attempt = 0
        while (true) {
            val p = hardSequence(kind)
            if (seen.add(p.shown) || attempt >= 50) {
                set.add(p.series())
                break
            }
            attempt++
        }
    }
    return set
}
