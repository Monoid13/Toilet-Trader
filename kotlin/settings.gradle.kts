pluginManagement {
    plugins {
        kotlin("jvm") version "2.2.21"
        id("org.jetbrains.kotlin.plugin.compose") version "2.2.21"
        id("org.jetbrains.compose") version "1.9.1"
    }
    repositories {
        gradlePluginPortal()
        mavenCentral()
        google()
    }
}
dependencyResolutionManagement {
    repositories {
        mavenCentral()
        google()
    }
}
rootProject.name = "ToiletTrader"
include(":desktop")
if (providers.gradleProperty("android").isPresent) include(":android")
