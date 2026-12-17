import androidx.compose.ui.test.*
import java.io.File
import java.time.LocalDate
import kotlin.io.path.createTempDirectory
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertTrue

@OptIn(ExperimentalTestApi::class)
class NavigationTest {
    @Test fun reviewAndReturn() = runComposeUiTest {
        val file = File(createTempDirectory().toFile(), "navigation.properties")
        val data = Notebook(file)
        data.store(Card("Arithmetic", "2 × 3", "6", "3 + 3", listOf("6", "8")), false, LocalDate.now().minusDays(1))
        setContent { TraderApp(data, ::desktopImage) }
        onNodeWithText("Mistakes").performClick()
        onNodeWithText("Start").performClick()
        onNodeWithText("6").performClick()
        onNodeWithText("ROUND COMPLETE").assertExists()
        onNodeWithText("Done").performClick()
        onNodeWithText("0 due").assertExists()
        val saved = Notebook(file)
        assertEquals(listOf(1.0), saved.scores("review"))
        assertTrue(saved.cards(false).isEmpty())
        assertEquals(1, saved.cards(false, early = true).size)
        onNodeWithText("Learn").performClick()
        onNodeWithText(lessons.first().title).performClick()
        onNodeWithText("Mark as read").performScrollTo().performClick()
        assertEquals("read", Notebook(file).read(lessons.first().id))
    }
}
