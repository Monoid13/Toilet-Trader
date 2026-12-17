@file:OptIn(ExperimentalJsExport::class)

@JsExport
class ChainStep(val text: String, val value: Int)

@JsExport
class ChainPuzzle(val number: Int, val tier: Int, val start: Int, val steps: Array<ChainStep>) {
    val answer = steps.last().value
    var given = ""
    var grade = ""
}

private class Operation(val sign: Char, val range: IntRange, val divisors: List<Int> = emptyList()) {
    fun draw(rng: Draws) = if (sign == '÷') rng.pick(divisors) else rng.int(range.first, range.last)
    fun step(value: Int, n: Int): ChainStep {
        val result = when (sign) {
            '+' -> value + n
            '−' -> value - n
            '×' -> value * n
            else -> value / n
        }
        return ChainStep("$sign $n", result)
    }
}

private fun operations(value: Int, tier: Int): List<Operation> {
    val options = mutableListOf<Operation>()
    fun add(sign: Char, low: Int, high: Int) {
        if (low <= high) options.add(Operation(sign, low..high))
    }
    fun sums(lo: Int, hi: Int) {
        add('+', lo, minOf(hi, 999 - value))
        add('−', lo, minOf(hi, value - 1))
    }
    fun products(lo: Int, hi: Int) {
        add('×', lo, minOf(hi, 999 / value))
        val divisors = (lo..hi).filter { value % it == 0 }
        if (divisors.isNotEmpty()) options.add(Operation('÷', lo..hi, divisors))
    }
    sums(10, 99)
    if (tier >= 2) products(2, 5)
    if (tier == 3) {
        products(6, 9)
        sums(100, 999)
    }
    return options
}

private fun Draws.chainStep(value: Int, tier: Int, previous: String): ChainStep {
    val options = operations(value, tier)
    repeat(20) {
        val op = pick(options)
        val step = op.step(value, op.draw(this))
        if (step.text != previous) return step
    }
    for (op in options) for (n in op.range) {
        if (op.sign == '÷' && value % n != 0) continue
        val step = op.step(value, n)
        if (step.text != previous) return step
    }
    error("No valid step from $value")
}

internal fun Draws.chain(index: Int): ChainPuzzle {
    val tier = index / 4 + 1
    val start = int(12, if (tier == 3) 199 else 99)
    var value = start
    var previous = ""
    val steps = Array(2 + 2 * tier) {
        val step = chainStep(value, tier, previous)
        value = step.value
        previous = step.text
        step
    }
    return ChainPuzzle(index + 1, tier, start, steps)
}

// The view schedules one timer at a time. A zero delay means wait for input.
@JsExport
class ChainGame(stream: PracticeRandom, private val changed: (Int, String, Boolean) -> Unit) {
    private val rng = Draws(stream)
    private var puzzles = emptyArray<ChainPuzzle>()
    private val completed = mutableListOf<ChainPuzzle>()
    private val current get() = puzzles.getOrNull(index)
    private var showing = false
    private var shownStart = false
    val total = 12
    var paceMs = 1000
        set(value) {
            field = value.coerceIn(400, 4000)
        }
    var running = false
        private set
    var finished = false
        private set
    var phase = "show"
        private set
    var index = 0
        private set
    var stepIndex = -1
        private set
    var input = ""
        private set
    val stepCount get() = current?.steps?.size ?: 0
    val showText: String get() = when {
        !showing -> ""
        stepIndex < 0 -> current!!.start.toString()
        else -> current!!.steps[stepIndex].text
    }
    val correct get() = completed.count { it.grade == "correct" }
    val wrong get() = completed.count { it.grade == "wrong" }
    val skipped get() = completed.count { it.grade == "skipped" }
    val score get() = correct
    val last get() = completed.lastOrNull()
    val review get() = completed.toTypedArray()

    fun start() {
        puzzles = Array(total) { rng.chain(it) }
        completed.clear()
        index = 0
        running = true
        finished = false
        beginChain("")
    }

    private fun beginChain(grade: String) {
        phase = "show"
        stepIndex = -1
        showing = false
        shownStart = false
        input = ""
        changed(600, grade, false)
    }

    fun advance() {
        if (!running || phase != "show") return
        if (showing) {
            showing = false
            changed(120, "", false)
            return
        }
        if (shownStart) stepIndex++
        shownStart = true
        showing = stepIndex < stepCount
        if (!showing) phase = "answer"
        changed(if (showing) paceMs else 0, "", false)
    }

    fun pressKey(key: String) {
        if (!running || phase != "answer") return
        if (key != "clear" && key != "back" && (key.length != 1 || key[0] !in '0'..'9')) return
        input = memoryInput(input, key, 4)
        changed(0, "", false)
    }

    fun submit() {
        if (input.isNotEmpty()) record(false)
    }

    fun skip() = record(true)

    private fun record(skip: Boolean) {
        if (!running || phase != "answer") return
        val puzzle = current!!
        puzzle.given = if (skip) "" else input
        puzzle.grade = when {
            skip -> "skipped"
            input.toIntOrNull() == puzzle.answer -> "correct"
            else -> "wrong"
        }
        completed.add(puzzle)
        input = ""
        phase = "reveal"
        if (puzzle.grade == "correct") proceed(puzzle.grade) else changed(0, puzzle.grade, false)
    }

    fun next() {
        if (running && phase == "reveal") proceed("")
    }

    private fun proceed(grade: String) {
        if (index + 1 == total) finish(grade) else {
            index++
            beginChain(grade)
        }
    }

    fun stop() {
        if (running) finish("")
    }

    private fun finish(grade: String) {
        showing = false
        running = false
        finished = true
        changed(0, grade, true)
    }

    fun reset() {
        showing = false
        puzzles = emptyArray()
        completed.clear()
        index = 0
        phase = "show"
        running = false
        finished = false
        changed(0, "", false)
    }
}
