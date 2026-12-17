@file:OptIn(ExperimentalJsExport::class, ExperimentalUnsignedTypes::class)

// Deterministic stand-in for the Qt stream. MT19937-64, including the same
// unsigned rejection boundary as the release build. Never use JS doubles
// for the low bits of an integer draw.
@JsExport
class TestStream {
    private val state = ULongArray(312)
    private var index = state.size

    init {
        state[0] = 123456789uL
        for (i in 1 until state.size) {
            val x = state[i - 1]
            state[i] = 6364136223846793005uL * (x xor (x shr 62)) + i.toULong()
        }
    }

    private fun next(): ULong {
        if (index == state.size) {
            for (i in state.indices) {
                val x = (state[i] and 0xffffffff80000000uL) or (state[(i + 1) % 312] and 0x7fffffffuL)
                val twist = if ((x and 1uL) == 0uL) 0uL else 0xb5026f5aa96619e9uL
                state[i] = state[(i + 156) % 312] xor (x shr 1) xor twist
            }
            index = 0
        }
        var x = state[index++]
        x = x xor ((x shr 29) and 0x5555555555555555uL)
        x = x xor ((x shl 17) and 0x71d67fffeda60000uL)
        x = x xor ((x shl 37) and 0xfff7eee000000000uL)
        return x xor (x shr 43)
    }

    fun drawInt(lo: Int, hi: Int): Int {
        val width = (hi - lo + 1).toULong()
        val threshold = (0uL - width) % width
        var r = next()
        while (r < threshold) r = next()
        return lo + (r % width).toInt()
    }

    fun drawChance(p: Double) = (next() shr 11).toDouble() / 9007199254740992.0 < p

    // These two banks belong to the host. Give the adapter known inputs,
    // exercising each possible correct index and signed sequence values.
    fun arithmeticItems(count: Int): dynamic = Array<Any>(count) { i ->
        val item = js("({})")
        item.text = "$i + 1"
        item.categoryName = "Arithmetic"
        item.answer = (i + 1).toString()
        item.correct = i % 5
        item.choices = Array(5) { j -> (i + 1 + j - i % 5).toString() }
        item
    }

    fun seriesItems(count: Int): dynamic = Array<Any>(count) { i ->
        val item = js("({})")
        item.shown = arrayOf(i, i - 4, i - 8)
        item.answer = i - 12
        item.rule = "Subtract 4"
        item.difficulty = i % 2 + 1
        item
    }
}

// Native v1.21.2 reference. Each fingerprint covers eight consecutive
// papers from a fresh stream. Hash UTF-8 bytes and one newline per field.
private val expected = mapOf(
    "routes" to 1370541485, "logic" to -1505767480, "samples" to 1431849988,
    "maths" to 85986126, "pattern" to 1523816788, "trace" to 316541778,
    "shift" to -2002145513, "imc" to 1515308497, "sig" to -220954441,
    "drw" to -1732906763, "jane" to 1986875987, "citadel" to -1822583024,
    "hrt" to 60097572, "jump" to -1223172159, "twosigma" to 495441831,
    "xtx" to 590144130, "fiverings" to 533080051, "deshaw" to 682985991
)

private fun checkPapers() {
    val hostModes = setOf("optiver", "akuna", "flow", "maven")
    check(expected.keys + hostModes == formats.keys)
    check(challengePaper(TestStream(), "unknown").isEmpty())
    for (mode in formats.keys) {
        val stream = TestStream()
        val plan = challengePlan(mode)
        var fingerprint = 0
        fun field(value: String) {
            for (byte in value.encodeToByteArray())
                fingerprint = 31 * fingerprint + (byte.toInt() and 255)
            fingerprint = 31 * fingerprint + 10
        }
        repeat(8) {
            val paper = challengePaper(stream, mode)
            check(paper.size == plan.count)
            check(paper.map { it.prompt }.toSet().size == paper.size)
            for ((i, q) in paper.withIndex()) {
                check(q.correct in 0..3 && q.choices.size == 4 && q.choices.toSet().size == 4)
                check(q.prompt.isNotBlank() && q.working.isNotBlank())
                if (mode in hostModes && i < plan.split) {
                    val answer = if (mode == "optiver" || mode == "akuna") i - 12 else i + 1
                    check(q.choices[q.correct] == answer.toString())
                }
                field(q.kind)
                field(q.level)
                field(q.prompt)
                field(q.working)
                field(q.correct.toString())
                q.choices.forEach(::field)
            }
        }
        if (mode in expected) check(fingerprint == expected[mode]) { "$mode changed: $fingerprint" }
    }
}

private fun checkAttention() {
    val stream = TestStream()
    for (phase in 0..2) {
        val trials = switchTrials(stream, phase, 400)
        check(trials.size == 400)
        for ((i, trial) in trials.withIndex()) {
            val digit = trial.digit
            check(digit in 1..9 && digit != 5)
            val answer = when (trial.rule) {
                0 -> digit in listOf(1, 3, 7, 9)
                1 -> digit <= 4
                2 -> digit in listOf(2, 3, 7)
                else -> error("unknown rule")
            }
            check(trial.answerLeft == answer)
            check(trial.switched == (i > 0 && trials[i - 1].rule != trial.rule))
            if (i >= 4) check((i - 4 until i).any { trials[it].answerLeft != answer })
        }
    }
    repeat(20) {
        for (block in lookBackBlocks(stream)) {
            check(block.letters.size == 20 + block.n)
            check(block.target.count { it } == 6 && block.lure.count { it } == 3)
            for (i in block.letters.indices) {
                fun matches(offset: Int) = offset > 0 && i >= offset && block.letters[i] == block.letters[i - offset]
                check(block.target[i] == matches(block.n))
                check(block.lure[i] == (!block.target[i] && (matches(block.n - 1) || matches(block.n + 1))))
            }
        }
    }
    val arrows = arrowTrials(stream, 400)
    for (a in arrows) check(a.answerLeft == (if (a.red) !a.centreLeft else a.centreLeft))
    check(arrows.toList().windowed(4).none { row -> row.all { it.red } })
    check(memoryCells(7, 49) { 0.45 }.toSet().size == 48)
    check(memoryDigits(4) { 0.01 } == "0000")
    check(memoryInput("078", "back", 4) == "07")
    check(reactionPoints(200.0) == 100 && reactionPoints(350.0) == 50 && reactionPoints(501.0) == 0)
    check(lookBackScore(3, 1, 6) == 33 && lookBackScore(1, 2, 6) == 0)
    check(towerPoints(true, 4, 3, 5.0, 10) == 105)
}

fun main() {
    checkPapers()
    checkAttention()
    val plan = challengePlan("maven")
    check(plan.split == 50 && plan.count == 70 && plan.seconds == 300 && plan.secondSeconds == 600)
    val expired = expireSection(arrayOf(1, -1, 2), plan.split)
    val result = attempt(plan.count, 2, expired)
    check(expired.size == 50 && expired.last() == -2)
    check(result.skipped == 1 && result.unreached == 67 && result.historyScore == 20.0 / 70)
    val paper = challengePaper(TestStream(), "logic")
    val answers = Array(paper.size) { paper[it].correct }
    check(sectionScore(paper, answers, 0, 10, "Stretch") == "4 / 4")
    check(sectionScore(paper, answers, 0, 5, "") == "5 / 5")
    println("Practice checks passed for ${formats.size} paper formats, attention drills, memory and scoring.")
}
