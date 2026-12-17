import kotlin.math.abs

private fun choose(n: Int, k: Int): Int {
    if (k !in 0..n) return 0
    var ways = 1
    for (j in 1..k) ways = ways * (n - j + 1) / j
    return ways
}

internal fun Draws.routes(slot: Int): Question {
    val q = Question("Route Count")
    val fixed = slot == 2 || slot == 3
    val dx = if (fixed && chance()) 1 else 0
    val dy = if (fixed) 1 - dx else 0
    val minimum = if (slot == 0) 2 else if (slot < 3) 3 else 4
    val maximum = if (slot < 3) 4 else 5
    val w = int(minimum, maximum)
    val h = int(minimum, maximum)
    val margin = if (slot == 4) 2 else 1
    val x = int(1 + dx, w - margin)
    val y = int(1 + dy, h - margin)
    val avoid = slot == 1 || slot == 3
    q.prompt = "Walk $w steps east and $h north from (0, 0). "
    if (fixed) {
        q.prompt += if (dx == 1) "Start east. " else "Start north. "
        q.working = "Start counting at ($dx, $dy). "
    }
    q.prompt += "How many paths " + (if (avoid) "avoid" else "visit") + " ($x, $y)"
    val first = choose(x + y - dx - dy, x - dx)
    val second = choose(w + h - x - y, w - x)
    val total = choose(w + h - dx - dy, w - dx)
    q.working += "Choose the east steps on each leg. Pick ${x - dx} of ${x + y - dx - dy} before the point and " +
        "${w - x} of ${w + h - x - y} after it. That gives $first × $second = ${first * second} paths through it."
    var answer = first * second
    var mistakes = listOf(first + second, total - answer)
    if (slot == 4) {
        val u = int(x + 1, w - 1)
        val v = int(y + 1, h - 1)
        q.prompt += " and avoid ($u, $v)"
        val between = choose(u - x + v - y, u - x)
        val last = choose(w - u + h - v, w - u)
        val both = first * between * last
        mistakes = listOf(both, answer, first * (second - last), first * (second - between))
        answer -= both
        q.working += " Of these, $first × $between × $last = $both also visit the forbidden point. Subtract them to leave $answer."
    } else if (avoid) {
        mistakes = listOf(answer, total - first - second, total - second, total - first)
        answer = total - answer
        q.working += " Subtract these from the $total possible paths to get $answer."
    }
    q.prompt += "? East increases x and north increases y."
    return choices(q, answer, total, preferred = mistakes)
}

internal fun Draws.samples(slot: Int): Question {
    val n = if (slot == 0) 2 else if (slot < 3) 3 else 4
    val red = int(n, 8)
    val blue = int(n, 8)
    val k = if (slot == 0) int(0, n) else int(1, n - 1)
    val rule = when (slot) {
        1 -> "at least"
        2 -> "at most"
        3 -> "anything except"
        else -> "exactly"
    }
    val q = Question("Sample Space", "From $red red and $blue blue tiles, draw $n uniformly without replacement. ")
    var total = choose(red + blue, n)
    if (slot == 4) {
        q.prompt += "Given at least one tile is red, what is the probability of "
        val allBlue = choose(blue, n)
        q.working = "There are $total unordered draws. Remove the $allBlue all-blue draws from the denominator. "
        total -= allBlue
    } else q.prompt += "What is the probability of "
    q.prompt += "$rule $k red?"
    val lo = if (slot == 2) 0 else k
    val hi = if (slot == 1) n else k
    var hits = 0
    q.working += "Count red choices × blue choices, ignoring order. "
    for (i in lo..hi) {
        val a = choose(red, i)
        val b = choose(blue, n - i)
        q.working += "$i red and ${n - i} blue gives $a × $b = ${a * b}. "
        hits += a * b
    }
    if (slot == 3) {
        q.working += "Exclude these from all subsets. "
        hits = total - hits
    }
    q.working += "Probability = $hits / $total"
    if (gcd(hits, total) > 1) q.working += " = ${fraction(hits, total)}"
    q.working += "."
    val exact = choose(red, k) * choose(blue, n - k)
    return choices(q, hits, total, true, listOf(total - hits, exact, total - exact, hits - exact,
        choose(red, k + 1) * choose(blue, n - k - 1)))
}

private fun Draws.nearest(q: Question, numerator: Int, denominator: Int, lo: Int, hi: Int,
                          step: Int, unit: String = ""): Boolean {
    val scale = step * denominator
    val rounded = (numerator + scale / 2) / scale * step
    val error = abs(numerator - rounded * denominator)
    if (rounded - 3 * step <= lo || rounded + 3 * step >= hi || error == 0 || 3 * error > scale) return false
    val rank = int(0, 3)
    val options = MutableList(4) { "${rounded + (it - rank) * step}$unit" }
    shuffle(options)
    val answer = "$rounded$unit"
    q.choices = options.toTypedArray()
    q.correct = options.indexOf(answer)
    val tenths = (10 * numerator + denominator / 2) / denominator
    q.working += "That is about ${tenths / 10}.${tenths % 10}$unit. The closest choice is $answer."
    return true
}

internal fun Draws.estimateDraw(slot: Int): Question {
    val three = slot == 3
    val n = if (three) 3 else 2
    val q = Question("Sample Space")
    while (true) {
        val red = int(2, 11)
        val blue = int(3, 11)
        val all = choose(red + blue, n)
        val none = choose(blue, n)
        val pairs = choose(red, 2)
        val allRed = choose(red, 3)
        val hits = if (three) pairs * blue + allRed else all - none
        q.prompt = "From $red red and $blue blue tiles, draw $n uniformly without replacement. " +
            "Which percentage is closest to the chance of at least ${n - 1} red?"
        q.working = if (three) "Count $pairs red pairs × $blue blue choices, then add $allRed all-red triples. "
                    else "Exclude the $none all-blue pairs from $all possible pairs. "
        q.working += "Convert $hits/$all to a percentage. "
        if (nearest(q, 100 * hits, all, 0, 100, 5, "%")) return q
    }
}

internal fun Draws.estimateMean(slot: Int): Question {
    val q = Question("Data Shift")
    val three = slot == 3
    while (true) {
        val a = int(9, 39)
        val b = int(9, 39)
        val c = if (three) int(8, 24) else 0
        val low = int(18, 39)
        val high = int(76, 97)
        val middle = int(40, 75)
        if (abs(a - b) < 5) continue
        val total = a * low + b * high + c * middle
        val count = a + b + c
        q.prompt = "$a readings average $low, $b average $high" + (if (three) ", and $c average $middle" else "") +
            ". Which estimate is closest to the overall mean?"
        q.working = "Weight each mean by its group size. ($a × $low + $b × $high" +
            (if (three) " + $c × $middle" else "") + ") ÷ $count = $total/$count. "
        if (nearest(q, total, count, low, high, if (three) 3 else 5)) return q
    }
}
