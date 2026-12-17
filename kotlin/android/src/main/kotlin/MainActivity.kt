package io.github.quantprep.practice

import Notebook
import TraderApp
import android.graphics.BitmapFactory
import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.BackHandler
import androidx.activity.compose.setContent
import androidx.compose.ui.graphics.asImageBitmap
import java.io.File

class MainActivity : ComponentActivity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        val data = Notebook(File(filesDir, "practice.properties"))
        setContent {
            TraderApp(data, { name -> assets.open(name).use { BitmapFactory.decodeStream(it).asImageBitmap() } }) { back ->
                BackHandler(enabled = back != null) { back?.invoke() }
            }
        }
    }
}
