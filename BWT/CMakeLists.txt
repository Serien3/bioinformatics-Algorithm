cmake_minimum_required(VERSION 3.16)
project(bwt_self_index LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(bwt_core
    src/bwt.cpp
    src/fasta.cpp
    src/fm_index.cpp
    src/index_io.cpp
    src/indexed_text.cpp
    src/suffix_array.cpp
)

target_include_directories(bwt_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_options(bwt_core PRIVATE -Wall -Wextra -Wpedantic)

add_executable(bwt_index src/main.cpp)
target_link_libraries(bwt_index PRIVATE bwt_core)
target_compile_options(bwt_index PRIVATE -Wall -Wextra -Wpedantic)

enable_testing()

add_executable(bwt_tests tests/test_main.cpp)
target_link_libraries(bwt_tests PRIVATE bwt_core)
target_compile_options(bwt_tests PRIVATE -Wall -Wextra -Wpedantic)
add_test(NAME bwt_tests COMMAND bwt_tests)
