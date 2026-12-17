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
internal fun Chains(stream: PracticeRandom, done: Finish) {
    var version by remember { mutableIntStateOf(0) }
    var wait by remember { mutableIntStateOf(0) }
    val game = remember {
        ChainGame(stream) { ms, _, _ -> wait = ms; version++ }.apply { start() }
    }
    LaunchedEffect(version) {
        if (game.finished) done(GameResult(game.score.toDouble(), "${game.correct} of ${game.total} chains correct"))
        else if (wait > 0) { delay(wait.toLong()); game.advance() }
    }
    Scroll {
        val display = remember(version) { game.showText }
        Label("CHAIN ${game.index + 1} / ${game.total}    ·    ${game.correct} RIGHT", mint)
        when (game.phase) {
            "show" -> Box(Modifier.fillMaxWidth().height(240.dp), contentAlignment = Alignment.Center) {
                Text(display, fontSize = 56.sp)
            }
            "answer" -> {
                Entry(game.input, "Final total", { s ->
                    game.pressKey("clear")
                    s.forEach { game.pressKey(it.toString()) }
                }, game::submit)
                Action("Submit", Modifier.fillMaxWidth(), true, game.input.isNotEmpty(), game::submit)
                Action("Skip", onClick = game::skip)
            }
            "reveal" -> game.last?.let { puzzle ->
                Heading("Answer   ${puzzle.answer}")
                Text(puzzle.start.toString() + puzzle.steps.joinToString("") { "\n${it.text}  =  ${it.value}" })
                Action("Next", primary = true, onClick = game::next)
            }
        }
    }
}

@Composable
internal fun Towers(stream: PracticeRandom, done: Finish) {
    val levels = remember { towerGame(stream) }
    var index by remember { mutableIntStateOf(0) }
    var total by remember { mutableIntStateOf(0) }
    var solved by remember { mutableIntStateOf(0) }
    key(index) {
        val level = levels[index]
        var board by remember { mutableStateOf(level.start) }
        var selected by remember { mutableIntStateOf(-1) }
        var moves by remember { mutableIntStateOf(0) }
        val until = remember { clockMs() + level.seconds * 1000 }
        fun finish(win: Boolean) {
            val left = (until - clockMs()).coerceAtLeast(0) / 1000.0
            if (win && left > 0) {
                total += towerPoints(true, moves, level.minMoves, left, level.seconds)
                solved++
            }
            if (index < levels.lastIndex) index++ else done(GameResult(total.toDouble(), "$solved of 10 towers solved"))
        }
        Scroll {
            Clock(level.seconds) { finish(false) }
            Label("LEVEL ${index + 1}   ·   $moves MOVES   ·   BEST ${level.minMoves}")
            for (target in listOf(true, false)) {
                Label(if (target) "TARGET" else "TAP SOURCE, THEN DESTINATION", mint)
                Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                    val stacks = if (target) level.target else board
                    stacks.forEachIndexed { i, stack ->
                        Column(Modifier.weight(1f).background(if (!target && selected == i) line else panel, shape)
                            .clickable(!target) {
                                if (selected < 0 && stack.isNotEmpty()) selected = i
                                else {
                                    val next = towerMove(board, selected, i)
                                    selected = -1
                                    if (next !== board) {
                                        moves++
                                        board = next
                                        if (towerSolved(board, level.target)) finish(true)
                                    }
                                }
                            }.padding(6.dp), horizontalAlignment = Alignment.CenterHorizontally) {
                            for (j in 3 downTo 0) {
                                val floor = stack.getOrNull(j)
                                Text(if (floor == null) " " else ('A' + floor).toString(), color = mint, fontSize = 20.sp)
                            }
                            HorizontalDivider(color = amber)
                        }
                    }
                }
            }
            Action("Skip level") { finish(false) }
        }
    }
}
