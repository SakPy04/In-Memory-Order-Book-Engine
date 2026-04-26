cmake_minimum_required(VERSION 3.14)
project(OrderBook CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Release flags for benchmarks
set(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG -march=native")

include_directories(include)

# ------- Demo executable -------
add_executable(orderbook_demo src/main.cpp)
target_compile_options(orderbook_demo PRIVATE -O2 -Wall -Wextra)

# ------- Unit tests -------
add_executable(orderbook_tests tests/test_orderbook.cpp)
target_compile_options(orderbook_tests PRIVATE -O2 -Wall -Wextra)

# ------- ACID Recovery tests -------
add_executable(orderbook_acid_test tests/test_acid_recovery.cpp)
target_compile_options(orderbook_acid_test PRIVATE -O2 -Wall -Wextra)

# ------- Benchmarks -------
add_executable(orderbook_bench benchmarks/bench_orderbook.cpp)
target_compile_options(orderbook_bench PRIVATE -O3 -march=native -DNDEBUG)

# ------- Real Data Benchmark -------
add_executable(orderbook_bench_real benchmarks/bench_real_data.cpp)
target_compile_options(orderbook_bench_real PRIVATE -O3 -march=native -DNDEBUG)

# ------- Concurrent Benchmark -------
add_executable(orderbook_bench_concurrent benchmarks/bench_concurrent.cpp)
target_compile_options(orderbook_bench_concurrent PRIVATE -O3 -march=native -DNDEBUG -pthread)
target_link_libraries(orderbook_bench_concurrent PRIVATE pthread)

# ------- Advanced Tests -------
add_executable(orderbook_test_advanced tests/test_advanced.cpp)
target_compile_options(orderbook_test_advanced PRIVATE -O2 -Wall -Wextra -pthread)
target_link_libraries(orderbook_test_advanced PRIVATE pthread)

# Convenience target: run tests
add_custom_target(run_tests
    COMMAND orderbook_tests
    DEPENDS orderbook_tests
    COMMENT "Running unit tests"
)
