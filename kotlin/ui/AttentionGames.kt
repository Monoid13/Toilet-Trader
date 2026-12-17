import androidx.compose.foundation.*
import androidx.compose.foundation.layout.*
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import kotlinx.coroutines.delay
import kotlin.math.roundToInt

@Composable
internal fun Clock(seconds: Int, finish: () -> Unit) {
    val end by rememberUpdatedState(finish)
    var remaining by remember { mutableIntStateOf(seconds) }
    LaunchedEffect(seconds) {
        val until = clockMs() + seconds * 1000
        while (remaining > 0) {
            delay(80)
            remaining = ((until - clockMs() + 999) / 1000).toInt().coerceAtLeast(0)
        }
        end()
    }
    Label(timeText(remaining), if (remaining <= 10) red else mint)
}

@Composable
internal fun Reaction(stream: PracticeRandom, done: Finish) {
    var round by remember { mutableIntStateOf(0) }
    var start by remember { mutableLongStateOf(0) }
    var message by remember { mutableStateOf("Wait for green") }
    val results = remember { mutableStateListOf<Long>() }
    LaunchedEffect(round) {
        delay(reactionDelay(stream).toLong())
        start = clockMs()
    }
    Column(verticalArrangement = Arrangement.spacedBy(16.dp)) {
        Label("TRIAL ${results.size + 1} / 5")
        Action(if (start == 0L) message else "Tap now", Modifier.fillMaxSize(), start != 0L) {
            if (start == 0L) message = "Too early. Wait for green."
            else {
                results.add(clockMs() - start)
                message = "${results.last()} ms   ·   Wait for green"
                if (results.size == 5) done(GameResult(results.average(),
                    "${reactionPoints(results.average())} / 100\n" + results.joinToString("   ") { "$it ms" }, unit = "ms"))
            }
            start = 0
            round++
        }
    }
}

@Composable
internal fun LookBack(stream: PracticeRandom, done: Finish) {
    val blocks = remember { lookBackBlocks(stream) }
    var stage by remember { mutableIntStateOf(0) }
    var index by remember { mutableIntStateOf(-1) }
    var tapped by remember { mutableStateOf(false) }
    var hits by remember { mutableIntStateOf(0) }
    var errors by remember { mutableIntStateOf(0) }
    val block = blocks[stage]
    LaunchedEffect(stage, index) {
        if (index < 0) return@LaunchedEffect
        delay(1800)
        if (tapped) {
            if (block.target[index]) hits++ else errors++
        }
        tapped = false
        if (index < block.letters.lastIndex) index++
        else if (stage < 2) { stage++; index = -1 }
        else done(GameResult(lookBackScore(hits, errors, 18).toDouble(), "$hits of 18 hits   ·   $errors false alarms"))
    }
    Scroll {
        Label("${block.n}-BACK", mint)
        Heading("Tap Match if the letter is the same as ${block.n} back.")
        if (index < 0) Action("Begin block", primary = true) { index = 0 }
        else {
            Label("${index + 1} / ${block.letters.size}")
            Box(Modifier.fillMaxWidth().height(180.dp), contentAlignment = Alignment.Center) {
                Text(block.letters[index], fontSize = 84.sp, color = if (tapped) mint else ink)
            }
            Action("Match", Modifier.fillMaxWidth().height(90.dp), true, !tapped) { tapped = true }
        }
    }
}

@Composable
internal fun Memory(stream: PracticeRandom, done: Finish) {
    var digits by remember { mutableStateOf<Boolean?>(null) }
    var lives by remember { mutableIntStateOf(3) }
    var score by remember { mutableIntStateOf(0) }
    val rng = remember { Draws(stream) }
    Scroll {
        if (digits == null) {
            Action("Squares", Modifier.fillMaxWidth(), true) { digits = false }
            Action("Digits", Modifier.fillMaxWidth()) { digits = true }
            return@Scroll
        }
        key(lives, score) {
            val length = score + 3
            val size = minOf(8, 3 + score / 3)
            val number = remember { memoryDigits(length) { rng.real(0.0, 1.0) } }
            val target = remember { memoryCells(size, length) { rng.real(0.0, 1.0) }.toSet() }
            val marked = remember { mutableStateListOf<Int>() }
            var input by remember { mutableStateOf("") }
            var show by remember { mutableStateOf(true) }
            LaunchedEffect(Unit) { delay(1200L + length * 250); show = false }
            fun check(right: Boolean) {
                if (right) score++ else if (--lives == 0) done(GameResult(score.toDouble(), "$score levels completed"))
            }
            Label("LEVEL ${score + 1}   ·   $lives LIVES", mint)
            Heading(if (show) "Memorise" else "Recall")
            if (digits == true) {
                if (show) Text(number, fontSize = 32.sp, fontFamily = mono)
                else {
                    Entry(input, "Digits", { input = it.filter(Char::isDigit).take(length) }) { check(input == number) }
                    Action("Check", primary = true, enabled = input.length == length) { check(input == number) }
                }
            } else repeat(size) { row ->
                Row(horizontalArrangement = Arrangement.spacedBy(5.dp)) {
                    repeat(size) { col ->
                        val i = row * size + col
                        val lit = show && i in target || i in marked
                        Box(Modifier.weight(1f).aspectRatio(1.25f).background(if (lit) mint else line, shape)
                            .clickable(!show && i !in marked) {
                                if (i !in target) check(false)
                                else {
                                    marked.add(i)
                                    if (marked.size == target.size) check(true)
                                }
                            })
                    }
                }
            }
        }
    }
}

@Composable
internal fun Rules(stream: PracticeRandom, done: Finish) {
    var score by remember { mutableIntStateOf(0) }
    var phase by remember { mutableIntStateOf(0) }
    val trials = remember(phase) { switchTrials(stream, phase, 500) }
    var index by remember(phase) { mutableIntStateOf(0) }
    val trial = trials[index]
    val pairs = listOf(listOf("Odd", "Even"), listOf("< 5", "> 5"), listOf("Prime", "Other"))
    Scroll {
        Clock(twoRulesSeconds()) { done(GameResult(score.toDouble(), "Net correct responses")) }
        LaunchedEffect(Unit) { delay(30000); phase++; delay(30000); phase++ }
        Label("SCORE   $score")
        repeat(if (phase < 2) 2 else 3) { i ->
            Sheet {
                Label(pairs[i].joinToString("    /    "))
                Text(if (i == trial.rule) trial.digit.toString() else " ", color = mint, fontSize = 32.sp)
            }
        }
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            listOf("Left", "Right").forEachIndexed { i, title ->
                Action(title, Modifier.weight(1f).height(80.dp)) {
                    score += if ((i == 0) == trial.answerLeft) 1 else -1
                    index = (index + 1) % trials.size
                }
            }
        }
    }
}

@Composable
internal fun FocusGame(stream: PracticeRandom, done: Finish) {
    val game = remember { SplitFocus(stream, 180.0) }
    var tick by remember { mutableIntStateOf(0) }
    LaunchedEffect(game) {
        val start = clockMs()
        while (!game.finished) {
            delay(40)
            val goal = minOf(3600, ((clockMs() - start) / 50).toInt())
            while (tick < goal) { game.step(.05); tick++ }
            if (goal == 3600) game.step(.05)
        }
        done(GameResult(game.score.toDouble(), "${game.results.mathCorrect} equations right   ·   ${game.results.gaugeFixes} gauge fixes"))
    }
    Scroll {
        Label("${timeText(180 - tick / 20)}    ·    ${game.score} POINTS", mint)
        Sheet {
            Heading(game.equation)
            LinearProgressIndicator({ 1f - game.equationAge.toFloat() }, Modifier.fillMaxWidth())
            Row(horizontalArrangement = Arrangement.spacedBy(10.dp)) {
                for (choice in listOf(true, false)) Action(if (choice) "True" else "False", Modifier.weight(1f)) { game.answer(choice) }
            }
        }
        Label("TAP GAUGES OUTSIDE THE BAND")
        game.gauges.forEachIndexed { i, gauge ->
            Canvas(Modifier.fillMaxWidth().height(56.dp).background(panel, shape).clickable { game.tapGauge(i) }) {
                drawRect(mint.copy(alpha = .3f), androidx.compose.ui.geometry.Offset(size.width * gauge.low.toFloat(), 0f),
                    androidx.compose.ui.geometry.Size(size.width * (gauge.high - gauge.low).toFloat(), size.height))
                drawCircle(if (gauge.out) red else mint, 8.dp.toPx(),
                    androidx.compose.ui.geometry.Offset(size.width * gauge.value.toFloat(), center.y))
            }
        }
        if (game.level == 3) Action("Tap for ${game.targetLetter}    ·    ${game.alertLetter}", Modifier.fillMaxWidth()) { game.tapAlert() }
    }
}
