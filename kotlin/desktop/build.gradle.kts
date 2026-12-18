plugins {
    kotlin("jvm")
    id("org.jetbrains.kotlin.plugin.compose")
    id("org.jetbrains.compose")
}
kotlin {
    compilerOptions.jvmTarget.set(org.jetbrains.kotlin.gradle.dsl.JvmTarget.JVM_17)
    sourceSets.main {
        kotlin.srcDirs("../ui", "../holdem", rootProject.tasks.named("jvmEngine"))
    }
}
java {
    sourceCompatibility = JavaVersion.VERSION_17
    targetCompatibility = JavaVersion.VERSION_17
}
sourceSets.main {
    resources.srcDir("../resources")
    resources.srcDir("../../app/images")
    resources.srcDir("../../app/fonts")
    resources.srcDir("../../app/icons")
}
dependencies {
    implementation(compose.desktop.currentOs)
    implementation(compose.material3)
    testImplementation(kotlin("test"))
    testImplementation(compose.desktop.uiTestJUnit4)
}
compose.desktop {
    application {
        mainClass = "DesktopKt"
        nativeDistributions {
            targetFormats(org.jetbrains.compose.desktop.application.dsl.TargetFormat.Exe)
            packageName = "Toilet Trader"
            packageVersion = (findProperty("versionName") as String?)?.substringBefore('-') ?: "1.22.0"
            windows {
                iconFile.set(project.file("../../app/windows/icon.ico"))
            }
        }
    }
}
