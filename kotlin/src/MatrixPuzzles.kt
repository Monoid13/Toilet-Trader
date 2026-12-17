@file:OptIn(ExperimentalJsExport::class)

// Pattern Matrix: find the rule in a 3 × 3 grid of figures and pick the missing one.
// A figure is five digits: shape (circle, square, triangle, diamond, hexagon),
// count 1-4, fill (solid, outline, striped), colour 0-3 and quarter turns.
@JsExport
class MatrixPuzzle internal constructor(val cells: Array<String>, val choices: Array<String>, val correct: Int, val tier: Int,
                                        val explanation: Array<String>)

private const val shapeA = 0
private const val countA = 1
private const val fillA = 2
private const val colourA = 3
private const val turnA = 4
private const val triangle = 2

private enum class Rule { Constant, RowConstant, ColConstant, Latin, RowStep, ColStep, RowSum, ColSum }

private fun lowest(a: Int) = if (a == countA) 1 else 0
private fun domain(a: Int) = when (a) {
    shapeA -> 5
    countA -> 4
    fillA -> 3
    else -> 4
}
private fun mod(v: Int, m: Int) = ((v % m) + m) % m
private fun domainValues(a: Int) = (0 until domain(a)).map { lowest(a) + it }
private fun shapeName(s: Int) = listOf("circle", "square", "triangle", "diamond", "hexagon").getOrElse(s) { "" }

private fun Draws.fillGrid(a: Int, rule: Rule): IntArray {
    val g = IntArray(9)
    when (rule) {
        Rule.Constant -> g.fill(lowest(a) + int(0, domain(a) - 1))
        Rule.RowConstant, Rule.ColConstant -> {
            val pool = domainValues(a).toMutableList()
            shuffle(pool)
            for (r in 0..2) for (c in 0..2) g[r * 3 + c] = pool[if (rule == Rule.RowConstant) r else c]
        }
        Rule.Latin -> {
            val pool = domainValues(a).toMutableList()
            shuffle(pool)
            val s = if (chance(0.5)) 1 else -1
            for (r in 0..2) for (c in 0..2) g[r * 3 + c] = pool[mod(r + s * c, 3)]
        }
        Rule.RowStep, Rule.ColStep -> {
            val rows = rule == Rule.RowStep
            val turning = a == turnA
            val up = chance(0.5)
            val step = if (turning) (if (up) 1 else 3) else (if (up) 1 else -1)
            for (line in 0..2) {
                val start = if (turning) int(0, 3) else if (up) int(1, 2) else int(3, 4)
                for (k in 0..2) {
                    val v = if (turning) mod(start + step * k, 4) else start + step * k
                    val r = if (rows) line else k
                    val c = if (rows) k else line
                    g[r * 3 + c] = v
                }
            }
        }
        Rule.RowSum, Rule.ColSum -> {
            val pairs = listOf(1 to 1, 1 to 2, 2 to 1, 1 to 3, 3 to 1, 2 to 2)
            val rows = rule == Rule.RowSum
            for (line in 0..2) {
                val (x, y) = pairs[int(0, 5)]
                val v = intArrayOf(x, y, x + y)
                for (k in 0..2) g[if (rows) line * 3 + k else k * 3 + line] = v[k]
            }
        }
    }
    return g
}

private fun noun(a: Int) = when (a) {
    shapeA -> "Shape"
    countA -> "Count"
    fillA -> "Fill"
    colourA -> "Colour"
    else -> "Direction"
}

private fun valueName(a: Int, v: Int) = when (a) {
    shapeA -> "a " + shapeName(v)
    countA -> v.toString()
    fillA -> listOf("a solid", "an outline", "a striped")[mod(v, 3)]
    colourA -> listOf("a green", "a blue", "an orange", "a red")[mod(v, 4)]
    else -> "${90 * v}°"
}

private fun explain(a: Int, rule: Rule, g: IntArray): String {
    val n = noun(a) + ": "
    return when (rule) {
        Rule.RowConstant -> n + "the same along each row, different from row to row."
        Rule.ColConstant -> n + "the same down each column, different from column to column."
        Rule.Latin -> {
            val items = valueName(a, g[0]) + ", " + valueName(a, g[1]) + " and " + valueName(a, g[2])
            when (a) {
                shapeA -> n + "each row and each column has $items."
                countA -> n + "each row and each column has $items of them."
                else -> n + "each row and each column has $items figure."
            }
        }
        Rule.RowStep, Rule.ColStep -> {
            val rows = rule == Rule.RowStep
            val step = if (rows) g[1] - g[0] else g[3] - g[0]
            val where = if (rows) " along each row." else " down each column."
            if (a == turnA) n + "the triangle turns 90° " + (if (mod(step, 4) == 1) "clockwise" else "anticlockwise") + where
            else n + (if (step > 0) "goes up by one" else "goes down by one") + where
        }
        Rule.RowSum -> n + "in each row the third is the sum of the first two."
        Rule.ColSum -> n + "in each column the third is the sum of the first two."
        Rule.Constant -> n + "stays the same."
    }
}

// Every value the ninth cell could take under some rule, given the first eight.
internal fun predictAttribute(known: IntArray, domain: Int, attribute: Int): List<Int> {
    val lo = lowest(attribute)
    val hi = lo + domain - 1
    fun g(r: Int, c: Int) = known[r * 3 + c]
    val out = mutableSetOf<Int>()
    fun add(v: Int) {
        if (v in lo..hi) out.add(v)
    }
    if (known.all { it == known[0] }) add(known[0])
    if (g(0, 0) == g(0, 1) && g(0, 1) == g(0, 2) && g(1, 0) == g(1, 1) && g(1, 1) == g(1, 2) && g(2, 0) == g(2, 1)) add(g(2, 0))
    if (g(0, 0) == g(1, 0) && g(1, 0) == g(2, 0) && g(0, 1) == g(1, 1) && g(1, 1) == g(2, 1) && g(0, 2) == g(1, 2)) add(g(0, 2))
    if (attribute != turnA) {
        for (s in listOf(-1, 1)) {
            val cls = intArrayOf(-1, -1, -1)
            var fits = true
            var i = 0
            while (i < 8 && fits) {
                val k = mod(i / 3 + s * (i % 3), 3)
                if (cls[k] < 0) cls[k] = known[i] else fits = cls[k] == known[i]
                i++
            }
            fits = fits && cls.all { it >= 0 } && cls[0] != cls[1] && cls[1] != cls[2] && cls[0] != cls[2]
            if (fits) add(cls[mod(2 + s * 2, 3)])
        }
    }
    if (attribute == countA || attribute == turnA) {
        val turning = attribute == turnA
        fun diff(a: Int, b: Int) = if (turning) mod(b - a, 4) else b - a
        fun next(v: Int, step: Int) = if (turning) mod(v + step, 4) else v + step
        val rs = diff(g(0, 0), g(0, 1))
        if (rs != 0 && diff(g(0, 1), g(0, 2)) == rs && diff(g(1, 0), g(1, 1)) == rs && diff(g(1, 1), g(1, 2)) == rs &&
            diff(g(2, 0), g(2, 1)) == rs) add(next(g(2, 1), rs))
        val cs = diff(g(0, 0), g(1, 0))
        if (cs != 0 && diff(g(1, 0), g(2, 0)) == cs && diff(g(0, 1), g(1, 1)) == cs && diff(g(1, 1), g(2, 1)) == cs &&
            diff(g(0, 2), g(1, 2)) == cs) add(next(g(1, 2), cs))
    }
    if (attribute == countA && g(0, 2) == g(0, 0) + g(0, 1) && g(1, 2) == g(1, 0) + g(1, 1)) add(g(2, 0) + g(2, 1))
    if (attribute == countA && g(2, 0) == g(0, 0) + g(1, 0) && g(2, 1) == g(0, 1) + g(1, 1)) add(g(0, 2) + g(1, 2))
    return out.sorted()
}

private fun code(f: IntArray) = f.joinToString("")

private fun fair(cells: List<IntArray>): Boolean {
    for (a in 0 until 5) {
        val known = IntArray(8) { cells[it][a] }
        val p = predictAttribute(known, domain(a), a)
        if (p.size != 1 || p[0] != cells[8][a]) return false
    }
    return true
}

private fun rowsIdentical(cells: List<IntArray>) = (0..2).all { c ->
    cells[c].contentEquals(cells[3 + c]) && cells[c].contentEquals(cells[6 + c])
}

// Four wrong figures, each the answer with one attribute changed; sometimes the figure left of the gap.
private fun Draws.distractors(cells: List<IntArray>, varying: List<Int>): List<IntArray> {
    val answer = cells[8]
    val constants = (0 until 5).filter { it !in varying }.toMutableList()
    shuffle(constants)
    val order = varying + constants
    val alternatives = mutableListOf<List<Int>>()
    for (a in order) {
        val seen = mutableListOf<Int>()
        val unseen = mutableListOf<Int>()
        if (a != turnA || answer[shapeA] == triangle) {
            for (v in domainValues(a)) {
                if (v == answer[a]) continue
                val inGrid = (0 until 8).any { cells[it][a] == v }
                (if (inGrid) seen else unseen).add(v)
            }
        }
        shuffle(seen)
        shuffle(unseen)
        alternatives.add(seen + unseen)
    }
    val wrong = mutableListOf<IntArray>()
    fun tryAdd(f: IntArray) {
        if (wrong.size < 4 && !f.contentEquals(answer) && wrong.none { it.contentEquals(f) }) wrong.add(f)
    }
    if (chance(0.5)) tryAdd(cells[7])
    var round = 0
    while (wrong.size < 4 && round < 6) {
        for (i in order.indices) {
            if (round >= alternatives[i].size) continue
            val f = answer.copyOf()
            f[order[i]] = alternatives[i][round]
            tryAdd(f)
        }
        round++
    }
    return wrong
}

internal fun Draws.matrixPuzzle(tier0: Int): MatrixPuzzle {
    val tier = tier0.coerceIn(1, 4)
    var last: MatrixPuzzle? = null
    repeat(200) {
        val attributes = mutableListOf(shapeA, countA, fillA, colourA)
        shuffle(attributes)
        var varying = attributes.take(tier).toMutableList()
        var triangles = false
        if (tier >= 3 && chance(0.4)) {
            val others = mutableListOf(countA, fillA, colourA)
            shuffle(others)
            varying = others.take(tier - 1).toMutableList()
            varying.add(turnA)
            triangles = true
        }
        val rules = Array(5) { Rule.Constant }
        for (a in varying) {
            rules[a] = when (a) {
                turnA -> if (chance(0.5)) Rule.RowStep else Rule.ColStep
                countA -> if (tier >= 3) listOf(Rule.Latin, Rule.RowStep, Rule.ColStep, Rule.RowSum, Rule.ColSum, Rule.RowConstant)[int(0, 5)]
                else listOf(Rule.RowConstant, Rule.ColConstant, Rule.Latin, Rule.RowStep, Rule.ColStep)[int(0, 4)]
                else -> listOf(Rule.RowConstant, Rule.ColConstant, Rule.Latin, Rule.Latin)[int(0, if (tier >= 2) 3 else 2)]
            }
        }
        val grids = Array(5) { IntArray(9) }
        for (a in 0 until 5) {
            if (a == shapeA && triangles) grids[a].fill(triangle)
            else if (a == turnA && rules[a] == Rule.Constant) {
                val allTriangles = rules[shapeA] == Rule.Constant && grids[shapeA][0] == triangle
                grids[a].fill(if (allTriangles) int(0, 3) else 0)
            } else grids[a] = fillGrid(a, rules[a])
        }
        val cells = List(9) { c -> IntArray(5) { a -> grids[a][c] } }
        if (!fair(cells) || (tier > 1 && rowsIdentical(cells))) {
            last = MatrixPuzzle(cells.map(::code).toTypedArray(), emptyArray(), 0, 1, emptyArray())
            return@repeat
        }
        val explanation = varying.map { explain(it, rules[it], grids[it]) } + "Everything else stays the same."
        val choices = distractors(cells, varying).toMutableList()
        val correct = int(0, 4)
        choices.add(correct, cells[8])
        return MatrixPuzzle(cells.map(::code).toTypedArray(), choices.map(::code).toTypedArray(), correct, tier,
            explanation.toTypedArray())
    }
    return last!!
}

// The puzzles per tier: 2/15 at level 1, a fifth at level 4, the rest split.
internal fun matrixPaperTiers(count0: Int): List<Int> {
    val count = maxOf(0, count0)
    val first = count * 2 / 15
    val last = count / 5
    val second = (count - first - last) / 2
    return listOf(first, second, count - first - last - second, last)
}

@JsExport
fun matrixPaper(stream: PracticeRandom, count: Int = 15): Array<MatrixPuzzle> {
    val rng = Draws(stream)
    val paper = mutableListOf<MatrixPuzzle>()
    val keys = mutableSetOf<String>()
    val sizes = matrixPaperTiers(count)
    for (t in 0 until 4) repeat(sizes[t]) {
        var p = rng.matrixPuzzle(t + 1)
        var tries = 0
        while (tries < 20 && p.cells.joinToString("") in keys) {
            p = rng.matrixPuzzle(t + 1)
            tries++
        }
        keys.add(p.cells.joinToString(""))
        paper.add(p)
    }
    return paper.toTypedArray()
}
