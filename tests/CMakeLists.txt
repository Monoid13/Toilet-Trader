add_executable(quantcore_tests core_tests.cpp)
target_link_libraries(quantcore_tests PRIVATE quantcore)
add_test(NAME quantcore_tests COMMAND quantcore_tests)

# The Learning Zone notes: structure, links to games, text and glyph checks, search and worked answers.
# It reads app/qml/GameCatalog.qml and the bundled fonts from the source tree.
add_executable(learn_tests learn_tests.cpp)
target_link_libraries(learn_tests PRIVATE quantcore)
target_compile_definitions(learn_tests PRIVATE QUANTPREP_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
if(MSVC)
    target_compile_options(learn_tests PRIVATE /utf-8)
endif()
add_test(NAME learn_tests COMMAND learn_tests)
