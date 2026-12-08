plugins { id("com.android.library") }

android {
    namespace = "org.mobileglues.renderlab"
    compileSdk = 35
    defaultConfig {
        minSdk = 21
        ndkVersion = "25.2.9519653"
        externalNativeBuild {
            cmake {
                arguments += listOf("-DANDROID_STL=c++_static")
                abiFilters += listOf("arm64-v8a")
            }
        }
    }
    externalNativeBuild {
        cmake {
            path = file("CMakeLists.txt")
            version = "3.22.1"
        }
    }
    buildTypes { getByName("release") { isMinifyEnabled = false } }
}
