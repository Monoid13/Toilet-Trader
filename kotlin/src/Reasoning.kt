import kotlin.math.abs

internal fun Draws.logic(slot: Int): Question {
    val q = Question("Logic Line")
    val count = if (slot < 3) 4 else slot + 2
    val order = "ABCDEF".take(count).toMutableList()
    shuffle(order)
    val pos = MutableList(count) { it }
    if (slot > 0) {
        val gap = if (slot == 3) int(1, 4) else 0
        if (gap == 0) {
            val i = int(0, count - 1)
            pos[0] = i
            pos[i] = 0
        }
        do {
            shuffle(pos, if (gap == 0) 1 else 0)
        } while ((1 until count).any { abs(pos[it] - pos[it - 1]) > count / 2 } ||
            pos.indices.all { pos[it] == it } || pos.indices.all { pos[it] == count - 1 - it } ||
            (gap != 0 && abs(pos.first() - pos.last()) != gap))
    }
    val clues = mutableListOf<String>()
    for (i in 1 until count) {
        val flip = chance()
        val a = pos[if (flip) i - 1 else i]
        val b = pos[if (flip) i else i - 1]
        val gap = abs(a - b)
        clues.add("${order[a]} is $gap " + (if (gap == 1) "place " else "places ") +
            (if (a < b) "before " else "after ") + order[b] + ".")
    }
    shuffle(clues)
    val target = pos.first()
    q.prompt = "$count runners finish without ties. " + clues.joinToString(" ")
    when (slot) {
        1, 4 -> {
            q.prompt += " What is the finishing position of ${order[target]}?"
            val ranks = pos.indices.filter { it != target }.toMutableList()
            shuffle(ranks)
            val options = (ranks.take(3) + target).sorted()
            q.correct = options.indexOf(target)
            q.choices = Array(4) { (options[it] + 1).toString() }
        }
        3 -> {
            q.prompt += " How many runners finish between ${order[target]} and ${order[pos.last()]}?"
            q.choices = arrayOf("0", "1", "2", "3")
            q.correct = abs(target - pos.last()) - 1
        }
        else -> {
            val index = if (slot == 2) target else int(0, 3)
            q.prompt += if (slot == 2) " Counting from last as 1, who is number ${count - index}?"
                        else " Who finishes in position ${index + 1}?"
            q.choices = arrayOf("A", "B", "C", "D")
            q.correct = order[index] - 'A'
        }
    }
    q.working = "Set ${order[target]} to 0. Add for later and subtract for earlier to get "
    q.working += pos.drop(1).joinToString(", ") {
        val diff = it - target
        "${order[it]} " + (if (diff > 0) "+" else "") + diff
    }
    q.working += ". From first to last: " + order.joinToString(" → ") + "."
    if (slot == 3) q.working += " Subtract one from the gap of ${q.correct + 1} to exclude the endpoints."
    if (slot == 2) q.working += " Count from the right to get ${q.choices[q.correct]}."
    return q
}

internal fun Draws.trace(slot: Int): Question {
    val q = Question("Code Trace")
    if (slot == 0 || slot == 2) {
        var x = int(4, if (slot == 0) 12 else 19)
        val n = if (slot == 0) 2 else 5
        val add = 2 * int(1, 3)
        q.prompt = "Set x = $x. Repeat $n times: if x is even, halve it. Otherwise set x to 2 × x + $add. What is the final x?"
        q.working = "Check parity again after each update: $x"
        repeat(n) {
            x = if (x % 2 == 1) 2 * x + add else x / 2
            q.working += " → $x"
        }
        return choices(q, x, x + 12)
    }
    val period = slot + 1
    val threshold: Int
    val add: Int
    val sub: Int
    if (slot == 1) {
        threshold = int(12, 28)
        add = int(3, 9)
        sub = int(4, 10)
    } else {
        val scale = int(2, 5)
        val rise = if (chance()) slot - 2 else 3
        add = rise * scale
        sub = (period - rise) * scale
        threshold = int(19, 36)
    }
    var value = int(threshold - sub, threshold + add - 1)
    val rounds = if (slot == 1) int(4, 5) else int(3 * period, 9 * period - 1)
    q.prompt = "Start at $value. Repeat $rounds times: if below $threshold, add $add. Otherwise subtract $sub. What is the final value?"
    val cycle = mutableListOf<Int>()
    q.working = if (slot == 1) "Compare before each update. At equality subtract: $value" else "One cycle: $value"
    repeat(if (slot == 1) rounds else period) {
        cycle.add(value)
        value += if (value < threshold) add else -sub
        q.working += " → $value"
    }
    if (slot == 1) {
        return choices(q, value, value + 12)
    }
    val remainder = rounds % period
    val answer = cycle[remainder]
    q.working += ". After ${rounds / period} full cycles, advance $remainder more to reach $answer."
    if (cycle.size == 5) {
        val remove = int(0, 3)
        cycle.removeAt(if (remove >= remainder) remove + 1 else remove)
    }
    shuffle(cycle)
    q.correct = cycle.indexOf(answer)
    q.choices = Array(4) { cycle[it].toString() }
    return q
}
