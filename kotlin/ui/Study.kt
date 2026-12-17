import androidx.compose.foundation.*
import androidx.compose.foundation.layout.*
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import kotlinx.coroutines.delay

@Composable
internal fun Library(data: Notebook, select: (Lesson) -> Unit) {
    var query by remember { mutableStateOf("") }
    val found = remember(query) { searchLessons(query) }
    Scroll {
        Entry(query, "Search lessons", { query = it })
        if (query.isNotBlank() && found.isEmpty()) Text("No lessons match your search.")
        for (course in courses) {
            val items = course.lessons.filter { query.isBlank() || it in found }
            if (items.isEmpty()) continue
            Sheet {
                Label(course.glyph + "   " + course.title.uppercase(), mint)
                Text(course.summary, color = muted)
                for (lesson in items) {
                    HorizontalDivider(color = line)
                    Row(Modifier.fillMaxWidth().clickable { select(lesson) }.padding(vertical = 10.dp),
                        verticalAlignment = Alignment.CenterVertically) {
                        Text(lesson.title, Modifier.weight(1f))
                        Label(if (data.read(lesson.id) == "read") "✓" else "${lesson.minutes} min", mint)
                    }
                }
            }
        }
    }
}

@Composable
internal fun LessonView(lesson: Lesson, data: Notebook, select: (Lesson) -> Unit, open: (Mode) -> Unit) {
    key(lesson.id) {
        var read by remember { mutableStateOf(data.read(lesson.id) == "read") }
        Scroll {
            Label("${lesson.minutes} MIN READ", mint)
            Heading(lesson.title)
            Text(lesson.summary, color = muted)
            for (block in lesson.blocks) when (block.type) {
                "heading" -> Heading(block.text)
                "formula" -> Sheet { Text(block.text, fontFamily = mono, color = mint) }
                "tip" -> Sheet { Label("TIP", amber); Text(block.text) }
                "bullets" -> block.text.lines().forEach { Text("•  $it") }
                else -> Text(block.text, lineHeight = 24.sp)
            }
            for (example in lesson.examples) Sheet {
                var show by remember { mutableStateOf(false) }
                var saved by remember { mutableStateOf(data.read("study.${example.id}.prompt").isNotEmpty()) }
                Label("WORKED EXAMPLE", blue)
                Heading(example.title)
                Text(example.question)
                if (show) {
                    Text(example.solution, color = muted)
                    Heading(example.answer)
                }
                Action(if (show) "Hide solution" else "Show solution") { show = !show }
                Action(if (saved) "Saved to Study" else "Save to Study", enabled = !saved) {
                    data.store(Card(lesson.title, example.question, example.answer, example.solution,
                        id = "study.${example.id}"), true)
                    saved = true
                }
            }
            if (lesson.traps.isNotEmpty()) Sheet {
                Label("COMMON MISTAKES", amber)
                lesson.traps.forEach { Text("•  $it") }
            }
            modes.filter { it.key in lesson.games }.forEach { Action("Practice   ·   ${it.title}") { open(it) } }
            Action(if (read) "Mark unread" else "Mark as read", Modifier.fillMaxWidth(), !read) {
                read = !read
                data.put(lesson.id, if (read) "read" else "")
            }
            lessons.getOrNull(lessons.indexOf(lesson) + 1)?.let { next ->
                Action("Next   ·   ${next.title}", Modifier.fillMaxWidth()) { select(next) }
            }
        }
    }
}

@Composable
internal fun Progress(data: Notebook) {
    Scroll {
        Sheet {
            Label("DAILY STREAK", mint)
            Heading("${data.streak()} days")
            Text("${lessons.count { data.read(it.id) == "read" }} of ${lessons.size} lessons read")
            Text("${data.cards(false).size} reviews due today")
        }
        Sheet {
            Label("SETTINGS", mint)
            for ((key, title) in listOf("ask" to "Ask before leaving a round", "saveMistakes" to "Save wrong answers")) {
                var on by remember { mutableStateOf(data.read(key, "yes") == "yes") }
                Row(verticalAlignment = Alignment.CenterVertically) {
                    Text(title, Modifier.weight(1f))
                    Switch(on, {
                        on = it
                        data.put(key, if (it) "yes" else "no")
                    })
                }
            }
        }
        val history = modes.associateWith { data.scores(it.key) }.filterValues { it.isNotEmpty() }
        if (history.isEmpty()) Text("Finish a round to track your scores here.")
        for ((mode, scores) in history) Sheet {
            Label(mode.title.uppercase(), mode.tint)
            Heading("Last   ${scoreText(scores.first())}")
            val best = if (mode.key == "reaction") scores.min() else scores.max()
            Text("Best   ${scoreText(best)}     Average   ${scoreText(scores.average())}")
            Text(scores.take(12).joinToString("   ") { scoreText(it) }, color = muted)
        }
    }
}
