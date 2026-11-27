include(GoogleTest)

add_executable(fix_tests
    frame_test.cpp
    message_reader_test.cpp
    parse_test.cpp
    decoder_test.cpp)

target_link_libraries(fix_tests PRIVATE fix::fix fix::warnings GTest::gtest_main)
target_compile_definitions(fix_tests PRIVATE FIX_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data")

gtest_discover_tests(fix_tests)
