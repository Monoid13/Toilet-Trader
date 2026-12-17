import kotlin.math.abs

private val numeral = Regex("""[+-]?(?:\d{1,3}(?:,\d{3})+|\d+)(?:\.\d*)?|[+-]?\.\d+""")

internal data class Card(
    val topic: String, val prompt: String, val answer: String, val why: String = "",
    val options: List<String> = emptyList(), val id: String = "", val tolerance: Double = 0.0,
    val level: String = "", val points: Int = 1, val loose: Double = tolerance, val exact: Double = Double.NaN
) {
    fun accepts(value: String, margin: Double = tolerance): Boolean {
        if (value.isBlank()) return false
        if (value.trim() == answer) return true
        if (options.isNotEmpty()) return false
        fun number(s: String): Double? {
            val parts = s.trim().replace("−", "-").removeSuffix("%").split('/')
            if (parts.size > 2 || parts.any { !it.trim().matches(numeral) }) return null
            val nums = parts.map { it.trim().replace(",", "").toDoubleOrNull() ?: return null }
            val scale = if (s.endsWith("%") && !answer.endsWith("%")) 100.0 else 1.0
            return (nums[0] / (nums.getOrNull(1) ?: 1.0) / scale).takeIf { it.isFinite() }
        }
        val given = number(value) ?: return false
        val exact = if (exact.isNaN()) number(answer) ?: return false else exact
        return abs(given - exact) <= margin + if (margin > 0) 1e-9 else 0.0
    }
}

internal data class Response(val card: Card, val value: String?, val reached: Boolean) {
    val right = value != null && card.accepts(value)
    val close = !right && value != null && card.accepts(value, card.loose)
}

internal class Round(
    val key: String, val cards: List<Card>, val plan: Plan, now: Long,
    private val penalty: Boolean = false
) {
    init { require(cards.isNotEmpty() && plan.count == cards.size) }
    val answers = mutableListOf<Response>()
    val current get() = cards.getOrNull(answers.size)
    val complete get() = current == null
    var revealed = false
    val choicesVisible get() = !plan.discussion || revealed
    val second get() = plan.secondSeconds > 0 && answers.size >= plan.split
    val duration get() = if (second) plan.secondSeconds else plan.seconds
    private var deadline = now + duration * 1000L
    fun remaining(now: Long) = ((deadline - now + 999) / 1000).toInt().coerceAtLeast(0)
    val correct get() = answers.count { it.right }
    val skipped get() = answers.count { it.reached && it.value == null }
    val wrong get() = answers.count { !it.right && it.value != null }
    val score get() = answers.sumOf { if (it.right) it.card.points.toDouble() else if (it.close) it.card.points / 2.0 else 0.0 } - if (penalty) wrong else 0
    val history get() = if (key in formats) 10.0 * correct / cards.size else score.toDouble()

    private fun pad(end: Int) {
        while (answers.size < end) answers.add(Response(cards[answers.size], null, false))
    }
    fun finish() = pad(cards.size)

    fun expire(now: Long): Boolean {
        if (complete || duration == 0 || now < deadline) return false
        if (plan.secondSeconds > 0 && !second) {
            pad(plan.split)
            deadline += 1000L * plan.secondSeconds
            revealed = false
            if (now < deadline) return true
        }
        finish()
        return true
    }

    fun submit(value: String?, now: Long) {
        if (complete || expire(now) || value != null && !choicesVisible) return
        val wasSecond = second
        answers.add(Response(cards[answers.size], value, true))
        revealed = false
        if (!wasSecond && second) deadline = now + 1000L * duration
    }
}
