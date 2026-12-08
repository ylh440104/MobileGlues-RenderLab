pluginManagement { repositories { google(); mavenCentral(); gradlePluginPortal() }
    resolutionStrategy { eachPlugin { if (requested.id.id == "com.android.library") useModule("com.android.tools.build:gradle:9.3.0") } }
}
dependencyResolutionManagement {
    repositoriesMode.set(RepositoriesMode.FAIL_ON_PROJECT_REPOS)
    repositories { google(); mavenCentral() }
}
rootProject.name = "MobileGlues-RenderLab"
include(":MobileGlues-cpp")
project(":MobileGlues-cpp").buildFileName = "build.gradle.kts"
