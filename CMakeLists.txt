# Host-side test build. Runs on your PC, NOT the 3DS.
# The 3DS build still uses the devkitPro Makefile.
#
#   cmake -S . -B build-host && cmake --build build-host && ctest --test-dir build-host --output-on-failure
cmake_minimum_required(VERSION 3.16)
project(beta_core_tests C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(unity
    GIT_REPOSITORY https://github.com/ThrowTheSwitch/Unity.git
    GIT_TAG v2.6.0)
FetchContent_MakeAvailable(unity)
# Java positions/velocities are doubles, so tests need double asserts.
target_compile_definitions(unity PUBLIC UNITY_INCLUDE_DOUBLE)

# All pure game logic lives here. Rule: nothing in source/core may include <3ds.h>.
add_library(core STATIC
    source/core/jrandom.c
    source/core/Clock.c
    source/core/AABB.c
    source/core/Physics.c
    source/core/PerlinNoise.c
    source/core/AlphaTerrain.c
    source/core/Seed.c
    source/core/AlphaPort.c
    source/core/alpha/Noise.c
    source/core/alpha/Shape.c
    source/core/alpha/Surface.c
    source/core/alpha/Caves.c)
target_include_directories(core PUBLIC include)
# Treat sloppy C as errors, and catch undefined behavior at runtime in tests.
target_compile_options(core PRIVATE -Wall -Wextra -Werror -fsanitize=undefined)
target_link_options(core PUBLIC -fsanitize=undefined)
if(UNIX)
    target_link_libraries(core PUBLIC m)
endif()

# Test-only, never linked into the game.
add_library(testsupport STATIC
    tests/support/FakeWorld.c)
target_include_directories(testsupport PUBLIC tests)
target_link_libraries(testsupport PUBLIC core)
target_compile_options(testsupport PRIVATE -Wall -Wextra -Werror -fsanitize=undefined)

enable_testing()
foreach(t jrandom jmath minecart clock vec3d aabb blockaccess blockid physics perlin seed alphaterrain alphaport)
    add_executable(test_${t} tests/test_${t}.c)
    target_link_libraries(test_${t} PRIVATE core testsupport unity)
    target_compile_options(test_${t} PRIVATE -Wall -Wextra -fsanitize=undefined)
    add_test(NAME ${t} COMMAND test_${t})
endforeach()
