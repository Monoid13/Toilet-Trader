import java.io.File
import java.nio.file.Files
import java.nio.file.StandardCopyOption
import java.time.LocalDate
import java.util.Properties
import java.util.UUID

internal class Notebook(private val file: File) {
    val folder: File get() = file.absoluteFile.parentFile
    private val data = Properties()
    init {
        if (file.isFile) file.inputStream().buffered().use { data.load(it) }
    }

    private var batching = false
    fun review(answers: List<Response>, reviewing: Boolean) {
        if (answers.isEmpty()) return
        batching = true
        try {
            for (response in answers) {
                if (reviewing) schedule(response.card.id, response.right, close = response.close)
                else if (!response.right) store(response.card, false)
            }
        } finally {
            batching = false
        }
        save()
    }

    private fun save() {
        if (batching) return
        file.absoluteFile.parentFile.mkdirs()
        val pending = File(file.absoluteFile.parentFile, file.name + ".new")
        pending.outputStream().use { data.store(it, "Toilet Trader practice") }
        Files.move(pending.toPath(), file.toPath(), StandardCopyOption.REPLACE_EXISTING)
    }

    fun read(key: String, fallback: String = ""): String = data.getProperty(key, fallback)
    fun put(key: String, value: String) {
        data.setProperty(key, value)
        save()
    }

    fun record(key: String, score: Double, today: LocalDate = LocalDate.now()) {
        if (key == "daily" && read("daily.$today").isNotEmpty()) return
        if (key == "daily") data["daily.$today"] = score.toString()
        put("scores.$key", (listOf(score) + scores(key)).take(500).joinToString(","))
    }

    fun scores(key: String) = read("scores.$key").split(',').mapNotNull { it.toDoubleOrNull() }
    fun streak(today: LocalDate = LocalDate.now()): Int {
        var day = if (read("daily.$today").isEmpty()) today.minusDays(1) else today
        var count = 0
        while (read("daily.$day").isNotEmpty()) {
            count++
            day = day.minusDays(1)
        }
        return count
    }

    fun cards(study: Boolean, today: LocalDate = LocalDate.now(), early: Boolean = false): List<Card> {
        val prefix = if (study) "study." else "mistake."
        return data.stringPropertyNames().filter { it.startsWith(prefix) && it.endsWith(".prompt") }
            .map { it.removeSuffix(".prompt") }
            .filter { study || read("$it.box") != "4" && (early || read("$it.due") <= today.toString()) }
            .sortedWith(compareBy({ read("$it.due") }, { read("$it.box", "1").toIntOrNull() ?: 1 }, { it }))
            .map { id ->
                val n = read("$id.count").toIntOrNull() ?: 0
                Card(read("$id.topic"), read("$id.prompt"), read("$id.answer"), read("$id.why"),
                    List(n) { read("$id.choice.$it") }, id = id, loose = read("$id.loose").toDoubleOrNull() ?: 0.0, tolerance = read("$id.tolerance").toDoubleOrNull() ?: 0.0)
            }
    }

    fun store(card: Card, study: Boolean, today: LocalDate = LocalDate.now()) {
        val id = if (study) card.id.ifEmpty { "study." + UUID.randomUUID() }
                 else "mistake." + UUID.nameUUIDFromBytes((card.topic + "\n" + card.prompt).toByteArray())
        data["$id.prompt"] = card.prompt
        data["$id.answer"] = card.answer
        data["$id.topic"] = card.topic
        data["$id.why"] = card.why
        data["$id.loose"] = card.loose.toString()
        data["$id.tolerance"] = card.tolerance.toString()
        data["$id.count"] = card.options.size.toString()
        card.options.forEachIndexed { i, choice -> data["$id.choice.$i"] = choice }
        if (!study) schedule(id, false, today) else save()
    }

    // Leitner boxes: right moves a card up (back after 1, 3, 7 days, then retired), close keeps its box, wrong resets it.
    fun schedule(id: String, correct: Boolean, today: LocalDate = LocalDate.now(), close: Boolean = false) {
        require(id.startsWith("mistake."))
        val now = read("$id.box", "1").toInt().coerceIn(1, 3)
        val box = if (correct) minOf(4, read("$id.box", "1").toInt() + 1) else if (close) now else 1
        data["$id.box"] = box.toString()
        put("$id.due", today.plusDays(listOf(1L, 3L, 7L, 0L)[box - 1]).toString())
    }

    fun remove(id: String) {
        require(id.startsWith("study."))
        data.stringPropertyNames().filter { it.startsWith("$id.") }.forEach { data.remove(it) }
        save()
    }
}
