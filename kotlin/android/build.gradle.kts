plugins {
    id("com.android.application") version "9.0.0"
    id("org.jetbrains.kotlin.plugin.compose")
}
android {
    namespace = "io.github.quantprep.practice"
    compileSdk = 36
    defaultConfig {
        applicationId = "io.github.quantprep.practice"
        minSdk = 26
        targetSdk = 36
        versionCode = 1
        versionName = "1.21.2-preview"
    }
    buildFeatures { compose = true }
    sourceSets.getByName("main") {
        kotlin.srcDirs("../ui", rootProject.layout.buildDirectory.dir("jvmEngine").get().asFile)
        resources.srcDir("../resources")
        res.srcDir("../../app/android/res")
        assets.srcDir("../../app/images")
    }
    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }
}
tasks.named("preBuild") { dependsOn(rootProject.tasks.named("jvmEngine")) }
dependencies {
    implementation("androidx.activity:activity-compose:1.11.0")
    implementation("androidx.compose.material3:material3:1.4.0")
}
