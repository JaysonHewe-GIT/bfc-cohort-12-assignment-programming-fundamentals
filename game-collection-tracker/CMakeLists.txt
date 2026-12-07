cmake_minimum_required(VERSION 3.20)
project(PixelForgeGameCollection LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Build domain logic once as a library so both the console app and test harness
# link against the exact same compiled implementation (DRY).
add_library(game_collection_lib
        src/game_collection.cpp
        include/game_collection.h
)

# Expose include/ explicitly so source files never depend on brittle relative paths.
target_include_directories(game_collection_lib
        PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

add_executable(game_tracker
        src/main.cpp
)
target_link_libraries(game_tracker PRIVATE game_collection_lib)

add_executable(run_tests
        tests/test_game_collection.cpp
)
target_link_libraries(run_tests PRIVATE game_collection_lib)

# Enable strict compiler warnings across MSVC, GCC, and Clang to catch static defects early.
foreach(target_name IN ITEMS game_collection_lib game_tracker run_tests)
    if(MSVC)
        target_compile_options(${target_name} PRIVATE /W4)
    else()
        target_compile_options(${target_name} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endforeach()

enable_testing()
add_test(NAME GameCollectionUnitTests COMMAND run_tests)