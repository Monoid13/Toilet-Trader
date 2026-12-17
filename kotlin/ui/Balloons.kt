import androidx.compose.foundation.*
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp

private val balloonColours = listOf(mint, blue, amber, red)

// Balloon Risk: ten balloons, pump for points and bank before they pop. The odds stay hidden until the end.
@Composable
internal fun Balloons(stream: PracticeRandom, done: Finish) {
    val round = remember { BalloonRound(stream) }
    var version by remember { mutableIntStateOf(0) }
    var outcome by remember { mutableStateOf("") }
    fun refresh() = version++
    key(version) {
        if (round.finished) {
            LaunchedEffect(Unit) {
                val lines = round.history.mapIndexed { i, r ->
                    val t = round.types[r.type]
                    "${i + 1}. ${t.name}: ${r.pumps}" + (if (r.popped) "+ popped" else " banked ${r.points}") +
                        " (best ${balloonOptimalPumps(t.popChance)})"
                }
                val odds = round.types.joinToString("   ") { it.name + " " + scoreText(it.popChance * 100) + "%" }
                done(GameResult(round.score.toDouble(), "Your plan was worth " + scoreText(Math.round(round.decisionExpected * 10) / 10.0) +
                    " points on average; the best plan " + scoreText(Math.round(round.optimalExpected * 10) / 10.0) + ".\nOdds: " + odds +
                    "\n" + lines.joinToString("\n")))
            }
        } else Scroll {
            val type = round.types[round.currentType]
            Row {
                Label("BALLOON ${round.index + 1} / 10", mint)
                Spacer(Modifier.weight(1f))
                Label("SCORE ${round.score}")
            }
            Sheet {
                Label(type.name.uppercase() + "   ·   SIZE ${round.pumps}", balloonColours[round.currentType])
                Box(Modifier.fillMaxWidth().height(220.dp), contentAlignment = Alignment.Center) {
                    val grow = 70 + 6 * minOf(round.pumps, 22)
                    Box(Modifier.size(grow.dp).clip(CircleShape).background(balloonColours[round.currentType].copy(alpha = 0.85f)),
                        contentAlignment = Alignment.Center) { Text("${round.pot}", fontSize = 26.sp, color = base) }
                }
                if (outcome.isNotEmpty()) Text(outcome, color = muted)
            }
            Row(horizontalArrangement = Arrangement.spacedBy(10.dp)) {
                Action("Pump", Modifier.weight(1f).height(58.dp), true) {
                    val size = round.pumps + 1
                    outcome = if (round.pump()) "Popped at size $size: lost it." else ""
                    refresh()
                }
                Action(if (round.pumps > 0) "Bank ${round.pot}" else "Bank", Modifier.weight(1f).height(58.dp), enabled = round.pumps > 0) {
                    outcome = "Banked ${round.bank()}."
                    refresh()
                }
            }
            Sheet {
                Label("WHAT YOU HAVE SEEN")
                round.types.forEachIndexed { i, t ->
                    val pops = round.seenPops(i)
                    Row {
                        Text(t.name, Modifier.weight(1f), color = balloonColours[i])
                        Text("$pops pop" + (if (pops == 1) "" else "s") + " in ${round.seenPumps(i)} pumps", color = muted)
                    }
                }
            }
        }
    }
}
