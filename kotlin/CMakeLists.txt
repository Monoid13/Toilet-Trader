cmake_minimum_required(VERSION 3.21)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(PracticeKotlin LANGUAGES NONE)
endif()

# Kotlin/JS runs in Qt's existing ECMAScript engine on both platforms.
# The compiler and Java are build tools only.
find_package(Java 17 REQUIRED COMPONENTS Runtime)
set(KOTLIN_HOME "$ENV{KOTLIN_HOME}" CACHE PATH "Kotlin 2.2.21 compiler directory")
if(NOT KOTLIN_HOME)
    set(KOTLIN_HOME "${CMAKE_CURRENT_BINARY_DIR}/compiler/kotlinc")
    if(NOT EXISTS "${KOTLIN_HOME}/lib/kotlin-compiler.jar")
        file(DOWNLOAD
            "https://github.com/JetBrains/kotlin/releases/download/v2.2.21/kotlin-compiler-2.2.21.zip"
            "${CMAKE_CURRENT_BINARY_DIR}/compiler.zip"
            TLS_VERIFY ON
            EXPECTED_HASH SHA256=a623871f1cd9c938946948b70ef9170879f0758043885bbd30c32f024e511714)
        file(ARCHIVE_EXTRACT INPUT "${CMAKE_CURRENT_BINARY_DIR}/compiler.zip"
             DESTINATION "${CMAKE_CURRENT_BINARY_DIR}/compiler")
    endif()
endif()
set(stdlib "${KOTLIN_HOME}/lib/kotlin-stdlib-js.klib")
if(NOT EXISTS "${stdlib}")
    message(FATAL_ERROR "Set KOTLIN_HOME to an extracted Kotlin 2.2.21 distribution")
endif()
set(compiler "${Java_JAVA_EXECUTABLE}" "-Dkotlin.home=${KOTLIN_HOME}" -cp "${KOTLIN_HOME}/lib/*"
    org.jetbrains.kotlin.cli.js.K2JSCompiler -libraries "${stdlib}")

file(GLOB sources CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.kt" "${CMAKE_CURRENT_SOURCE_DIR}/js/*.kt")
set(out "${CMAKE_CURRENT_BINARY_DIR}")
set(module "${out}/js/Practice.mjs")
add_custom_command(OUTPUT "${module}"
    COMMAND ${compiler} -Xir-produce-klib-file -ir-output-dir "${out}/klib" -ir-output-name Practice ${sources}
    COMMAND ${compiler} -Xir-produce-js -Xir-dce "-Xinclude=${out}/klib/Practice.klib"
            -ir-output-dir "${out}/js" -ir-output-name Practice -module-kind es -main noCall
    COMMAND "${CMAKE_COMMAND}" "-DMODULE=${module}" -P "${CMAKE_CURRENT_SOURCE_DIR}/QtModule.cmake"
    DEPENDS ${sources} "${stdlib}" "${CMAKE_CURRENT_SOURCE_DIR}/CMakeLists.txt" "${CMAKE_CURRENT_SOURCE_DIR}/QtModule.cmake"
    COMMENT "Compiling Kotlin practice engine" VERBATIM)
add_custom_target(practice_kotlin ALL DEPENDS "${module}")
if(NOT CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(PRACTICE_MODULE "${module}" PARENT_SCOPE)
endif()

# The independently runnable test bundle uses the same Kotlin/JS backend.
# Neither Node nor the test stream is part of a shipped application.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR OR
   (QUANTPREP_BUILD_TESTS AND NOT ANDROID AND NOT IOS))
    find_program(NODE_COMMAND node)
    if(NODE_COMMAND)
        enable_testing()
        set(test_module "${out}/test-js/PracticeTest.mjs")
        add_custom_command(OUTPUT "${test_module}"
            COMMAND ${compiler} -Xir-produce-klib-file -ir-output-dir "${out}/test-klib"
                    -ir-output-name PracticeTest ${sources} "${CMAKE_CURRENT_SOURCE_DIR}/test/PracticeTest.kt"
            COMMAND ${compiler} -Xir-produce-js -Xir-dce "-Xinclude=${out}/test-klib/PracticeTest.klib"
                    -ir-output-dir "${out}/test-js" -ir-output-name PracticeTest -module-kind es -main call
            DEPENDS ${sources} test/PracticeTest.kt "${stdlib}" "${CMAKE_CURRENT_SOURCE_DIR}/CMakeLists.txt"
            COMMENT "Compiling Kotlin parity tests" VERBATIM)
        add_custom_target(practice_tests ALL DEPENDS "${test_module}")
        add_test(NAME practice_tests COMMAND "${NODE_COMMAND}" "${test_module}")
    elseif(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
        message(FATAL_ERROR "The standalone Kotlin checks require Node.js")
    endif()
endif()
