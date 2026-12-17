@file:OptIn(ExperimentalJsExport::class)

internal enum class Skill {
    Routes, Draw, Logic, Maths, Pattern, Trace, Shift, Probability, Algorithms,
    Inference, Arithmetic, Sequences, Estimates
}

@JsExport
class Plan internal constructor(
    val split: Int, val count: Int, val seconds: Int,
    val secondSeconds: Int, val discussion: Boolean
)

internal class Format(
    val first: Skill, firstCount: Int = 10, seconds: Int = 180,
    val second: Skill? = null, secondCount: Int = 0,
    secondSeconds: Int = 0, discussion: Boolean = false
) {
    val plan = Plan(firstCount, firstCount + secondCount, seconds, secondSeconds, discussion)
}

internal val formats = mapOf(
    "routes" to Format(Skill.Routes),
    "samples" to Format(Skill.Draw),
    "logic" to Format(Skill.Logic),
    "maths" to Format(Skill.Maths),
    "pattern" to Format(Skill.Pattern),
    "trace" to Format(Skill.Trace),
    "shift" to Format(Skill.Shift),
    "imc" to Format(Skill.Logic, 8, 900, Skill.Maths, 7),
    "sig" to Format(Skill.Probability, 10, 3600, Skill.Routes, 7, discussion = true),
    "drw" to Format(Skill.Logic, 3, 2700, Skill.Probability, 3, discussion = true),
    "optiver" to Format(Skill.Sequences, 26, 1500),
    "jane" to Format(Skill.Probability, 4, 0, Skill.Logic, 4, discussion = true),
    "citadel" to Format(Skill.Probability, 5, 2700, Skill.Shift, 5, discussion = true),
    "hrt" to Format(Skill.Algorithms, 5, 0, Skill.Trace, 5, discussion = true),
    "jump" to Format(Skill.Inference, 4, 0, Skill.Algorithms, 4, discussion = true),
    "twosigma" to Format(Skill.Shift, 5, 0, Skill.Algorithms, 5, discussion = true),
    "akuna" to Format(Skill.Sequences, 30, 1680, Skill.Probability, 30),
    "flow" to Format(Skill.Arithmetic, 75, 600),
    "maven" to Format(Skill.Arithmetic, 50, 300, Skill.Probability, 20, 600),
    "xtx" to Format(Skill.Shift, 5, 0, Skill.Inference, 5, discussion = true),
    "fiverings" to Format(Skill.Estimates, 5, 300, Skill.Maths, 5, discussion = true),
    "deshaw" to Format(Skill.Logic, 4, 0, Skill.Inference, 4, discussion = true)
)

@JsExport
fun challengePlan(mode: String): Plan = formats[mode]?.plan ?: Plan(0, 0, 0, 0, false)

@JsExport
class Attempt(val total: Int, val right: Int, val skipped: Int, val unreached: Int) {
    val historyScore = if (total == 0) 0.0 else 10.0 * right / total
}

@JsExport
fun attempt(total: Int, score: Int, answers: Array<Int>): Attempt =
    Attempt(total, score, answers.count { it == -1 }, total - answers.size + answers.count { it == -2 })

@JsExport
fun expireSection(answers: Array<Int>, split: Int): Array<Int> =
    Array(maxOf(answers.size, split)) { if (it < answers.size) answers[it] else -2 }

@JsExport
fun sectionScore(paper: Array<Question>, answers: Array<Int>, start: Int, end: Int, level: String): String {
    var correct = 0
    var total = 0
    for (i in start until end) {
        if (level.isNotEmpty() && paper[i].level != level) continue
        total++
        if (i < answers.size && paper[i].correct == answers[i]) correct++
    }
    return "$correct / $total"
}
