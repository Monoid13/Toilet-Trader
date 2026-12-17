import androidx.compose.foundation.*
import androidx.compose.foundation.layout.*
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import kotlinx.coroutines.delay
import java.util.UUID

@Composable
internal fun Study(data: Notebook) {
    var revision by remember { mutableIntStateOf(0) }
    var query by remember { mutableStateOf("") }
    var starred by remember { mutableStateOf(false) }
    var status by remember { mutableStateOf("All") }
    var edit by remember { mutableStateOf<Card?>(null) }
    var deleting by remember { mutableStateOf<Card?>(null) }
    var active by remember { mutableStateOf<String?>(null) }
    val all = remember(revision) { data.cards(true) }
    val visible = remember(all, query, starred, status, revision) {
        all.filter { card ->
            val id = card.id
            (!starred || data.read("$id.star") == "yes") &&
                (status == "All" || data.read("$id.status", "New") == status) &&
                listOf(card.prompt, card.topic, card.answer, card.why, data.read("$id.note"), data.read("$id.hint"))
                    .any { it.contains(query.trim(), ignoreCase = true) }
        }
    }
    val selected = all.find { it.id == active }
    val draft = edit
    when {
        draft != null -> Editor(draft, data, { edit = null }) {
            revision++
            edit = null
            active = draft.id
        }
        selected != null -> key(selected.id) {
            val id = selected.id
            var show by remember { mutableStateOf(false) }
            var hint by remember { mutableStateOf(false) }
            var note by remember { mutableStateOf(data.read("$id.note")) }
            Scroll {
                Action("All questions") { active = null }
                Sheet {
                    Label("${selected.topic}    ·    ${data.read("$id.level", "Medium")}    ·    ${data.read("$id.status", "New")}", mint)
                    Heading(selected.prompt)
                    if (data.read("$id.hint").isNotEmpty()) {
                        if (hint) Text(data.read("$id.hint"), color = amber)
                        else Action("Show hint") { hint = true }
                    }
                    if (show) {
                        Text(selected.answer)
                        if (selected.why.isNotBlank()) Text(selected.why, color = muted)
                    }
                    Action(if (show) "Hide answer" else "Show answer", primary = true) { show = !show }
                    Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                        for (mark in listOf("Solved", "Review", "New")) Action(mark, Modifier.weight(1f)) {
                            data.put("$id.status", mark)
                            revision++
                            active = null
                        }
                    }
                }
                Sheet {
                    OutlinedTextField(note, { note = it }, Modifier.fillMaxWidth(), label = { Text("Notes") })
                    Action("Save notes", enabled = note != data.read("$id.note")) {
                        data.put("$id.note", note)
                        revision++
                    }
                    Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                        Action("Edit") { edit = selected }
                        Action("Delete") { deleting = selected }
                    }
                }
            }
        }
        else -> Scroll {
            Entry(query, "Search questions and notes", { query = it })
            Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                Action("Add question", Modifier.weight(1f), true) {
                    edit = Card("Personal", "", "", id = "study." + UUID.randomUUID())
                }
                Action("★ Starred", Modifier.weight(1f), starred) { starred = !starred }
            }
            Row(horizontalArrangement = Arrangement.spacedBy(5.dp)) {
                for (s in listOf("All", "New", "Review", "Solved")) Action(s, Modifier.weight(1f), status == s) { status = s }
            }
            if (all.isEmpty()) Text("Save worked examples from Learn or add your own questions.")
            else Label("${visible.size} OF ${all.size} QUESTIONS")
            for (card in visible) {
                val id = card.id
                val star = data.read("$id.star") == "yes"
                Sheet(Modifier.clickable { active = id }) {
                    Row(verticalAlignment = Alignment.CenterVertically) {
                        Box(Modifier.weight(1f)) { Label(card.topic + "   ·   " + data.read("$id.status", "New"), mint) }
                        TextButton({
                            data.put("$id.star", if (star) "" else "yes")
                            revision++
                        }) { Text(if (star) "★" else "☆", color = amber, fontSize = 20.sp) }
                    }
                    Heading(card.prompt)
                }
            }
        }
    }
    deleting?.let { item ->
        AlertDialog(onDismissRequest = { deleting = null }, title = { Heading("Delete this question?") },
            confirmButton = { TextButton({
                data.remove(item.id)
                revision++
                active = null
                deleting = null
            }) { Text("Delete", color = red) } },
            dismissButton = { TextButton({ deleting = null }) { Text("Cancel") } })
    }
}

@Composable
private fun Editor(card: Card, data: Notebook, cancel: () -> Unit, saved: () -> Unit) {
    var topic by remember { mutableStateOf(card.topic) }
    var question by remember { mutableStateOf(card.prompt) }
    var answer by remember { mutableStateOf(card.answer) }
    var solution by remember { mutableStateOf(card.why) }
    var hint by remember { mutableStateOf(data.read("${card.id}.hint")) }
    var level by remember { mutableStateOf(data.read("${card.id}.level", "Medium")) }
    Scroll {
        Entry(topic, "Category", { topic = it })
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            for (s in listOf("Easy", "Medium", "Hard")) Action(s, Modifier.weight(1f), level == s) { level = s }
        }
        OutlinedTextField(question, { question = it }, Modifier.fillMaxWidth(), label = { Text("Question") })
        Entry(hint, "Hint", { hint = it })
        OutlinedTextField(answer, { answer = it }, Modifier.fillMaxWidth(), label = { Text("Answer") })
        OutlinedTextField(solution, { solution = it }, Modifier.fillMaxWidth(), label = { Text("Worked solution") })
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            Action("Cancel", Modifier.weight(1f), onClick = cancel)
            Action("Save", Modifier.weight(1f), true, question.isNotBlank() && answer.isNotBlank()) {
                data.store(Card(topic.ifBlank { "Personal" }, question, answer, solution, id = card.id), true)
                data.put("${card.id}.hint", hint)
                data.put("${card.id}.level", level)
                saved()
            }
        }
    }
}
