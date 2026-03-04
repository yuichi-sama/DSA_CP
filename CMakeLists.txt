cmake_minimum_required(VERSION 3.14)
project(OrderBookEngine VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ── Main executable ──────────────────────────────────────────────────────────
add_executable(order_engine src/main.cpp)
target_include_directories(order_engine PRIVATE include)

# ── Test executable ──────────────────────────────────────────────────────────
add_executable(test_all tests/test_all.cpp)
target_include_directories(test_all PRIVATE include)

# ── Compiler-specific flags ──────────────────────────────────────────────────
if(MSVC)
    target_compile_options(order_engine PRIVATE /W4 /O2)
    target_compile_options(test_all     PRIVATE /W4 /O2)
else()
    target_compile_options(order_engine PRIVATE -Wall -Wextra -O2)
    target_compile_options(test_all     PRIVATE -Wall -Wextra -O2)
endif()
