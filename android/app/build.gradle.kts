plugins {
    id("com.android.application")
    id("org.jetbrains.kotlin.android")
}

val abisConfiguradas = (project.findProperty("ovelhas.abis") as String?)
    ?.split(',')
    ?.map { it.trim() }
    ?.filter { it.isNotEmpty() }
    ?: listOf("arm64-v8a")

val versaoCodigo = (project.findProperty("ovelhas.versionCode") as String?)
    ?.trim()
    ?.toIntOrNull()
    ?: 301

val keystorePath = System.getenv("OVE_ANDROID_KEYSTORE")
val keystorePass = System.getenv("OVE_ANDROID_KEYSTORE_PASSWORD")
val keyAliasEnv = System.getenv("OVE_ANDROID_KEY_ALIAS")
val keyPassEnv = System.getenv("OVE_ANDROID_KEY_PASSWORD")

android {
    namespace = "io.github.lorenzodonato.ovelhaseletricas"
    compileSdk = 35

    defaultConfig {
        applicationId = "io.github.lorenzodonato.ovelhaseletricas"
        minSdk = 26
        targetSdk = 35
        versionCode = versaoCodigo
        versionName = "3.0.4"

        ndk {
            abiFilters += abisConfiguradas
        }

        externalNativeBuild {
            cmake {
                cppFlags += listOf("-std=c++20", "-Wall", "-Wextra", "-Wpedantic")
                arguments += listOf("-DANDROID_STL=c++_static")
            }
        }
    }

    signingConfigs {
        if (!keystorePath.isNullOrBlank() && !keystorePass.isNullOrBlank() &&
            !keyAliasEnv.isNullOrBlank() && !keyPassEnv.isNullOrBlank()
        ) {
            create("release") {
                storeFile = file(keystorePath)
                storePassword = keystorePass
                keyAlias = keyAliasEnv
                keyPassword = keyPassEnv
                enableV1Signing = true
                enableV2Signing = true
                enableV3Signing = true
            }
        }
    }

    buildTypes {
        release {
            isMinifyEnabled = false
            isShrinkResources = false
            signingConfig = signingConfigs.findByName("release") ?: signingConfigs.getByName("debug")
        }
        debug {
            isMinifyEnabled = false
        }
    }

    externalNativeBuild {
        cmake {
            path = file("src/main/cpp/CMakeLists.txt")
            version = "3.22.1"
        }
    }

    packaging {
        jniLibs {
            useLegacyPackaging = true
        }
    }

    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }

    kotlinOptions {
        jvmTarget = "17"
    }
}

dependencies {
    implementation("org.jetbrains.kotlin:kotlin-stdlib:2.0.21")
    testImplementation("junit:junit:4.13.2")
}
