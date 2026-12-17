import kotlin.math.abs

// All operands are finite decimals. Two eighths can produce six places,
// answers use at most four, and a decimal-slip choice adds at most one.
private const val SCALE = 1000000L
private val steps = longArrayOf(SCALE, 100000, 10000, 1000, 100, 10, 1)

private data class Fixed(val units: Long) {
    val places get() = steps.indexOfFirst { units % it == 0L }
    operator fun plus(b: Fixed) = Fixed(units + b.units)
    operator fun minus(b: Fixed) = Fixed(units - b.units)
    operator fun times(b: Fixed) = Fixed(units * b.units / SCALE)

    override fun toString(): String {
        val u = abs(units)
        val sign = if (units < 0) "−" else ""
        val digits = (u % SCALE).toString().padStart(6, '0').trimEnd('0')
        return sign + (u / SCALE).toString() + if (digits.isEmpty()) "" else ".$digits"
    }

    fun swapDigits(): Fixed? {
        val digits = toString().filter { it in '0'..'9' }
        if (digits.length < 2 || digits.last() == digits[digits.lastIndex - 1]) return null
        val swapped = digits.dropLast(2) + digits.takeLast(2).reversed()
        return Fixed(swapped.toLong() * steps[places] * if (units < 0) -1 else 1)
    }
}

private fun scaled(n: Int, places: Int = 0) = Fixed(n * steps[places])
private fun Draws.awkward(lo: Int, hi: Int): Int {
    var n = int(lo, hi)
    while (n % 10 == 0) n = int(lo, hi)
    return n
}

private typealias Calculation = Pair<String, Fixed>
private fun multiply(a: Fixed, b: Fixed): Calculation = "$a × $b" to a * b
private fun multiply(a: Int, b: Int): Calculation = "$a × $b" to scaled(a * b)

private fun Draws.multiplication(v: Int): Calculation = when (v) {
    0 -> multiply(awkward(12, 49), int(3, 9))
    1 -> multiply(awkward(11, 25), awkward(11, 25))
    2 -> multiply(awkward(101, 999), int(3, 9))
    3 -> {
        val a = int(95, 104)
        multiply(if (a >= 100) a + 1 else a, awkward(12, 99))
    }
    4 -> {
        val a = int(2, 9)
        val b = int(2, 9)
        val c = awkward(11, 30)
        "$a × $b × $c" to scaled(a * b * c)
    }
    5 -> {
        val b = pick(listOf(25, 50, 125))
        multiply(awkward(12, 96), b)
    }
    6 -> multiply(awkward(26, 99), awkward(11, 19))
    else -> {
        val b = pick(listOf(11, 12, 15))
        multiply(awkward(102, 499), b)
    }
}

private fun Draws.decimals(v: Int): Calculation = when (v) {
    0 -> {
        val a = scaled(awkward(11, 99), 1)
        val places = if (chance()) 0 else 1
        multiply(a, scaled(int(2, 9), places))
    }
    1 -> multiply(scaled(awkward(101, 999), 2), scaled(int(3, 9)))
    2 -> multiply(scaled(awkward(11, 99), 1), scaled(awkward(11, 49), 1))
    3 -> multiply(scaled(awkward(12, 99)), scaled(int(1, 9), 2))
    4 -> multiply(scaled(awkward(101, 999), 1), scaled(int(2, 9), 1))
    5 -> multiply(scaled(if (chance()) 25 else 75, 2), scaled(awkward(11, 99), 1))
    else -> multiply(scaled(awkward(11, 99), 1), scaled(int(2, 9), 2))
}

private fun Draws.division(v: Int): Calculation {
    if (v == 4) {
        while (true) {
            val d = pick(listOf(4, 8, 16, 20, 25, 40, 50, 125))
            val n = awkward(11, 999)
            if (n % d != 0) return "$n ÷ $d" to Fixed(n * SCALE / d)
        }
    }
    var q = if (v == 6) scaled(awkward(101, 999), 2) else scaled(awkward(12, 99))
    val divisor = when (v) {
        0 -> {
            val d = int(2, 12)
            if (!chance(0.6)) q = Fixed(q.units / 10)
            scaled(d)
        }
        1 -> scaled(pick(listOf(50, 25, 20, 40)), 2)
        2 -> scaled(int(13, 25))
        3 -> scaled(int(2, 9), 1)
        5 -> scaled(pick(listOf(1500, 2500, 750, 125)), 3)
        else -> scaled(int(3, 9))
    }
    return "${q * divisor} ÷ $divisor" to q
}

private fun Draws.addSubtract(v: Int): Calculation = when (v) {
    0 -> {
        val places = int(1, 2)
        val lo = if (places == 1) 101 else 1001
        val a = scaled(int(lo, 9999), places)
        val otherPlaces = int(1, places)
        val b = scaled(int(lo, 9999), otherPlaces)
        if (chance()) "$a − $b" to a - b else "$a + $b" to a + b
    }
    1, 3, 5 -> {
        val a = scaled(int(101, 999), if (v == 1) 0 else 1)
        val b = scaled(int(101, 999), (v - 1) / 2)
        val c = if (v == 5) scaled(int(1001, 9999), 3) else scaled(int(101, 999), (v - 1) / 2)
        when {
            v == 3 -> "$a − $b − $c" to a - b - c
            v == 1 || chance() -> "$a + $b − $c" to a + b - c
            else -> "$a − $b + $c" to a - b + c
        }
    }
    2 -> {
        val base = pick(listOf(10, 100, 1000))
        val x = scaled(int(101, 100 * base - 1), 2)
        "$base − $x" to scaled(base) - x
    }
    else -> {
        val values = List(4) { awkward(11, 99) }
        val minus = if (chance(0.3)) int(1, 3) else -1
        val text = buildString {
            for ((i, n) in values.withIndex()) {
                if (i > 0) append(if (i == minus) " − " else " + ")
                append(n)
            }
        }
        text to scaled(values.sum() - 2 * values.getOrElse(minus) { 0 })
    }
}

private fun Draws.percentage(v: Int): Calculation = when (v) {
    4 -> {
        val rate = pick(listOf(5, 10, 20, 25, 50))
        val x = scaled(awkward(101, 999), 1)
        "$rate% of $x" to scaled(rate, 2) * x
    }
    5 -> {
        val simple = listOf(5, 10, 20, 25, 40, 50)
        val a = pick(simple)
        val b = pick(simple)
        val base = 20 * int(5, 50)
        "$a% of $b% of $base" to scaled(a * b * base, 4)
    }
    6 -> {
        val change = pick(listOf(-75, -60, -50, -40, -35, -25, -20, -15, -10, -5,
            5, 10, 15, 20, 25, 30, 40, 60, 75, 125, 150))
        val from = 20 * int(2, 40)
        "Percentage change from $from to ${scaled(from * (100 + change), 2)}" to scaled(change)
    }
    else -> {
        val rate = scaled(pick(listOf(50, 100, 150, 200, 250, 300, 400, 600, 750, 125, 1500, 350, 450)), 1)
        val base = 4 * int(5, 200)
        val part = Fixed(rate.units * base / 100)
        when (v) {
            0 -> "$rate% of $base" to part
            1 -> if (chance() || rate.units >= 100 * SCALE) "$base increased by $rate%" to scaled(base) + part
                 else "$base decreased by $rate%" to scaled(base) - part
            2 -> "$part is what % of $base?" to rate
            else -> "$rate% of what is $part?" to scaled(base)
        }
    }
}

private class Part(val n: Int, val d: Int) {
    val value = Fixed(n * SCALE / d)
    override fun toString() = "$n/$d"
}

private fun Draws.part(improper: Boolean = false): Part {
    val d = if (improper) pick(listOf(8, 16, 20, 25, 40, 125)) else pick(listOf(2, 4, 5, 8, 10, 20))
    val max = if (improper) 3 * d - 1 else d - 1
    var n = int(1, max)
    while (gcd(n, d) != 1) n = int(1, max)
    return Part(n, d)
}

private fun Draws.fractions(v: Int): Calculation {
    while (true) {
        val a = part(v == 5)
        when (v) {
            0, 6 -> {
                val factor = int(3, 30)
                if (v == 0) return "$a × ${a.d * factor}" to scaled(a.n * factor)
                return "${a.n * factor} ÷ $a" to scaled(a.d * factor)
            }
            1 -> {
                val x = scaled(int(1, 9), 1)
                return "$a + $x" to a.value + x
            }
            2, 3, 4 -> {
                val b = part()
                if (v == 2) return "$a + $b" to a.value + b.value
                if (v == 3 && a.value.units > b.value.units) return "$a − $b" to a.value - b.value
                if (v == 4 && (a.value * b.value).places <= 4) return "$a × $b" to a.value * b.value
            }
            5 -> return "$a as a decimal" to a.value
            else -> {
                val x = scaled(int(11, 39), 1)
                return "$x − $a" to x - a.value
            }
        }
    }
}

private fun Draws.multiStep(v: Int): Calculation = when (v) {
    0 -> {
        val a = awkward(11, 30)
        val b = int(2, 9)
        val c = awkward(11, 99)
        "$a × $b − $c" to scaled(a * b - c)
    }
    1, 4 -> {
        val hi = if (v == 1) 49 else 99
        val a = awkward(11, hi)
        val b = awkward(11, hi)
        val c = int(2, if (v == 1) 6 else 9)
        if (v == 1) "($a + $b) × $c" to scaled((a + b) * c) else "($a − $b) × $c" to scaled((a - b) * c)
    }
    2 -> {
        val a = awkward(20, 99)
        val b = int(3, 9)
        val c = int(3, 12)
        "$a − $b × $c" to scaled(a - b * c)
    }
    3, 6 -> {
        val a = awkward(11, 49)
        val b = int(2, 9)
        val c = awkward(11, 49)
        val d = int(2, 9)
        if (v == 3) "$a × $b + $c × $d" to scaled(a * b + c * d)
        else "$a × $b − $c × $d" to scaled(a * b - c * d)
    }
    5 -> {
        val b = int(2, 12)
        val q = awkward(11, 40)
        val c = awkward(11, 99)
        "${b * q} ÷ $b + $c" to scaled(q + c)
    }
    else -> {
        val d = int(3, 9)
        val q = awkward(12, 60)
        val a = int(11, d * q - 11)
        "($a + ${d * q - a}) ÷ $d" to scaled(q)
    }
}

private fun Draws.squares(v: Int): Calculation {
    fun square(n: Fixed) = "${n}²" to n * n
    return when (v) {
        0 -> square(scaled(awkward(11, 30)))
        1 -> square(scaled(10 * int(1, 9) + 5, 1))
        2 -> {
            val places = if (chance()) 1 else 2
            square(scaled(int(2, 12), places))
        }
        3 -> {
            val n = int(2, 15)
            "${n}³" to scaled(n * n * n)
        }
        4 -> {
            val n = int(11, 35)
            "√${n * n}" to scaled(n)
        }
        5 -> {
            val a = awkward(21, 99)
            val b = a - int(1, 9)
            "${a}² − ${b}²" to scaled(a * a - b * b)
        }
        6 -> square(scaled(if (chance()) 10 * int(1, 9) + 5 else int(101, 109)))
        else -> {
            val n = scaled(int(11, 25), if (chance()) 1 else 2)
            "√${n * n}" to n
        }
    }
}

private val categories = listOf("Multiplication", "Decimal products", "Division", "Adding & subtracting",
    "Percentages", "Fractions", "Multi-step", "Squares")
private val variants = intArrayOf(8, 7, 7, 6, 7, 8, 8, 8)

internal class ArithmeticItem(val category: Int, val text: String, val choices: List<String>, val correct: Int) {
    val answer get() = choices[correct]
    val categoryName get() = categories[category]
}

internal fun Draws.arithmeticItem(category: Int, variant: Int = int(0, variants[category] - 1)): ArithmeticItem {
    val (prompt, a) = when (category) {
        0 -> multiplication(variant)
        1 -> decimals(variant)
        2 -> division(variant)
        3 -> addSubtract(variant)
        4 -> percentage(variant)
        5 -> fractions(variant)
        6 -> multiStep(variant)
        7 -> squares(variant)
        else -> error("Unknown arithmetic category")
    }
    val signed = category == 3 || category == 6 || (category == 4 && variant == 6)
    val step = steps[a.places]
    val pool = listOf(1, -1, 2, -2, 10, -10, 5).map { Fixed(a.units + it * step) }.toMutableList()
    if (step == SCALE && abs(a.units) > 100 * SCALE) {
        pool.add(a + scaled(100))
        pool.add(a - scaled(100))
    }
    pool.add(Fixed(a.units * 10))
    pool.add(Fixed(a.units / 10))
    a.swapDigits()?.let { pool.add(it) }
    if (signed) pool.add(Fixed(-a.units))
    shuffle(pool)
    val wrong = pool.filter { it != a && (signed || it.units >= 0 || a.units < 0) }.distinct().take(4).toMutableList()
    var gap = 3
    while (wrong.size < 4) {
        val candidate = Fixed(a.units + gap++ * step)
        if (candidate !in wrong) wrong.add(candidate)
    }
    val correct = int(0, 4)
    wrong.add(correct, a)
    return ArithmeticItem(category, prompt, wrong.map { it.toString() }, correct)
}

internal fun Draws.arithmeticItems(count: Int): List<ArithmeticItem> {
    val plan = MutableList(count) { it % categories.size }
    shuffle(plan)
    val cycles = variants.map { n -> MutableList(10) { it % n }.also { shuffle(it) } }
    val used = IntArray(categories.size)
    val seen = mutableSetOf<String>()
    return plan.map { category ->
        val cycle = cycles[category]
        val variant = cycle[used[category]++ % cycle.size]
        var item = arithmeticItem(category, variant)
        var retries = 0
        while (item.text in seen && retries++ < 20) item = arithmeticItem(category, variant)
        seen.add(item.text)
        item
    }
}
