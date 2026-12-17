import androidx.compose.foundation.*
import androidx.compose.foundation.layout.*
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import kotlinx.coroutines.delay
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.graphics.drawscope.clipPath
import kotlin.math.*

@Composable
internal fun MatrixGrid(card: Card) {
    val items = card.prompt.split(' ') + "?"
    for (row in items.chunked(3)) Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
        row.forEach { Figure(it, Modifier.weight(1f).height(64.dp)) }
    }
}

@Composable
internal fun MatrixChoices(card: Card, answer: (String) -> Unit) {
    Row(horizontalArrangement = Arrangement.spacedBy(5.dp)) {
        card.options.forEach { Figure(it, Modifier.weight(1f).height(68.dp).clickable { answer(it) }) }
    }
}

@Composable
internal fun Figure(code: String, modifier: Modifier) {
    Box(modifier.background(base, shape).border(1.dp, line, shape), contentAlignment = Alignment.Center) {
        if (code == "?") Heading("?")
        else Canvas(Modifier.fillMaxSize().padding(4.dp)) {
            val (type, count, fill, colour, angle) = code.map { it.digitToInt() }
            val color = listOf(mint, blue, amber, red)[colour]
            val sides = listOf(48, 4, 3, 4, 6)[type]
            val width = size.minDimension / if (count == 1) 1 else 2
            repeat(count) { i ->
                val x = center.x + if (count == 1 || count == 3 && i == 2) 0f else (i % 2 - .5f) * width
                val y = center.y + if (count <= 2) 0f else (i / 2 - .5f) * width
                val path = Path()
                repeat(sides) { j ->
                    val theta = 2 * PI * j / sides + when (type) {
                        1 -> PI / 4
                        2 -> (angle - 1) * PI / 2
                        else -> 0.0
                    }
                    val px = x + cos(theta).toFloat() * width * .43f
                    val py = y + sin(theta).toFloat() * width * .43f
                    if (j == 0) path.moveTo(px, py) else path.lineTo(px, py)
                }
                path.close()
                if (fill == 0) drawPath(path, color)
                else {
                    drawPath(path, color, style = Stroke(1.5.dp.toPx()))
                    if (fill == 2) clipPath(path) {
                        for (j in -5..5) {
                            val a = x + j * width / 5
                            drawLine(color, Offset(a - width, y + width), Offset(a + width, y - width), 1.dp.toPx())
                        }
                    }
                }
            }
        }
    }
}
