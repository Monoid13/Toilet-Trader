@file:OptIn(ExperimentalJsExport::class)

import kotlin.math.roundToInt

@JsExport
class Arrow(val centreLeft: Boolean, val flanksLeft: Boolean, val red: Boolean) {
    val answerLeft = centreLeft != red
}

@JsExport
fun arrowTrials(stream: PracticeRandom, count: Int): Array<Arrow> {
    val rng = Draws(stream)
    var redRun = 0
    return Array(count.coerceAtLeast(0)) {
        val centre = rng.chance()
        val flank = if (rng.chance()) centre else !centre
        val red = redRun < 3 && rng.chance(1.0 / 3)
        redRun = if (red) redRun + 1 else 0
        Arrow(centre, flank, red)
    }
}

@JsExport
fun reactionDelay(stream: PracticeRandom): Int = Draws(stream).int(1500, 5000)

@JsExport
fun twoRulesSeconds(): Int = 90

@JsExport
class SwitchTrial(val digit: Int, val rule: Int, val switched: Boolean,
                  val answerLeft: Boolean, val incongruent: Boolean)

private fun left(rule: Int, digit: Int): Boolean = when (rule) {
    0 -> digit % 2 == 1
    1 -> digit < 5
    else -> digit == 2 || digit == 3 || digit == 7
}

@JsExport
fun switchTrials(stream: PracticeRandom, phase: Int, count: Int): Array<SwitchTrial> {
    val rng = Draws(stream)
    val digits = listOf(1, 2, 3, 4, 6, 7, 8, 9)
    var previous: SwitchTrial? = null
    var run = 0
    return Array(count.coerceIn(0, 2000)) { i ->
        val last = previous
        val rule = when {
            phase <= 0 -> (i / 2) % 2
            last == null -> rng.int(0, if (phase >= 2) 2 else 1)
            !rng.chance(if (phase >= 2) 0.6 else 0.5) -> last.rule
            phase == 1 -> 1 - last.rule
            else -> (last.rule + rng.int(1, 2)) % 3
        }
        val different = rng.chance()
        val other = if (rule == 0) 1 else 0
        val options = digits.filter {
            val answer = left(rule, it)
            (run < 4 || answer != last?.answerLeft) && (answer != left(other, it)) == different
        }
        val digit = rng.pick(options.filter { it != last?.digit }.ifEmpty { options })
        val answer = left(rule, digit)
        run = if (answer == last?.answerLeft) run + 1 else 1
        SwitchTrial(digit, rule, last != null && rule != last.rule, answer, different).also { previous = it }
    }
}

@JsExport
class BackBlock(val n: Int, val letters: Array<String>, val target: Array<Boolean>, val lure: Array<Boolean>)

private fun block(rng: Draws, n: Int): BackBlock {
    val alphabet = listOf("B", "D", "G", "P", "T", "V", "K", "H")
    val size = 20 + n
    while (true) {
        val eligible = (n until size).toMutableList()
        rng.shuffle(eligible)
        val target = Array(size) { false }
        val lure = Array(size) { false }
        for (i in eligible.take(6)) target[i] = true
        for (i in eligible.drop(6).filter { n >= 2 || it > n }.take(3)) lure[i] = true
        val letters = mutableListOf<String>()
        for (i in 0 until size) {
            val j = i - n
            val match = letters.getOrNull(j)
            if (target[i]) {
                letters.add(letters[j])
                continue
            }
            // Preserve duplicate neighbours and their order when drawing lures.
            val neighbours = listOfNotNull(if (n >= 2) letters.getOrNull(j + 1) else null, letters.getOrNull(j - 1))
            val options = if (lure[i]) neighbours.filter { it != match }
                          else alphabet.filter { it != match && it !in neighbours }
            if (options.isEmpty()) break
            letters.add(rng.pick(options))
        }
        if (letters.size == size) return BackBlock(n, letters.toTypedArray(), target, lure)
    }
}

@JsExport
fun lookBackBlocks(stream: PracticeRandom): Array<BackBlock> {
    val rng = Draws(stream)
    return Array(3) { block(rng, it + 1) }
}

@JsExport
fun averageMs(answers: dynamic): Int {
    var count = 0
    var total = 0.0
    for (i in 0 until (answers.length as Int)) {
        if (answers[i].right as Boolean) {
            total += answers[i].ms as Double
            count++
        }
    }
    return if (count == 0) 0 else (total / count).roundToInt()
}

@JsExport
fun accuracy(answers: dynamic): String {
    val size = answers.length as Int
    if (size == 0) return "–"
    val right = (0 until size).count { answers[it].right as Boolean }
    return (100.0 * right / size).roundToInt().toString() + "%"
}
