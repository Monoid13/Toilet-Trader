plugins {
    id("com.android.application") version "9.0.0"
    id("org.jetbrains.kotlin.plugin.compose")
}
android {
    namespace = "io.github.quantprep.practice"
    compileSdk = 36
    defaultConfig {
        // Same ID as the earlier Qt app, so the release installs over it.
        applicationId = "io.github.quantprep"
        minSdk = 26
        targetSdk = 36
        versionCode = providers.gradleProperty("versionCode").orNull?.toInt() ?: 1
        versionName = providers.gradleProperty("versionName").orNull ?: "1.22.0"
    }
    // CI passes the release keystore through these variables. Updates only install over earlier
    // versions when they are signed with the same key.
    val keystore = System.getenv("ANDROID_KEYSTORE_PATH")
    if (keystore != null) {
        signingConfigs.create("release") {
            storeFile = file(keystore)
            storePassword = System.getenv("ANDROID_KEYSTORE_PASSWORD")
            keyAlias = System.getenv("ANDROID_KEY_ALIAS")
            keyPassword = System.getenv("ANDROID_KEYSTORE_PASSWORD")
        }
        buildTypes.getByName("release").signingConfig = signingConfigs.getByName("release")
    }
    buildFeatures { compose = true }
    sourceSets.getByName("main") {
        kotlin.srcDirs("../ui", "../holdem", rootProject.layout.buildDirectory.dir("jvmEngine").get().asFile)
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
