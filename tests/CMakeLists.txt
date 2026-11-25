include(GoogleTest)

add_executable(fix_tests
    smoke_test.cpp)

target_link_libraries(fix_tests PRIVATE fix::fix fix::warnings GTest::gtest_main)

gtest_discover_tests(fix_tests)
