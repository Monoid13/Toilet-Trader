@file:OptIn(ExperimentalJsExport::class)

import kotlin.math.abs

@JsExport
class Question(val kind: String, var prompt: String = "", var working: String = "") {
    var choices: Array<String> = emptyArray()
    var correct: Int = 0
    var level: String = ""
}

internal tailrec fun gcd(a: Int, b: Int): Int = if (b == 0) a else gcd(b, a % b)

internal fun fraction(n: Int, d: Int): String {
    val g = gcd(n, d)
    return "${n / g}/${d / g}"
}

// Choose both the numeric rank and button. Prefer plausible mistakes and
// fill the remaining places with nearby counts, just as in the native paper.
internal fun Draws.choices(q: Question, answer: Int, total: Int, probability: Boolean = false,
                           preferred: List<Int> = emptyList()): Question {
    require(answer in 1 until total && total >= 5)
    var below = int(maxOf(0, 3 - (total - 1 - answer)), minOf(3, answer - 1))
    var above = 3 - below
    val counts = mutableListOf<Int>()
    fun offer(value: Int) {
        if (value !in 1 until total || value == answer || value in counts) return
        if (value < answer) {
            if (below == 0) return
            below--
        } else {
            if (above == 0) return
            above--
        }
        counts.add(value)
    }
    val mistakes = preferred.toMutableList()
    shuffle(mistakes)
    for (value in mistakes) offer(value)
    if (counts.size < 3) {
        val radius = (total / 5).coerceIn(3, 12)
        val nearby = (maxOf(1, answer - radius)..minOf(total - 1, answer + radius)).toMutableList()
        shuffle(nearby)
        for (value in nearby) offer(value)
    }
    q.correct = int(0, 3)
    counts.add(q.correct, answer)
    q.choices = Array(4) { if (probability) fraction(counts[it], total) else counts[it].toString() }
    return q
}

private fun Draws.arithmetic(item: dynamic): Question {
    val q = Question("Arithmetic", item.text, "${item.text} = ${item.answer}")
    q.level = item.categoryName
    val correct = item.correct as Int
    var omit = int(0, 3)
    if (omit >= correct) omit++
    q.choices = Array(4) { item.choices[if (it < omit) it else it + 1] as String }
    q.correct = if (correct > omit) correct - 1 else correct
    return q
}

private fun Draws.sequence(item: dynamic): Question {
    val shown = item.shown
    val last = (shown.length as Int) - 1
    val step = abs((shown[last] as Int) - (shown[last - 1] as Int))
    val q = Question("Sequences", (shown.join(", ") as String) + ", ?", item.rule)
    q.level = if (item.difficulty == 1) "Core" else "Stretch"
    val answer = item.answer as Int
    val gaps = mutableListOf(1, 2, 3, 5, 7, 10, maxOf(4, step))
    shuffle(gaps)
    q.correct = int(0, 3)
    val below = int(0, 3)
    val choices = mutableListOf<Int>()
    for (gap in gaps) {
        val value = answer + if (choices.size < below) -gap else gap
        if (value !in choices) choices.add(value)
        if (choices.size == 3) break
    }
    shuffle(choices)
    choices.add(q.correct, answer)
    q.choices = Array(4) { choices[it].toString() }
    return q
}

private fun Draws.reason(skill: Skill, slot: Int, index: Int, drill: Boolean): Question {
    val estimate = drill && (index == 5 || index == 8)
    return when (skill) {
        Skill.Routes -> routes(slot)
        Skill.Draw -> if (estimate) estimateDraw(slot) else samples(slot)
        Skill.Logic -> logic(slot)
        Skill.Maths -> maths(slot)
        Skill.Pattern -> pattern(slot)
        Skill.Trace -> trace(slot)
        Skill.Shift -> if (estimate) estimateMean(slot) else shift(slot)
        Skill.Probability -> if (index % 2 == 1) inference(slot) else samples(slot)
        Skill.Algorithms -> algorithms(slot)
        Skill.Inference -> inference(slot)
        Skill.Estimates -> if (index % 2 == 1) estimateDraw(slot.coerceIn(2, 3)) else estimateMean(slot.coerceIn(2, 3))
        else -> error("Unexpected reasoning skill")
    }
}

@JsExport
fun challengePaper(stream: dynamic, mode: String): Array<Question> {
    val spec = formats[mode] ?: return emptyArray()
    val rng = Draws(stream)
    val plan = spec.plan
    val paper = mutableListOf<Question>()
    val seen = mutableSetOf<String>()
    val drill = spec.second == null && plan.split == 10
    val slots = intArrayOf(0, 0, 1, 2, 1, 2, 3, 4, 3, 4)
    fun section(skill: Skill, count: Int) {
        when (skill) {
            Skill.Arithmetic -> {
                val raw = stream.arithmeticItems(count)
                for (i in 0 until count) {
                    var item = raw[i]
                    while (!seen.add(item.text as String)) item = stream.extraArithmetic(item.category)
                    paper.add(rng.arithmetic(item))
                }
            }
            Skill.Sequences -> {
                val raw = stream.seriesItems(count)
                for (i in 0 until count) paper.add(rng.sequence(raw[i]))
            }
            else -> for (i in 0 until count) {
                val slot = when {
                    drill -> slots[i]
                    count < 5 -> 5 - count + i
                    else -> i * 5 / count
                }
                var q: Question
                do {
                    q = rng.reason(skill, slot, i, drill)
                } while (!seen.add(q.prompt))
                q.level = when (slot) {
                    0 -> "Warm-up"
                    1, 2 -> "Core"
                    else -> "Stretch"
                }
                paper.add(q)
            }
        }
    }
    section(spec.first, plan.split)
    spec.second?.let { section(it, plan.count - plan.split) }
    return paper.toTypedArray()
}
