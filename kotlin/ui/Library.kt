internal data class Block(val type: String, val text: String)
internal data class Example(val id: String, val title: String, val question: String, val solution: String, val answer: String)
internal data class Lesson(
    val id: String, val title: String, val summary: String, val minutes: Int,
    val blocks: List<Block>, val examples: List<Example>, val traps: List<String>, val games: List<String>
) {
    val text by lazy {
        listOf(title, summary) + blocks.map { it.text } +
            examples.flatMap { listOf(it.title, it.question, it.solution, it.answer) } + traps
    }
}
internal data class Course(val id: String, val title: String, val glyph: String, val summary: String, val lessons: List<Lesson>)
internal val courses by lazy {
    listOf(startLessons(), mentalLessons(), countingLessons(), probLessons(), evLessons(),
        statsLessons(), processLessons(), bettingLessons(), marketsLessons(), optionsLessons(), puzzlesLessons())
}
internal val lessons by lazy { courses.flatMap { it.lessons } }
internal fun searchLessons(query: String): List<Lesson> {
    val words = query.lowercase().split(' ', '\t').filter(String::isNotBlank)
    if (words.isEmpty()) return emptyList()
    return courses.flatMap { module ->
        module.lessons.filter { lesson ->
            words.all { word -> module.title.contains(word, true) || lesson.text.any { it.contains(word, true) } }
        }
    }.sortedBy { lesson ->
        when (words.count { lesson.title.contains(it, true) }) {
            words.size -> 0
            0 -> 2
            else -> 1
        }
    }
}
