add_executable(fix_bench decode_bench.cpp)
target_link_libraries(fix_bench PRIVATE fix::fix fix::warnings benchmark::benchmark_main)
target_compile_definitions(fix_bench PRIVATE
    FIX_BENCH_DATASET="${PROJECT_SOURCE_DIR}/build/data/execution_reports.fix")

add_custom_target(run_fix_bench
    COMMAND fix_bench --benchmark_out=result.json --benchmark_out_format=json
    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
    VERBATIM)
