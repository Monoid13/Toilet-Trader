@file:OptIn(ExperimentalJsExport::class)

@JsExport
class TowerLevel internal constructor(
    val start: Array<Array<Int>>, val target: Array<Array<Int>>, val floors: Int, val minMoves: Int
) {
    val seconds = 15 + 5 * minMoves
}

// A key lists each stack bottom first, with | between stacks. Explore just
// the requested distance, then sort that layer in the native key order.
private fun targets(start: String, distance: Int): List<String> {
    val seen = mutableSetOf(start)
    var layer = listOf(start)
    repeat(distance) {
        val next = mutableListOf<String>()
        for (key in layer) {
            val stacks = key.split('|').toTypedArray()
            for (from in 0..2) {
                val source = stacks[from]
                if (source.isEmpty()) continue
                stacks[from] = source.dropLast(1)
                for (to in 0..2) {
                    if (to == from || stacks[to].length >= towerCapacity()) continue
                    val destination = stacks[to]
                    stacks[to] = destination + source.last()
                    val other = stacks[0] + "|" + stacks[1] + "|" + stacks[2]
                    if (seen.add(other)) next.add(other)
                    stacks[to] = destination
                }
                stacks[from] = source
            }
        }
        layer = next
    }
    return layer.sorted()
}

private fun decodeTowers(key: String) =
    key.split('|').map { stack -> stack.map { it - 'A' }.toTypedArray() }.toTypedArray()

private fun Draws.towerLevel(count: Int, distance: Int): TowerLevel {
    while (true) {
        val order = MutableList(count) { 'A' + it }
        shuffle(order)
        val towers = Array(3) { "" }
        for (floor in order) {
            var t = int(0, 2)
            while (towers[t].length >= towerCapacity()) t = (t + 1) % 3
            towers[t] += floor
        }
        val start = towers.joinToString("|")
        val choices = targets(start, distance)
        if (choices.isNotEmpty()) return TowerLevel(decodeTowers(start), decodeTowers(pick(choices)), count, distance)
    }
}

@JsExport
fun towerGame(stream: PracticeRandom): Array<TowerLevel> {
    val rng = Draws(stream)
    val moves = intArrayOf(2, 3, 3, 4, 5, 5, 6, 7, 8, 9)
    val floors = intArrayOf(3, 3, 4, 4, 4, 5, 5, 5, 6, 6)
    return Array(moves.size) { rng.towerLevel(floors[it], moves[it]) }
}

@JsExport
fun towerMove(stacks: Array<Array<Int>>, from: Int, to: Int): Array<Array<Int>> {
    if (from !in stacks.indices || to !in stacks.indices || from == to ||
        stacks[from].isEmpty() || stacks[to].size >= towerCapacity()) return stacks
    val next = stacks.copyOf()
    next[from] = stacks[from].dropLast(1).toTypedArray()
    next[to] = stacks[to] + stacks[from].last()
    return next
}

@JsExport
fun towerSolved(stacks: Array<Array<Int>>, target: Array<Array<Int>>) =
    stacks.indices.all { stacks[it].contentEquals(target[it]) }
