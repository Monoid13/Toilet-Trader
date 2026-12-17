internal fun Draws.algorithms(slot: Int): Question {
    val n = 6 + slot
    while (true) {
        val a = List(n) { if (slot == 2 || slot == 4) int(-4, 5) else int(1, 9) }
        val q = Question("Algorithms", "$a\n")
        val answer: Int
        when (slot) {
            0 -> {
                val width = int(2, 3)
                q.prompt += "What is the largest sum of exactly $width consecutive entries?"
                val sums = a.windowed(width).map { it.sum() }
                answer = sums.max()
                q.working = "Subtract the outgoing entry and add the incoming one. Window sums are $sums."
            }
            1 -> {
                val target = int(7, 13)
                q.prompt += "How many pairs of indices i < j have entries that sum to $target? " +
                    "Count repeated values at different indices separately."
                val seen = IntArray(14)
                val matches = a.map {
                    val m = if (target > it) seen[target - it] else 0
                    seen[it]++
                    m
                }
                answer = matches.sum()
                q.working = "For each entry x, count earlier copies of $target − x. The counts are $matches. Add them once each."
            }
            2 -> {
                q.prompt += "What is the largest sum of a nonempty contiguous block of any length?"
                var best = 0
                val sums = a.map {
                    best = it + maxOf(0, best)
                    best
                }
                answer = sums.max()
                if (answer <= a.max() || answer == a.sum()) continue
                q.working = "Drop a negative running sum before adding the next entry. The best sums ending at each " +
                    "position are $sums. Take the largest."
            }
            3 -> {
                q.prompt += "How long is the longest strictly increasing subsequence? You may skip entries but keep their order."
                val lengths = mutableListOf<Int>()
                for (i in a.indices) {
                    var best = 1
                    for (j in 0 until i) if (a[j] < a[i]) best = maxOf(best, 1 + lengths[j])
                    lengths.add(best)
                }
                answer = lengths.max()
                q.working = "At each entry, add 1 to the best length ending at a smaller earlier entry, starting " +
                    "at 1 if none exists. The lengths are $lengths. Take the largest."
            }
            else -> {
                val target = int(0, 5)
                q.prompt += "How many nonempty contiguous blocks sum to $target? Count overlaps and different starting positions separately."
                val totals = a.runningFold(0) { sum, x -> sum + x }
                val seen = mutableMapOf<Int, Int>()
                var matches = 0
                for (sum in totals) {
                    matches += seen[sum - target] ?: 0
                    seen[sum] = (seen[sum] ?: 0) + 1
                }
                answer = matches
                q.working = "Include the empty prefix. Running totals are $totals. For each total s, count earlier " +
                    "totals equal to s − $target. Every matching pair gives one block."
            }
        }
        if (answer < 3) continue
        q.working += " Answer: $answer."
        return choices(q, answer, if (slot == 3) n + 1 else answer + 8,
            preferred = listOf(answer - 1, answer + 1, answer - 2, answer + 2))
    }
}
