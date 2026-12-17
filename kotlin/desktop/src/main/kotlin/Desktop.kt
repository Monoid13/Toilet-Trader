import androidx.compose.runtime.remember
import androidx.compose.ui.graphics.toComposeImageBitmap
import androidx.compose.ui.graphics.painter.BitmapPainter
import androidx.compose.ui.unit.dp
import androidx.compose.ui.window.Window
import androidx.compose.ui.window.application
import androidx.compose.ui.window.rememberWindowState
import org.jetbrains.skia.Image
import java.io.File

internal fun desktopImage(name: String) =
    Image.makeFromEncoded(requireNotNull(Notebook::class.java.getResourceAsStream("/$name")).use { it.readBytes() })
        .toComposeImageBitmap()

fun main() = application {
    val data = remember {
        val location = System.getenv("APPDATA") ?: System.getProperty("user.home")
        Notebook(File(location, "QuantPrep/ToiletTraderKotlin/practice.properties"))
    }
    val icon = remember { BitmapPainter(desktopImage("icon.png")) }
    Window(onCloseRequest = ::exitApplication, title = "Toilet Trader", icon = icon,
        state = rememberWindowState(width = 480.dp, height = 840.dp)) {
        TraderApp(data, ::desktopImage)
    }
}
