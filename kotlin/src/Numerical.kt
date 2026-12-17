import kotlin.math.abs

internal fun Draws.maths(slot: Int): Question {
    val q = Question("Exact Maths")
    if (slot >= 3) {
        val d = pick(listOf(10, 5, 4, 2))
        val part = int(6, 18)
        val extra = if (slot == 4) int(3, 14) else 0
        val answer = part * d
        q.prompt = "After a ${100 / d}% increase" + (if (extra > 0) " followed by adding $extra" else "") +
            ", the result is ${answer + part + extra}. Original value?"
        if (extra > 0) q.working = "Subtract $extra to get ${answer + part}. "
        q.working += "The increase adds one part to $d equal parts. Divide ${answer + part} by ${d + 1} " +
            "to get $part per part. The original was $answer."
        return choices(q, answer, answer + 100, preferred = listOf(answer - d, answer + d, answer - 2 * d,
            answer + 2 * d, answer - 3 * d, answer + 3 * d, (part + extra) * d))
    }
    if (slot == 2) {
        val pct = int(2, 8) * 5
        val units = int(6, 16)
        val extra = int(5, 24)
        val part = pct / 5 * units
        q.prompt = "$pct% of ${20 * units}, plus $extra = ?"
        q.working = "Divide by 20 to get 5%: $units. Multiply by ${pct / 5} to get $part. Add $extra for ${part + extra}."
        return choices(q, part + extra, part + extra + 20)
    }
    val a = if (slot == 0) int(5, 11) else int(12, 29)
    val b = int(4, 9)
    val delta = int(3, if (slot == 0) 9 else 21)
    val add = chance()
    val answer = a * b + if (add) delta else -delta
    q.prompt = "$a × $b " + (if (add) "+" else "−") + " $delta = ?"
    val base = a / 10 * 10
    q.working = "$a × $b"
    if (a != base && slot > 0) q.working += " = ${base * b} + ${(a - base) * b}"
    q.working += " = ${a * b}. " + (if (add) "Add" else "Subtract") + " $delta to get $answer."
    return choices(q, answer, answer + 20)
}

internal fun Draws.pattern(slot: Int): Question {
    val q = Question("Number Pattern")
    if (slot >= 2) {
        val growing = slot >= 3
        val growth = if (growing) int(1, 3) else 0
        val a = if (growing) int(2, 6) else int(3, 12)
        val b = if (growing) int(2, 6) else int(3, 12)
        // The fixed-step and growing templates consume their draws in
        // different orders. Preserve both orders for seeded papers.
        val nextOdd: Boolean
        var odd: Int
        var even: Int
        if (growing) {
            nextOdd = chance()
            odd = int(4, 16)
            even = int(86, 99)
        } else {
            odd = int(8, 27)
            even = int(82, 110)
            nextOdd = chance()
        }
        q.prompt = if (growing) "Odd positions rise, even ones fall. Each step size grows by " +
            (if (slot == 3) "$growth" else "a constant") + ". Next?\n"
            else "Odd and even positions each have a constant step. What comes next?\n"
        repeat(3) { i ->
            if (i != 0) q.prompt += ", "
            q.prompt += "$odd, $even"
            odd += a + i * growth
            even -= b + i * growth
        }
        if (!nextOdd) q.prompt += ", $odd"
        val answer = if (nextOdd) odd else even
        if (!growing) {
            q.working = "Odd positions rise by $a and even positions fall by $b. The next position is " +
                (if (nextOdd) "odd: ${odd - a} + $a" else "even: ${even + b} − $b") + " = $answer."
            return choices(q, answer, answer + 12)
        }
        val step = if (nextOdd) a else b
        val lastStep = step + 2 * growth
        val last = if (nextOdd) odd - lastStep else even + lastStep
        q.working = (if (nextOdd) "Odd positions rise" else "Even positions fall") +
            " by $step, then ${step + growth}, then $lastStep. So $last " +
            (if (nextOdd) "+" else "−") + " $lastStep = $answer."
        return choices(q, answer, answer + 12, preferred = listOf(-1, 1, -2, 2, -3, 3).map { answer + it * growth })
    }
    var a = if (slot == 0) int(3, 8) else int(11, 18)
    var b = -int(2, if (slot == 0) 6 else 10)
    if (a == -b) a++
    if (chance()) { val temp = a; a = b; b = temp }
    var value = int(32, 90)
    q.prompt = "Two fixed steps alternate. What comes next?\n$value"
    val steps = if (slot == 0) 4 else 5
    repeat(steps) {
        value += if (it % 2 == 1) b else a
        q.prompt += ", $value"
    }
    val next = if (steps % 2 == 1) b else a
    val answer = value + next
    q.working = "The differences repeat in pairs: $a, $b. Change $value by $next to get $answer."
    return choices(q, answer, answer + 12)
}

internal fun Draws.shift(slot: Int): Question {
    val q = Question("Data Shift")
    val count = int(4, if (slot == 0) 6 else 10)
    val mean = int(30, 80)
    val delta = int(1, if (slot == 0) 3 else 6) * if (chance()) 1 else -1
    q.prompt = "The mean of $count readings is $mean. "
    if (slot >= 3) {
        val old = int(41, 70)
        val change = if (mean + (count + 1) * delta > 14) delta else -delta
        val correction = int(3, 14) * if (change > 0) -1 else 1
        val replacement = old + correction
        val omitted = mean + (count + 1) * change - correction
        val finalMean = mean + change
        q.prompt += "Replace $old with $replacement " +
            if (slot == 3) "and add a reading of $omitted. New mean?"
            else "and add a reading to get a mean of $finalMean. What reading was added?"
        val answer = if (slot == 3) finalMean else omitted
        val corrected = count * mean + correction
        q.working = "Corrected total: ${count * mean} − $old + $replacement = $corrected. "
        q.working += if (slot == 3) "Add $omitted and divide by ${count + 1} to get $answer."
            else "The new total is ${count + 1} × $finalMean = ${corrected + omitted}. The difference is $answer."
        val gap = if (slot == 3) 1 else abs(correction)
        return choices(q, answer, answer + 32, preferred = listOf(answer + gap, answer - gap,
            answer + 2 * gap, answer - 2 * gap, answer + 1, answer - 1))
    }
    if (slot == 2) {
        val missing = mean + (count + 1) * abs(delta)
        val answer = mean + abs(delta)
        q.prompt += "An extra reading of $missing was omitted. What is the mean including it?"
        q.working = "The omitted reading is ${missing - mean} above the old mean. Spread the excess over all " +
            "${count + 1} readings to raise the mean by ${answer - mean} to $answer."
        return choices(q, answer, answer + 12)
    }
    val old = if (slot == 0) 50 else int(70, 104)
    val newValue = old + count * delta
    q.prompt += "One reading was recorded as $old but should be $newValue. What is the corrected mean?"
    q.working = "The total changes by ${newValue - old}. Divide by $count to get the change in the mean: " +
        "$delta. The new mean is ${mean + delta}."
    return choices(q, mean + delta, mean + delta + 12)
}
