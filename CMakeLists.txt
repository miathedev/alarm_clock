# CMakeLists.txt: Root project: pulls in the app and the tests.
cmake_minimum_required(VERSION 3.21)   # CMakePresets.json schema v3 needs >= 3.21

# Workspace root project. The app itself lives in app/. This root project
# exists so VS Code / CMake Presets work from the repo root:
#   cmake --preset default && cmake --build --preset default
#   -> binary at build/<preset>/app/alarm-clock
# Tests (tests/, Qt Test + CTest) are built from here too:
#   ctest --preset default --output-on-failure
project(alarm-clock-workspace LANGUAGES NONE)

add_subdirectory(app)

include(CTest) # defines BUILD_TESTING (default ON) + enable_testing()
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
