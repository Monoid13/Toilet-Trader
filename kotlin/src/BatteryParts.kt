@file:OptIn(ExperimentalJsExport::class)

import kotlin.math.pow

// Battery: five short games back to back, each out of 100: Target, Code Match,
// Hidden Figure, Balloon and Window.
@JsExport
fun batteryName(part: Int) = listOf("Target", "Code Match", "Hidden Figure", "Balloon", "Window").getOrElse(part) { "" }

@JsExport
fun batterySeconds(part: Int) = listOf(120, 75, 120, 90, 45).getOrElse(part) { 0 }

// Each part's raw result scaled to 0-100: Target 12.5 a solve, Code 4 a net
// right answer, Figure 100 × points / 24, Balloon 100 × banked / 64, Window 2.5 a hit.
@JsExport
fun batteryScore(part: Int, raw: Double): Int {
    val score = when (part) {
        0 -> 12.5 * raw
        1 -> 4.0 * raw
        2 -> 100.0 * raw / 24.0
        3 -> 100.0 * raw / 64.0
        4 -> 2.5 * raw
        else -> return 0
    }
    return cLround(score.coerceIn(0.0, 100.0)).toInt()
}

// ---- Target ----

// a op b for op "+", "-", "*" or "/"; -1 for an inexact division or a result below zero.
@JsExport
fun targetCombine(a: Int, b: Int, op: String): Int = when (op) {
    "+" -> a + b
    "-" -> if (a - b >= 0) a - b else -1
    "*" -> a * b
    "/" -> if (b != 0 && a % b == 0) a / b else -1
    else -> -1
}

private class Term(val value: Int, val text: String, val compound: Boolean)

private fun symbol(op: String) = when (op) {
    "+" -> " + "
    "-" -> " − "
    "*" -> " × "
    else -> " ÷ "
}

private fun wrap(t: Term) = if (t.compound) "(${t.text})" else t.text

// Every value reachable using all of the terms, keeping the first expression found for each.
private fun reach(terms: List<Term>, out: MutableMap<Int, String>, wanted: Int): Boolean {
    if (terms.size == 1) {
        if (wanted < 0 || terms[0].value == wanted) {
            out.getOrPut(terms[0].value) { terms[0].text }
            if (wanted >= 0) return true
        }
        return false
    }
    for (i in terms.indices) for (j in terms.indices) {
        if (i == j) continue
        val rest = terms.filterIndexed { k, _ -> k != i && k != j }.toMutableList()
        for (op in listOf("+", "-", "*", "/")) {
            if ((op == "+" || op == "*") && j < i) continue
            val v = targetCombine(terms[i].value, terms[j].value, op)
            if (v < 0 || v > 10000) continue
            rest.add(Term(v, wrap(terms[i]) + symbol(op) + wrap(terms[j]), true))
            if (reach(rest, out, wanted)) return true
            rest.removeAt(rest.lastIndex)
        }
    }
    return false
}

private fun terms(numbers: List<Int>) = numbers.map { Term(it, it.toString(), false) }

// A way to make the target using every number once with whole-number steps, or null.
internal fun solveTarget(numbers: List<Int>, target: Int): String? {
    if (numbers.isEmpty()) return null
    val out = mutableMapOf<Int, String>()
    reach(terms(numbers), out, target)
    return out[target]?.let { "$it = $target" }
}

@JsExport
class TargetPuzzle internal constructor(val numbers: Array<Int>, val target: Int, val solution: String)

// Four numbers from 1 to 12 and a reachable target from 10 to 99 other than their sum.
internal fun Draws.targetPuzzle(): TargetPuzzle {
    while (true) {
        val numbers = List(4) { int(1, 12) }
        val all = mutableMapOf<Int, String>()
        reach(terms(numbers), all, -1)
        val sum = numbers.sum()
        val targets = all.keys.sorted().filter { it in 10..99 && it != sum }
        if (targets.isEmpty()) continue
        val target = pick(targets)
        return TargetPuzzle(numbers.toTypedArray(), target, all.getValue(target) + " = $target")
    }
}

@JsExport
fun targetPuzzle(stream: PracticeRandom) = Draws(stream).targetPuzzle()

// ---- Code Match ----

private const val codeAlphabet = "ABCDEFGHJKLMNPQRSTUVWXYZ0123456789"
private val twins = listOf('S' to "58", '5' to "S6", 'B' to "8R", '8' to "B3", 'O' to "0QD", '0' to "OD8", 'Z' to "27",
    '2' to "Z7", 'G' to "6C", '6' to "G8", 'E' to "FB", 'F' to "EP", 'P' to "RF", 'R' to "PB", 'M' to "NW", 'N' to "MH",
    'U' to "VW", 'V' to "UY", 'W' to "VM", 'Q' to "O0", 'C' to "GO", 'D' to "0O", '1' to "7L", '7' to "1T",
    'T' to "7Y", 'Y' to "VT", 'K' to "XH", 'X' to "KY", 'H' to "NK", 'A' to "4R", '4' to "A9", '9' to "4G",
    '3' to "8E", 'J' to "U1", 'L' to "1E")

private fun Draws.lookAlike(c: Char): Char {
    val options = twins.firstOrNull { it.first == c }?.second ?: return if (c == 'A') 'R' else 'A'
    return options[int(0, options.length - 1)]
}

@JsExport
class CodeItem internal constructor(val code: String, val choices: Array<String>, val correct: Int)

// The code and three near copies: a look-alike character or two neighbours swapped.
internal fun Draws.codeItem(): CodeItem {
    val code = buildString {
        for (i in 0 until 8) append(if (i == 3) '-' else codeAlphabet[int(0, codeAlphabet.length - 1)])
    }
    val seen = mutableSetOf(code)
    val choices = mutableListOf(code)
    while (choices.size < 4) {
        val copy = code.toCharArray()
        val pos = int(0, 7)
        if (pos == 3) continue
        if (chance(0.65)) {
            copy[pos] = lookAlike(copy[pos])
        } else {
            val next = pos + 1
            if (next == 3 || next > 7) continue
            val t = copy[pos]
            copy[pos] = copy[next]
            copy[next] = t
        }
        val text = copy.concatToString()
        if (seen.add(text)) choices.add(text)
    }
    shuffle(choices)
    return CodeItem(code, choices.toTypedArray(), choices.indexOf(code))
}

@JsExport
fun codeItem(stream: PracticeRandom) = Draws(stream).codeItem()

// ---- Hidden Figure ----

@JsExport
class BatteryFigure(val shape: Int, val colour: Int, val fill: Int)

@JsExport
fun figureMatches(a: BatteryFigure, b: BatteryFigure) =
    (if (a.shape == b.shape) 1 else 0) + (if (a.colour == b.colour) 1 else 0) + (if (a.fill == b.fill) 1 else 0)

@JsExport
fun hiddenFigure(stream: PracticeRandom): BatteryFigure {
    val rng = Draws(stream)
    val shape = rng.int(0, 3)
    val colour = rng.int(0, 3)
    return BatteryFigure(shape, colour, rng.int(0, 2))
}

// 6 for one guess, one fewer per extra guess, at least 1.
@JsExport
fun figurePoints(guesses: Int) = if (guesses <= 0) 0 else maxOf(1, 7 - guesses)

// ---- Balloon ----

// The pump on which each balloon bursts, uniform from 1 to 32.
@JsExport
fun burstPoints(stream: PracticeRandom, count: Int = 8): Array<Int> {
    val rng = Draws(stream)
    return Array(count) { rng.int(1, 32) }
}

// ---- Window ----

// The window's side as a share of the area after `level` net hits: 0.32 × 0.9^level, at least 0.035.
@JsExport
fun windowSide(level: Int) = maxOf(0.035, 0.32 * 0.9.pow(maxOf(0, level)))

@JsExport
class Spot(val x: Double, val y: Double)

// A random centre for the window, kept inside the area: x and y in 0..1.
@JsExport
fun windowSpot(stream: PracticeRandom, side: Double): Spot {
    val half = (side / 2.0).coerceIn(0.0, 0.5)
    val rng = Draws(stream)
    val x = rng.real(half, 1.0 - half)
    return Spot(x, rng.real(half, 1.0 - half))
}
