# Lucerna: a roguelike engine with a grid of glyphs, drawn with SDL3 and
# scripted in Nox.
#
#   git submodule update --init
#   cmake -B build && cmake --build build
#   ctest --test-dir build --output-on-failure
#   build/lucerna games/hello/main.nox
#
# SDL3 and FreeType are taken from the system when CMake finds them (MSYS2
# has mingw-w64-ucrt-x86_64-sdl3 and -freetype) and downloaded and built
# otherwise.
cmake_minimum_required(VERSION 3.24)
project(lucerna VERSION 0.2.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

option(LUCERNA_BUILD_APP "Build the lucerna program (needs SDL3)" ON)
option(LUCERNA_BUILD_TESTS "Build and register the tests" ON)

if(MSVC)
    set(LUCERNA_WARNINGS /W4)
else()
    set(LUCERNA_WARNINGS -Wall -Wextra -Wpedantic)
endif()

# Nox, from the submodule.
if(NOT EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/extern/nox/CMakeLists.txt)
    message(FATAL_ERROR "extern/nox is empty: run git submodule update --init")
endif()
add_subdirectory(extern/nox EXCLUDE_FROM_ALL)

# The core: the grid and what goes with it. Knows nothing of SDL or Nox.
add_library(lucerna_core STATIC src/core/core.cpp)
target_include_directories(lucerna_core PUBLIC src)
target_compile_options(lucerna_core PRIVATE ${LUCERNA_WARNINGS})

# The scripts: a Nox VM and the modules the engine gives it.
add_library(lucerna_script STATIC src/script/script.cpp)
target_link_libraries(lucerna_script PUBLIC lucerna_core PRIVATE nox::nox)
target_compile_options(lucerna_script PRIVATE ${LUCERNA_WARNINGS})

# The font: the glyph atlas, drawn with FreeType from the font built into
# the program. Knows nothing of SDL.
find_package(Freetype QUIET)
if(NOT FREETYPE_FOUND)
    message(STATUS "FreeType not found: downloading it")
    include(FetchContent)
    set(FT_DISABLE_ZLIB ON CACHE BOOL "" FORCE)
    set(FT_DISABLE_BZIP2 ON CACHE BOOL "" FORCE)
    set(FT_DISABLE_PNG ON CACHE BOOL "" FORCE)
    set(FT_DISABLE_HARFBUZZ ON CACHE BOOL "" FORCE)
    set(FT_DISABLE_BROTLI ON CACHE BOOL "" FORCE)
    FetchContent_Declare(freetype
        GIT_REPOSITORY https://gitlab.freedesktop.org/freetype/freetype.git
        GIT_TAG VER-2-13-3
        GIT_SHALLOW TRUE
        EXCLUDE_FROM_ALL)
    FetchContent_MakeAvailable(freetype)
    add_library(Freetype::Freetype ALIAS freetype)
endif()

set(LUCERNA_FONT ${CMAKE_CURRENT_SOURCE_DIR}/assets/fonts/JetBrainsMonoNL-Regular.ttf)
add_custom_command(
    OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/font_data.cpp
    COMMAND ${CMAKE_COMMAND} -DINPUT=${LUCERNA_FONT} -DOUTPUT=${CMAKE_CURRENT_BINARY_DIR}/font_data.cpp
        -DNAME=kFont -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/embed.cmake
    DEPENDS ${LUCERNA_FONT} ${CMAKE_CURRENT_SOURCE_DIR}/cmake/embed.cmake
    COMMENT "Building the font into the program")
add_library(lucerna_font STATIC src/font/atlas.cpp ${CMAKE_CURRENT_BINARY_DIR}/font_data.cpp)
target_include_directories(lucerna_font PUBLIC src)
target_link_libraries(lucerna_font PRIVATE Freetype::Freetype)
target_compile_options(lucerna_font PRIVATE ${LUCERNA_WARNINGS})

if(LUCERNA_BUILD_APP)
    find_package(SDL3 CONFIG QUIET)
    if(NOT SDL3_FOUND)
        message(STATUS "SDL3 not found: downloading it")
        include(FetchContent)
        set(SDL_SHARED OFF CACHE BOOL "" FORCE)
        set(SDL_STATIC ON CACHE BOOL "" FORCE)
        set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
        FetchContent_Declare(SDL3
            GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
            GIT_TAG release-3.4.22
            GIT_SHALLOW TRUE
            EXCLUDE_FROM_ALL)
        FetchContent_MakeAvailable(SDL3)
    endif()

    add_executable(lucerna src/app/main.cpp src/app/view.cpp)
    target_link_libraries(lucerna PRIVATE lucerna_script lucerna_font SDL3::SDL3)
    target_compile_options(lucerna PRIVATE ${LUCERNA_WARNINGS})
    if(WIN32 AND TARGET SDL3::SDL3-shared)
        # Keep SDL3.dll beside the program, where Windows looks for it.
        add_custom_command(TARGET lucerna POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                $<TARGET_FILE:SDL3::SDL3-shared> $<TARGET_FILE_DIR:lucerna>)
    endif()
endif()

if(LUCERNA_BUILD_TESTS)
    enable_testing()
    add_executable(lucerna_test tests/test_main.cpp)
    target_link_libraries(lucerna_test PRIVATE lucerna_script lucerna_font)
    target_compile_options(lucerna_test PRIVATE ${LUCERNA_WARNINGS})
    add_test(NAME lucerna_test COMMAND lucerna_test ${CMAKE_CURRENT_SOURCE_DIR}/tests/scripts)

    if(LUCERNA_BUILD_APP)
        # Opens the window with no display and runs a few frames.
        add_test(NAME smoke COMMAND lucerna ${CMAKE_CURRENT_SOURCE_DIR}/games/hello/main.nox --frames 5)
        set_tests_properties(smoke PROPERTIES ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software")
    endif()
endif()
