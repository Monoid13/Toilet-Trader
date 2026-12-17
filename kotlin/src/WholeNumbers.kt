@file:OptIn(ExperimentalJsExport::class)

import kotlin.math.abs

// Whole Numbers: 15 puzzles in 8 minutes, five kinds to a tier, each with a
// whole-number answer.
@JsExport
class WholePuzzle internal constructor(val tier: Int, val kind: Int, internal val params: List<Long>,
                                       val prompt: String, internal val value: Long, val working: String) {
    val kindName get() = wholeKindName(kind)
    val answer get() = value.toString()
}

@JsExport
fun wholeNumbersSeconds() = 480

@JsExport
fun wholeKindName(kind: Int) = listOf("Items and costs", "Sum and product", "Ages", "Consecutive numbers", "Ratio split",
    "Integer equation", "Digit relation", "Missing digit", "Remainders", "Reversed digits",
    "Three coins", "Difference of squares", "Cryptarithm", "Counting solutions", "Divisible counts").getOrElse(kind) { "" }

private class Puzzle(val params: List<Long>, val prompt: String, val answer: Long, val working: String)

private fun gcdOf(a: Long, b: Long): Long {
    var x = a
    var y = b
    while (y != 0L) {
        val t = x % y
        x = y
        y = t
    }
    return abs(x)
}

// Solutions (x, y) with x, y ≥ 1 of a·x + b·y = c.
internal fun positiveSolutions(a: Long, b: Long, c: Long): List<Pair<Long, Long>> {
    val out = mutableListOf<Pair<Long, Long>>()
    var x = 1L
    while (a * x < c) {
        if ((c - a * x) % b == 0L) out.add(x to (c - a * x) / b)
        x++
    }
    return out
}

private fun money(cents: Long) = if (cents < 100) "$cents¢" else "$" + cents / 100 + "." + (cents % 100).toString().padStart(2, '0')

private fun Draws.countAndCost(): Puzzle {
    val stories = listOf(listOf("pens", "pencils", "items"), listOf("adult tickets", "child tickets", "tickets"),
        listOf("large boxes", "small boxes", "boxes"), listOf("coffees", "teas", "drinks"))
    val price = long(4, 12)
    val cheap = long(1, price - 1)
    val n = long(6, 20)
    val x = long(1, n - 1)
    val total = price * x + cheap * (n - x)
    val story = int(0, 3)
    val s = stories[story]
    val prompt = "${s[0]} cost $$price and ${s[1]} $$cheap. $n ${s[2]} cost $$total. How many ${s[0]}?"
    return Puzzle(listOf(price, cheap, n, total, story.toLong()), prompt.replaceFirstChar { it.uppercaseChar() }, x,
        "All at $$cheap would be $${cheap * n}; each of the dearer adds $${price - cheap}: ($total − ${cheap * n}) / " +
            "${price - cheap} = $x")
}

private fun Draws.sumProduct(): Puzzle {
    val a = long(2, 25)
    val b = long(a + 1, 30)
    return Puzzle(listOf(a + b, a * b), "Two whole numbers add to ${a + b} and multiply to ${a * b}. What is the larger?", b,
        "$a + $b = ${a + b} and $a × $b = ${a * b}")
}

private fun Draws.ages(): Puzzle {
    while (true) {
        val b = long(3, 15)
        val k = long(3, 6)
        val j = long(2, k - 1)
        if ((b * (k - j)) % (j - 1) != 0L) continue
        val y = b * (k - j) / (j - 1)
        if (y < 2 || y > 30) continue
        return Puzzle(listOf(k, y, j), "Ann is $k times as old as Ben. In $y years she will be $j times as old as him. " +
            "How old is Ann now?", k * b, "${k}B + $y = $j(B + $y) gives B = $b, so Ann is ${k * b}")
    }
}

private fun Draws.consecutiveSum(): Puzzle {
    val count = long(3, 6)
    val start = long(5, 60)
    val ask = int(0, 1)
    val total = count * start + count * (count - 1) / 2
    val mean = (start + (count - 1) / 2).toString() + if (count % 2 == 0L) ".5" else ""
    return Puzzle(listOf(count, total, ask.toLong()),
        "$count consecutive whole numbers add to $total. What is the " + (if (ask == 0) "largest" else "smallest") + "?",
        if (ask == 0) start + count - 1 else start,
        "Their average is $total / $count = $mean, so they run $start to ${start + count - 1}")
}

private fun Draws.ratioSplit(): Puzzle {
    var a: Long
    var b: Long
    do {
        a = long(1, 9)
        b = long(1, 9)
    } while (a == b || gcdOf(a, b) != 1L)
    val unit = long(3, 25)
    return Puzzle(listOf(a, b, (a + b) * unit),
        "$" + (a + b) * unit + " is split between Cal and Dee in the ratio $a : $b. How much does Dee get?", b * unit,
        "${a + b} parts of $$unit; Dee gets $b × $$unit")
}

private fun Draws.twoTerm(): Puzzle {
    while (true) {
        val a = long(3, 13)
        val b = long(3, 13)
        if (a == b || gcdOf(a, b) != 1L) continue
        val x = long(1, 12)
        val y = long(1, 12)
        val c = a * x + b * y
        if (c > 200 || positiveSolutions(a, b, c).size != 1) continue
        return Puzzle(listOf(a, b, c), "${a}x + ${b}y = $c, where x and y are whole numbers of at least 1. What is x?", x,
            "y = ($c − ${a}x) / $b is whole and at least 1 only for x = $x (y = $y)")
    }
}

private fun Draws.digitRelation(): Puzzle {
    while (true) {
        val mult = long(2, 10)
        val diff = long(1, 8)
        var found = -1L
        var count = 0
        for (t in 1L..9L) for (u in 0L..9L)
            if (10 * t + u == mult * (t + u) && abs(t - u) == diff) {
                found = 10 * t + u
                count++
            }
        if (count != 1) continue
        return Puzzle(listOf(mult, diff), "A two-digit number is $mult times the sum of its digits, and its digits differ " +
            "by $diff. What is the number?", found, "$found = $mult × (${found / 10} + ${found % 10})")
    }
}

private fun Draws.divisibilityDigit(): Puzzle {
    val divisors = listOf(4L, 6L, 7L, 8L, 9L, 11L)
    while (true) {
        val digits = int(3, 4)
        val divisor = divisors[int(0, 5)]
        val pos = int(0, digits - 1)
        var base = 0L
        var place = 1L
        for (i in 0 until digits) {
            val d = if (i == pos) 0L else if (i == digits - 1) long(1, 9) else long(0, 9)
            base += d * place
            place *= 10
        }
        var pow10 = 1L
        repeat(pos) { pow10 *= 10 }
        var count = 0
        var answer = -1L
        for (d in (if (pos == digits - 1) 1L else 0L)..9L)
            if ((base + d * pow10) % divisor == 0L) {
                count++
                answer = d
            }
        if (count != 1) continue
        val text = base.toString().padStart(digits, '0')
        val at = text.length - 1 - pos
        val shown = text.substring(0, at) + "□" + text.substring(at + 1)
        val full = base + answer * pow10
        return Puzzle(listOf(base, pos.toLong(), divisor), "$shown is divisible by $divisor. What is the missing " +
            (if (pos == digits - 1) "nonzero " else "") + "digit?", answer,
            "$full = $divisor × ${full / divisor}, and no other digit works")
    }
}

private fun Draws.remainders(): Puzzle {
    var a: Long
    var b: Long
    do {
        a = long(3, 12)
        b = long(3, 12)
    } while (a >= b || gcdOf(a, b) != 1L)
    val r1 = long(1, a - 1)
    val r2 = long(1, b - 1)
    var n = if (r2 == 0L) b else r2
    while (n % a != r1) n += b
    return Puzzle(listOf(a, r1, b, r2), "What is the smallest whole number that leaves $r1 when divided by $a and $r2 " +
        "when divided by $b?", n,
        "Step through $r2, ${r2 + b}, ${r2 + 2 * b}, … (all leave $r2 on $b) until one leaves $r1 on $a: $n")
}

private fun Draws.digitReverse(): Puzzle {
    val t = long(1, 8)
    val u = long(t + 1, 9)
    val n = 10 * t + u
    val rev = 10 * u + t
    return Puzzle(listOf(rev - n, t + u), "Reversing the digits of a two-digit number adds ${rev - n} to it, and its " +
        "digits add to ${t + u}. What is the number?", n,
        "Reversing adds 9 × (units − tens), so the digits differ by ${u - t} and add to ${t + u}: $n")
}

private fun coinsExtra(extra: Int, x: Long, y: Long, z: Long) = when (extra) {
    1 -> x > y
    2 -> x < y
    3 -> y > z
    4 -> y < z
    else -> true
}

private fun Draws.threeCoins(): Puzzle {
    val sets = listOf(listOf(5L, 10L, 25L), listOf(1L, 5L, 10L), listOf(10L, 20L, 50L), listOf(2L, 5L, 20L))
    while (true) {
        val (v1, v2, v3) = sets[int(0, 3)]
        val x = long(1, 9)
        val y = long(1, 9)
        val z = long(1, 6)
        val n = x + y + z
        val total = v1 * x + v2 * y + v3 * z
        for (extra in 0..4) {
            if (!coinsExtra(extra, x, y, z)) continue
            var count = 0
            for (a in 1L..n) {
                var b = 1L
                while (a + b < n) {
                    val c = n - a - b
                    if (v1 * a + v2 * b + v3 * c == total && coinsExtra(extra, a, b, c)) count++
                    b++
                }
            }
            if (count != 1) continue
            val names = listOf("$v1¢", "$v2¢", "$v3¢")
            val e = when (extra) {
                1 -> " There are more ${names[0]} coins than ${names[1]} coins."
                2 -> " There are fewer ${names[0]} coins than ${names[1]} coins."
                3 -> " There are more ${names[1]} coins than ${names[2]} coins."
                4 -> " There are fewer ${names[1]} coins than ${names[2]} coins."
                else -> ""
            }
            return Puzzle(listOf(v1, v2, v3, n, total, extra.toLong()),
                "$n coins of ${names[0]}, ${names[1]} and ${names[2]}, at least one of each, make " + money(total) + "." + e +
                    " How many ${names[2]} coins?", z,
                "$x × ${names[0]} + $y × ${names[1]} + $z × ${names[2]} = " + money(total) + "; no other count fits")
        }
    }
}

private fun Draws.differenceOfSquares(): Puzzle {
    while (true) {
        val n = long(20, 400)
        var best = 0L
        var bestY = 0L
        var count = 0
        var d = 1L
        while (d * d < n) {
            if (n % d == 0L) {
                val e = n / d
                if ((d + e) % 2 == 0L) {
                    val x = (d + e) / 2
                    val y = (e - d) / 2
                    if (y >= 1) {
                        count++
                        if (x > best) {
                            best = x
                            bestY = y
                        }
                    }
                }
            }
            d++
        }
        if (count < 2) continue
        return Puzzle(listOf(n), "x² − y² = $n with whole numbers x > y ≥ 1. What is the largest possible x?", best,
            "(x − y)(x + y) = $n; the most lopsided pair of factors of the same parity, ${best - bestY} × ${best + bestY}, " +
                "gives x = $best, y = $bestY")
    }
}

private fun Draws.cryptarithm(): Puzzle {
    while (true) {
        val a = long(2, 9)
        val b = long(1, a - 1)
        val rel = int(0, 1)
        val v = if (rel == 0) a - b else a * b
        var count = 0
        for (x in 1L..9L) for (y in 1L..9L)
            if (11 * (x + y) == 11 * (a + b) && (if (rel == 0) x - y == v else x * y == v && x > y)) count++
        if (count != 1) continue
        val relation = if (rel == 0) "A − B" else "A × B"
        return Puzzle(listOf(11 * (a + b), rel.toLong(), v), "AB and BA are two-digit numbers with digits A, B. " +
            "AB + BA = ${11 * (a + b)} and $relation = $v" + (if (rel == 1) " with A > B" else "") + ". What is AB?",
            10 * a + b, "AB + BA = 11(A + B), so A + B = ${a + b}; with $relation = $v, A = $a and B = $b")
    }
}

private fun Draws.countSolutions(): Puzzle {
    while (true) {
        val a = long(2, 9)
        val b = long(2, 11)
        if (a == b || gcdOf(a, b) != 1L) continue
        val c = long(30, 120)
        val sols = positiveSolutions(a, b, c)
        if (sols.size < 2 || sols.size > 8) continue
        return Puzzle(listOf(a, b, c), "How many pairs of whole numbers x, y ≥ 1 solve ${a}x + ${b}y = $c?",
            sols.size.toLong(), "x = ${sols.first().first}, then every $b more up to ${sols.last().first} " +
                "(y falls by $a): ${sols.size} pairs")
    }
}

private fun Draws.divisibleCount(): Puzzle {
    while (true) {
        val p = long(2, 12)
        val q = long(2, 12)
        if (p >= q || q % p == 0L) continue
        val n = long(50, 500)
        val l = p / gcdOf(p, q) * q
        val answer = n / p + n / q - n / l
        return Puzzle(listOf(n, p, q), "How many of the whole numbers 1 to $n are divisible by $p or by $q?", answer,
            "${n / p} + ${n / q} − ${n / l} (divisible by both, i.e. by $l) = $answer")
    }
}

internal fun Draws.wholePuzzle(kind: Int): WholePuzzle {
    val p = when (kind) {
        0 -> countAndCost()
        1 -> sumProduct()
        2 -> ages()
        3 -> consecutiveSum()
        4 -> ratioSplit()
        5 -> twoTerm()
        6 -> digitRelation()
        7 -> divisibilityDigit()
        8 -> remainders()
        9 -> digitReverse()
        10 -> threeCoins()
        11 -> differenceOfSquares()
        12 -> cryptarithm()
        13 -> countSolutions()
        else -> divisibleCount()
    }
    return WholePuzzle(kind / 5 + 1, kind, p.params, p.prompt, p.answer, p.working)
}

// Five puzzles of each tier, the kinds of a tier in a random order.
@JsExport
fun wholeNumbersPaper(stream: PracticeRandom): Array<WholePuzzle> {
    val rng = Draws(stream)
    val paper = mutableListOf<WholePuzzle>()
    for (tier in 0 until 3) {
        val kinds = (5 * tier until 5 * tier + 5).toMutableList()
        rng.shuffle(kinds)
        for (k in kinds) paper.add(rng.wholePuzzle(k))
    }
    return paper.toTypedArray()
}
