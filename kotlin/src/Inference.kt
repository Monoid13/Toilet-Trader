internal fun Draws.inference(slot: Int): Question {
    val q = Question("Inference")
    fun pct(n: Int) = "${n * 10}%"
    val a = int(6, 9)
    val b = int(1, 4)
    when (slot) {
        0 -> {
            val batches = int(3, 24)
            val rate = if (chance()) a else b
            val expected = batches * rate
            q.prompt = "Each of ${10 * batches} requests has a ${pct(rate)} chance of a reply. How many replies do you expect?"
            q.working = "Expect $rate replies per ten requests. Multiply by $batches to get $expected."
            return choices(q, expected, 10 * batches, preferred = listOf(expected - rate, expected + rate, 10 * batches - expected))
        }
        1 -> {
            val x = int(2, 8)
            val y = int(9, 16)
            val passed = x * a + y * b
            val total = 10 * (x + y)
            q.prompt = "Group A has ${10 * x} students and group B has ${10 * y}. In A, ${pct(a)} passed. " +
                "In B, ${pct(b)} passed. What fraction of all students passed?"
            q.working = "Pool the counts: ${x * a} from A plus ${y * b} from B out of $total students gives ${fraction(passed, total)}."
            return choices(q, passed, total, true, listOf(x * a, y * b, y * a + x * b, total - passed))
        }
        2 -> {
            val one = chance()
            val onlyA = a * (10 - b)
            val onlyB = b * (10 - a)
            val both = a * b
            val answer = onlyA + onlyB + if (one) 0 else both
            q.prompt = "Two independent sensors trigger with probabilities ${pct(a)} and ${pct(b)}. " +
                "What is the probability that " + if (one) "exactly one triggers?" else "at least one triggers?"
            q.working = "Per 100 trials, expect $onlyA with only A, $onlyB with only B and $both with both. " +
                (if (one) "Exclude" else "Include") + " the overlap to get ${fraction(answer, 100)}."
            return choices(q, answer, 100, true, listOf(both, onlyA, onlyB, onlyA + onlyB, onlyA + onlyB + both, 100 - answer))
        }
        else -> {
            val prior = int(1, 6)
            val twice = slot == 4
            val flag = chance()
            q.prompt = "${pct(prior)} of messages are spam. A filter flags ${pct(a)} of spam and ${pct(b)} of other messages. "
            if (twice) q.prompt += "Two such filters act independently given the true class. "
            q.prompt += "What is the probability of spam given " + when {
                twice && flag -> "two flags?"
                twice -> "a flag then no flag?"
                flag -> "a flag?"
                else -> "no flag?"
            }
            val spam = prior * if (twice) a else 1
            val other = (10 - prior) * if (twice) b else 1
            val x = if (flag) a else 10 - a
            val y = if (flag) b else 10 - b
            val hit = spam * x
            val miss = other * y
            q.working = "Start with ${10 * prior} spam and ${100 - 10 * prior} other messages per 100. "
            if (twice) q.working += "The first flag leaves $spam spam and $other others on average. "
            q.working += "Weight these groups by ${pct(x)} and ${pct(y)}. The resulting ratio is $hit to $miss, " +
                "so the spam share is ${fraction(hit, hit + miss)}."
            return choices(q, hit, hit + miss, true, listOf(miss, prior * a, (10 - prior) * b))
        }
    }
}
