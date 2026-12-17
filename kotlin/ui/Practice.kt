import holdem.Rng
import androidx.compose.foundation.*
import androidx.compose.foundation.layout.*
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import kotlinx.coroutines.delay
import androidx.compose.foundation.text.KeyboardActions
import androidx.compose.foundation.text.KeyboardOptions
import androidx.compose.ui.focus.FocusRequester
import androidx.compose.ui.focus.focusRequester
import androidx.compose.ui.text.input.ImeAction
import java.time.LocalDate

internal fun clockMs() = System.nanoTime() / 1_000_000
internal data class GameResult(val history: Double, val detail: String, val answers: List<Response> = emptyList(),
                               val save: Boolean = true, val unit: String = "points")
internal typealias Finish = (GameResult) -> Unit

@Composable
internal fun Entry(text: String, label: String, change: (String) -> Unit, enter: (() -> Unit)? = null) {
    val focus = remember { FocusRequester() }
    OutlinedTextField(text, change, Modifier.fillMaxWidth().focusRequester(focus), label = { Text(label) },
        singleLine = true, shape = shape, keyboardOptions = KeyboardOptions(imeAction = ImeAction.Done),
        keyboardActions = KeyboardActions(onDone = { enter?.invoke() ?: defaultKeyboardAction(ImeAction.Done) }))
    if (enter != null) LaunchedEffect(Unit) { focus.requestFocus() }
}

@Composable
internal fun Setup(mode: Mode, data: Notebook, start: () -> Unit) {
    val key = mode.key
    if (key == "poker") return PokerLab(data, remember { PokerNav() })
    val history = data.scores(key)
    val due = if (key == "review") data.cards(false).size else 0
    val early = key == "review" && due == 0
    val empty = early && data.cards(false, early = true).isEmpty()
    Scroll {
        Sheet {
            Label(mode.group.ifBlank { "PRACTICE" }, mode.tint)
            Heading(mode.title)
            Text(mode.guidance)
            formats[key]?.plan?.let {
                val time = if (it.seconds == 0) "Untimed" else timeText(it.seconds) +
                    if (it.secondSeconds > 0) " + " + timeText(it.secondSeconds) else ""
                Label("${it.count} questions  ·  $time", mint)
                if (mode.group == "MOCK ASSESSMENTS") Text("Independent practice. Content and timing may differ from the employer’s assessment.", color = muted)
            }
            if (key == "daily" && data.read("daily.${LocalDate.now()}").isNotEmpty())
                Text("Already completed today. Replays won’t change your recorded score.")
            if (empty) Text("No mistakes to review. Missed questions will appear here.")
            if (early && !empty) Text("Nothing due today. You can review early.")
            if (key == "zetamac") ZetamacOptions(data)
            if (key == "market") {
                var fair by remember { mutableStateOf(data.read("market.fair", "no") == "yes") }
                Row(verticalAlignment = Alignment.CenterVertically) {
                    Text("Show fair value while playing", Modifier.weight(1f))
                    Switch(fair, { fair = it; data.put("market.fair", if (it) "yes" else "no") })
                }
                Text("A sharp trader who already knows the next item turns up most rounds and picks off quotes that are off " +
                    "fair value. Customers trade at random, and less often the wider your spread: they are where you make money.",
                    color = muted)
            }
            if (key == "betting") {
                var clock by remember { mutableStateOf(data.read("betting.clock", "no") == "yes") }
                Row(verticalAlignment = Alignment.CenterVertically) {
                    Text("20-second clock per offer", Modifier.weight(1f))
                    Switch(clock, { clock = it; data.put("betting.clock", if (it) "yes" else "no") })
                }
                Text("Scored by the growth each stake gives your bankroll on average, against the Kelly stake. Kelly every " +
                    "time scores 100%; passing everything scores 0%; betting far too much scores below 0.", color = muted)
            }
            if (key == "eighty" || key == "sizeup" || key == "fairprice") Label("+1 right   −1 wrong   0 skipped")
            Action(if (early && !empty) "Review early" else "Start", Modifier.fillMaxWidth(), true, !empty, start)
        }
        if (history.isNotEmpty()) Sheet {
            Label("RECENT SCORES")
            Heading(history.take(6).joinToString("   ") { scoreText(it) })
        }
        val related = lessons.filter { key in it.games }
        if (related.isNotEmpty()) Sheet {
            Label("IN THE LEARN TAB")
            related.forEach { Text(it.title) }
        }
    }
}

@Composable
internal fun Play(mode: Mode, data: Notebook, done: Finish) {
    val stream = remember { practiceRandom() }
    when (val name = mode.key) {
        "chain" -> Chains(stream, done)
        "tower" -> Towers(stream, done)
        "reaction" -> Reaction(stream, done)
        "memory" -> Memory(stream, done)
        "lookback" -> LookBack(stream, done)
        "multitask" -> FocusGame(stream, done)
        "tworules" -> Rules(stream, done)
        "intervals", "fermi" -> Ranges(name, stream, done)
        "likelihood" -> Likelihood(stream, done)
        "position" -> Position(stream, done, data)
        "etf" -> Etf(stream, done)
        "market" -> Market(stream, data, done)
        "battery" -> Battery(stream, done)
        "balloons" -> Balloons(stream, done)
        "betting" -> Betting(stream, data, done)
        "poker" -> PokerTable(pokerData(data), null, Rng(7))
        else -> Quiz(name, stream, data, done)
    }
}

@Composable
private fun Quiz(name: String, stream: PracticeRandom, data: Notebook, done: Finish) {
    val round = remember {
        val cards = questions(name, stream, data)
        Round(name, cards, planFor(name, cards.size, data), clockMs(), name in setOf("sizeup", "eighty", "arrows", "fairprice"))
    }
    var step by remember { mutableIntStateOf(0) }
    var seconds by remember { mutableIntStateOf(round.duration) }
    var value by remember(step) { mutableStateOf("") }
    var visible by remember(step) { mutableStateOf(round.choicesVisible) }
    fun refresh() {
        step = round.answers.size
        seconds = round.remaining(clockMs())
    }
    LaunchedEffect(round) {
        while (!round.complete && round.duration > 0) {
            round.expire(clockMs())
            refresh()
            delay(100)
        }
    }
    if (step >= round.cards.size) {
        LaunchedEffect(Unit) {
            val seen = round.answers.filter { it.reached }
            if (name == "review" || name != "arrows" && data.read("saveMistakes", "yes") == "yes") data.review(seen, name == "review")
            done(GameResult(round.history, "${round.correct} correct   ·   ${round.wrong} wrong   ·   ${round.skipped} skipped" +
                if (name in formats) "\n${round.cards.size - seen.size} unreached   ·   Score out of 10" else "", seen))
        }
        return
    }
    val current = step
    val card = round.cards[current]
    fun answer(v: String?) {
        if (round.answers.size != current) return
        round.submit(v, clockMs())
        refresh()
    }
    val sprint = name in listOf("zetamac", "arrows", "estimates")
    val matrix = card.topic == "Pattern matrix"
    val input = card.options.isEmpty()
    Scroll {
        Row {
            Label(if (sprint) "SCORE   ${scoreText(round.score)}" else "${step + 1} / ${round.cards.size}", mint)
            Spacer(Modifier.weight(1f))
            if (round.duration > 0) Label(timeText(seconds), if (seconds <= 10) red else ink)
        }
        if (!sprint) LinearProgressIndicator({ step.toFloat() / round.cards.size }, Modifier.fillMaxWidth())
        Sheet {
            Label(card.topic + if (card.level.isNotEmpty() && card.level.toIntOrNull() == null) "   ·   ${card.level}" else "")
            if (matrix) MatrixGrid(card)
            else if (card.topic in bookTopics) Text(card.prompt, fontFamily = mono, fontSize = 14.sp, lineHeight = 20.sp)
            else Text(card.prompt, fontSize = when {
                name == "arrows" -> 32.sp
                card.prompt.length < 20 -> 25.sp
                else -> 17.sp
            }, color = if (card.topic == "Opposite") red else ink, lineHeight = 30.sp)
        }
        when {
            !visible -> Action("Reveal choices", Modifier.fillMaxWidth(), true) { round.revealed = true; visible = true }
            matrix -> MatrixChoices(card, ::answer)
            input -> {
                fun send() { if (value.isNotBlank() && name != "zetamac") answer(value) }
                Entry(value, if (card.answer.endsWith("%")) "Answer in %" else "Your answer", {
                    value = it
                    if (name == "zetamac" && card.accepts(it)) answer(it)
                }, ::send)
                if (name != "zetamac") Action("Submit", Modifier.fillMaxWidth(), true, value.isNotBlank(), ::send)
            }
            card.options.size == 2 -> Row(horizontalArrangement = Arrangement.spacedBy(10.dp)) {
                card.options.forEach { Action(it, Modifier.weight(1f).height(84.dp)) { answer(it) } }
            }
            else -> card.options.forEach { Action(it, Modifier.fillMaxWidth()) { answer(it) } }
        }
        if (name != "arrows") TextButton({ answer(null) }) { Text("Skip") }
    }
}

@Composable
internal fun Results(result: GameResult, start: () -> Unit, back: () -> Unit) {
    Scroll {
        Sheet {
            Label("ROUND COMPLETE", mint)
            Heading("${scoreText(result.history)} ${result.unit}")
            Text(result.detail)
            Row(horizontalArrangement = Arrangement.spacedBy(10.dp)) {
                Action("Done", Modifier.weight(1f), onClick = back)
                if (result.answers.none { it.card.id.startsWith("mistake.") })
                    Action("Play again", Modifier.weight(1f), true, onClick = start)
            }
        }
        for (answer in result.answers.sortedBy { it.right }) Sheet {
            val card = answer.card
            Label(card.topic + "   ·   " + when {
                answer.right -> "Correct"
                answer.close -> "Close"
                answer.value == null -> "Skipped"
                else -> "Missed"
            }, if (answer.right) mint else amber)
            if (card.topic == "Pattern matrix") {
                MatrixGrid(card)
                Row { Figure(card.answer, Modifier.size(60.dp)); Text("Correct figure") }
            } else {
                Text(card.prompt)
                if (!answer.right && answer.value != null) Text("You entered ${answer.value}", color = muted)
                Heading(card.answer)
            }
            if (card.why.isNotEmpty()) Text(card.why, color = muted)
        }
    }
}

@Composable
private fun ZetamacOptions(data: Notebook) {
    var settings by remember { mutableStateOf(ZetamacSettings.load(data)) }
    fun update(next: ZetamacSettings) {
        settings = next
        next.save(data)
    }
    Label(if (settings.standard) "STANDARD SETTINGS" else "CUSTOM SETTINGS", if (settings.standard) mint else amber)
    for (row in listOf(listOf(30 to "30 s", 60 to "1 min", 120 to "2 min"), listOf(180 to "3 min", 300 to "5 min", 600 to "10 min")))
        Row(horizontalArrangement = Arrangement.spacedBy(4.dp)) {
            for ((seconds, name) in row)
                Action(name, Modifier.weight(1f), settings.seconds == seconds) {
                    update(ZetamacSettings(settings.ops, settings.add, settings.mul, seconds))
                }
        }
    val names = listOf("Addition", "Subtraction (addition in reverse)", "Multiplication", "Division (multiplication in reverse)")
    names.forEachIndexed { i, name ->
        Row(verticalAlignment = Alignment.CenterVertically) {
            Text(name, Modifier.weight(1f))
            Switch(settings.ops[i], { on ->
                val ops = settings.ops.toMutableList().also { it[i] = on }
                if (ops.any { it }) update(ZetamacSettings(ops, settings.add, settings.mul, settings.seconds))
            })
        }
        if (i == 0 || i == 2) {
            val values = if (i == 0) settings.add else settings.mul
            Row(horizontalArrangement = Arrangement.spacedBy(6.dp), verticalAlignment = Alignment.CenterVertically) {
                for (k in 0..3) {
                    var text by remember(values) { mutableStateOf(values[k].toString()) }
                    androidx.compose.foundation.text.BasicTextField(text, { v ->
                        text = v.filter { it.isDigit() }.take(5)
                        text.toIntOrNull()?.let { n ->
                            val next = values.toMutableList().also { it[k] = n }
                            update(if (i == 0) ZetamacSettings(settings.ops, next, settings.mul, settings.seconds)
                            else ZetamacSettings(settings.ops, settings.add, next, settings.seconds))
                        }
                    }, Modifier.weight(1f).border(1.dp, line, shape).padding(horizontal = 8.dp, vertical = 12.dp),
                        singleLine = true, textStyle = LocalTextStyle.current.copy(fontSize = 15.sp, color = ink),
                        cursorBrush = androidx.compose.ui.graphics.SolidColor(mint),
                        keyboardOptions = KeyboardOptions(keyboardType = androidx.compose.ui.text.input.KeyboardType.Number))
                    if (k == 0 || k == 2) Text("–", color = muted)
                    if (k == 1) Text(if (i == 0) "+" else "×", fontWeight = androidx.compose.ui.text.font.FontWeight.Bold)
                }
            }
        }
    }
    Text("Standard settings match the original game: 120 s, (2–100) + (2–100), (2–12) × (2–100).", color = muted)
    if (!settings.standard) TextButton({ update(ZetamacSettings()) }) { Text("Restore standard settings") }
}
