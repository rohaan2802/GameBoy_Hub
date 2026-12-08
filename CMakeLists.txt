cmake_minimum_required(VERSION 3.16)

project(GameBoyHub VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4 /permissive-)
else()
    add_compile_options(-Wall -Wextra)
endif()

# ---------------------------------------------------------------------------
# Core: pure C++ game logic, no third-party dependencies.
# This is what the tests and the headless capture tool exercise.
# ---------------------------------------------------------------------------
add_library(gameboy_core STATIC
    src/core/snake_model.cpp
    src/core/hangman_model.cpp
    src/core/wordle_model.cpp
    src/core/words.cpp
    src/core/records.cpp
)
target_include_directories(gameboy_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

option(SNAKE_BUILD_TESTS "Build the core test suite" ON)
if(SNAKE_BUILD_TESTS)
    enable_testing()
    add_executable(test_core tests/test_core.cpp)
    target_link_libraries(test_core PRIVATE gameboy_core)
    add_test(NAME core COMMAND test_core)
endif()

# ---------------------------------------------------------------------------
# Front end: SFML 3. When SFML is missing the core and tests still build.
# ---------------------------------------------------------------------------
find_package(SFML 3 COMPONENTS Graphics Window System QUIET)

if(SFML_FOUND)
    add_library(gameboy_ui STATIC src/ui/renderer.cpp)
    # SFML is linked publicly because the app and the capture tool include the
    # SFML headers in their own translation units.
    target_link_libraries(gameboy_ui
        PUBLIC gameboy_core SFML::Graphics SFML::Window SFML::System
    )

    add_executable(gameboy src/main.cpp src/ui/app.cpp)
    target_link_libraries(gameboy PRIVATE gameboy_ui)

    add_executable(gameboy_capture src/tools/capture.cpp)
    target_link_libraries(gameboy_capture PRIVATE gameboy_ui)

    message(STATUS "SFML 3 found - building the game and the capture tool")
else()
    message(WARNING "SFML 3 not found - building only the core library and tests. "
                    "See the README for how to install SFML 3.")
endif()
