// Both native targets share the practice engine with the Qt build. Strip only
// Kotlin/JS export annotations, which have no JVM equivalent.
tasks.register<Sync>("jvmEngine") {
    from("src") { include("*.kt") }
    into(layout.buildDirectory.dir("jvmEngine"))
    filteringCharset = "UTF-8"
    filter { line: String ->
        when {
            line == "@JsExport" -> null
            line.startsWith("@file:OptIn(ExperimentalJsExport::class,") ->
                "@file:OptIn(ExperimentalUnsignedTypes::class)"
            line == "@file:OptIn(ExperimentalJsExport::class)" -> null
            else -> line
        }
    }
}
