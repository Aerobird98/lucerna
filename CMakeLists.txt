# Lucerna: a roguelike engine with a grid of glyphs, drawn with SDL3 and
# scripted in Nox.
#
#   git submodule update --init
#   cmake -B build && cmake --build build
#   ctest --test-dir build --output-on-failure
#   build/lucerna games/avernus/main.nox
#
# SDL3 (3.4 or newer, for SDL_LoadPNG) is taken from the system when CMake
# finds it (MSYS2 has mingw-w64-ucrt-x86_64-sdl3) and downloaded and built
# otherwise.
cmake_minimum_required(VERSION 3.24)
project(lucerna VERSION 0.305.1 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

option(LUCERNA_BUILD_APP "Build the lucerna program (needs SDL3)" ON)
# The Android package is built by Gradle (android/), which sets this. A
# build on an Android system itself (Termux on a phone) is the program,
# as on a desktop.
option(LUCERNA_TEXT_ONLY "Build the lucerna program with no SDL in it: it plays in words only (--text)" OFF)
option(LUCERNA_APK "Build libmain.so for the Android package, not the program" OFF)
option(LUCERNA_BUILD_TESTS "Build and register the tests" ON)

if(MSVC)
    set(LUCERNA_WARNINGS /W4)
else()
    set(LUCERNA_WARNINGS -Wall -Wextra -Wpedantic)
endif()

# Every system works out the same numbers, so that a game plays the same on
# all of them (a proof from a phone, on a computer): a * b + c is two
# roundings, never fused into one, which Clang does by default where the
# processor can (ARM: phones, Apple's computers). MSVC does not fuse.
if(NOT MSVC)
    add_compile_options(-ffp-contract=off)
endif()

# The engine and Nox built with sanitizers (GCC, Clang): address,undefined
# names memory used wrongly and undefined behaviour where they happen, thread
# names memory that two threads use at once. Slower; for the checks of every
# change.
set(LUCERNA_SANITIZE "" CACHE STRING "Sanitizers to build with: address,undefined or thread")
if(LUCERNA_SANITIZE)
    add_compile_options(-fsanitize=${LUCERNA_SANITIZE} -fno-sanitize-recover=all -fno-omit-frame-pointer)
    add_link_options(-fsanitize=${LUCERNA_SANITIZE})
endif()

# The fuzzers of tests/fuzz (Clang only): the engine and Nox built for
# libFuzzer, with the sanitizers, and a program for each reader fuzzed.
option(LUCERNA_FUZZ "Build the fuzzers of tests/fuzz with Clang's libFuzzer" OFF)
if(LUCERNA_FUZZ)
    add_compile_options(-fsanitize=fuzzer-no-link,address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
endif()

# Nox, from the submodule.
if(NOT EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/extern/nox/CMakeLists.txt)
    message(FATAL_ERROR "extern/nox is empty: run git submodule update --init")
endif()
# The tests format the scripts with the nox command (not in the package).
if(LUCERNA_BUILD_TESTS AND NOT LUCERNA_APK)
    set(NOX_BUILD_CLI ON)
endif()
add_subdirectory(extern/nox EXCLUDE_FROM_ALL)

# The core: the grid and what goes with it. Knows nothing of SDL or Nox.
find_package(Threads REQUIRED)
add_library(lucerna_core STATIC src/core/core.cpp src/core/animation.cpp src/core/crew.cpp src/core/disk.cpp src/core/overdraw.cpp
    src/core/noise.cpp src/core/pad.cpp src/core/pointer.cpp src/core/rng.cpp src/core/sight.cpp src/core/ways.cpp src/core/dungeon.cpp)
target_include_directories(lucerna_core PUBLIC src)
target_link_libraries(lucerna_core PUBLIC Threads::Threads)
target_compile_options(lucerna_core PRIVATE ${LUCERNA_WARNINGS})

# The voxel view: models of cubes, the scene they stand in and its picture.
# Knows nothing of SDL or Nox.
add_library(lucerna_voxel STATIC src/voxel/model.cpp src/voxel/scene.cpp src/voxel/rays.cpp src/voxel/painter.cpp
            src/voxel/sprites.cpp src/voxel/shades.cpp src/voxel/casts.cpp src/voxel/waters.cpp src/voxel/ground.cpp
            src/voxel/volume.cpp src/voxel/air.cpp src/voxel/tracer.cpp)
target_include_directories(lucerna_voxel PUBLIC src)
target_link_libraries(lucerna_voxel PUBLIC lucerna_core)
target_compile_options(lucerna_voxel PRIVATE ${LUCERNA_WARNINGS})

# The scripts: a Nox VM and the modules the engine gives it, those written
# in Nox (lib/*.nox) built into the program.
file(GLOB LUCERNA_LIBRARY CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/lib/*.nox)
# (The list goes to the script with | between its files: a ; would end the
# command in a shell.)
list(JOIN LUCERNA_LIBRARY "|" LUCERNA_LIBRARY_ARGUMENT)
add_custom_command(
    OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/library.cpp
    COMMAND ${CMAKE_COMMAND} -DOUTPUT=${CMAKE_CURRENT_BINARY_DIR}/library.cpp
        "-DSOURCES=${LUCERNA_LIBRARY_ARGUMENT}" -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/library.cmake
    DEPENDS ${LUCERNA_LIBRARY} ${CMAKE_CURRENT_SOURCE_DIR}/cmake/library.cmake
    COMMENT "Building lib/*.nox into the program"
    VERBATIM)
add_library(lucerna_script STATIC src/script/script.cpp src/script/check.cpp src/script/args.cpp
    src/script/screen.cpp src/script/store.cpp src/script/terminal.cpp src/script/games.cpp src/script/sound.cpp src/script/voxel.cpp
    src/script/tape.cpp src/script/proof.cpp src/script/recorder.cpp src/script/monkey.cpp
    src/script/rl/rl.cpp src/script/rl/field.cpp src/script/rl/rng.cpp src/script/rl/sight.cpp
    src/script/rl/ways.cpp src/script/rl/dungeon.cpp
    ${CMAKE_CURRENT_BINARY_DIR}/library.cpp)
target_include_directories(lucerna_script PRIVATE src)
target_link_libraries(lucerna_script PUBLIC lucerna_core lucerna_voxel PRIVATE nox::nox)
target_compile_options(lucerna_script PRIVATE ${LUCERNA_WARNINGS})

# The font: pixel fonts and the glyph atlas. Knows nothing of SDL.
add_library(lucerna_font STATIC src/font/font.cpp src/font/atlas.cpp src/font/tiles.cpp
    src/font/sheet.cpp)
target_include_directories(lucerna_font PUBLIC src)
target_compile_options(lucerna_font PRIVATE ${LUCERNA_WARNINGS})

# Games in one file (zip archives, by miniz). Knows nothing of SDL.
add_library(lucerna_pack STATIC src/pack/pack.cpp extern/miniz/miniz.c)
target_include_directories(lucerna_pack PUBLIC src PRIVATE extern/miniz)
target_link_libraries(lucerna_pack PRIVATE lucerna_core)
target_compile_definitions(lucerna_pack PRIVATE MINIZ_NO_STDIO MINIZ_NO_TIME)
set_source_files_properties(src/pack/pack.cpp PROPERTIES COMPILE_OPTIONS "${LUCERNA_WARNINGS}")

if(LUCERNA_BUILD_APP)
    if(NOT LUCERNA_TEXT_ONLY)
        find_package(SDL3 3.4 CONFIG QUIET)
    endif()
    if(NOT LUCERNA_TEXT_ONLY AND NOT SDL3_FOUND)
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

    # What a window takes is what needs SDL: a program that plays in words
    # only (LUCERNA_TEXT_ONLY) is built of the rest.
    set(LUCERNA_APP_SOURCES src/app/main.cpp src/app/commands.cpp src/app/editor.cpp src/app/options.cpp src/app/source.cpp
        src/app/files.cpp src/app/proofs.cpp)
    set(LUCERNA_SDL)
    if(NOT LUCERNA_TEXT_ONLY)
        list(APPEND LUCERNA_APP_SOURCES src/app/fault.cpp src/app/input.cpp src/app/play.cpp src/app/dialogs.cpp src/app/screens.cpp
            src/app/view.cpp src/app/fonts.cpp src/app/audio.cpp)
        set(LUCERNA_SDL SDL3::SDL3)
    else()
        list(APPEND LUCERNA_APP_SOURCES src/app/windowless.cpp)
    endif()
    if(LUCERNA_APK)
        # In the Android package the program is libmain.so, which SDL's Java activity
        # loads and runs (android/, see its README).
        add_library(main SHARED ${LUCERNA_APP_SOURCES})
        target_link_libraries(main PRIVATE lucerna_script lucerna_font lucerna_pack SDL3::SDL3)
        target_compile_options(main PRIVATE ${LUCERNA_WARNINGS})
        target_compile_definitions(main PRIVATE LUCERNA_VERSION="${PROJECT_VERSION}" LUCERNA_APK)
    else()
        add_executable(lucerna ${LUCERNA_APP_SOURCES})
        if(WIN32)
            # The program's icon, as Windows shows it for the file.
            enable_language(RC)
            target_sources(lucerna PRIVATE src/app/icon.rc)
            if(MINGW)
                # The compiler's own libraries go into the program, so that
                # it needs none of them beside it.
                target_link_options(lucerna PRIVATE -static)
            endif()
        elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
            # Likewise: of the system the program then asks only for its C
            # library, which an older system has too (see the release
            # files in docs/building.md).
            target_link_options(lucerna PRIVATE -static-libstdc++ -static-libgcc)
        endif()
        # lucerna --dap: Nox's debug adapter, serving the editor while the
        # game runs, and lucerna --test: Nox's test runner with the engine's
        # modules (docs/tools.md). Only the desktop has an editor.
        # And lucerna --text: Nox's line editor, the one of its REPL, for
        # the lines typed at a terminal.
        add_library(lucerna_dap STATIC extern/nox/cli/dap.c extern/nox/cli/protocol.c extern/nox/cli/host.c extern/nox/cli/test.c
            extern/nox/cli/line.c)
        target_include_directories(lucerna_dap PUBLIC extern/nox/cli)
        target_link_libraries(lucerna_dap PUBLIC nox::nox)
        if(MSVC)
            target_compile_definitions(lucerna_dap PRIVATE _CRT_SECURE_NO_WARNINGS)
        endif()
        target_link_libraries(lucerna PRIVATE lucerna_script lucerna_font lucerna_pack lucerna_dap ${LUCERNA_SDL})
        target_compile_options(lucerna PRIVATE ${LUCERNA_WARNINGS})
        target_compile_definitions(lucerna PRIVATE LUCERNA_VERSION="${PROJECT_VERSION}" LUCERNA_DAP)
        if(LUCERNA_TEXT_ONLY)
            target_compile_definitions(lucerna PRIVATE LUCERNA_TEXT_ONLY)
        endif()
    endif()
    if(WIN32 AND TARGET SDL3::SDL3-shared)
        # Keep SDL3.dll beside the program, where Windows looks for it.
        add_custom_command(TARGET lucerna POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                $<TARGET_FILE:SDL3::SDL3-shared> $<TARGET_FILE_DIR:lucerna>)
    endif()
endif()

if(LUCERNA_FUZZ)
    foreach(reader pack proof picture model)
        string(TOUPPER ${reader} upper)
        add_executable(fuzz_${reader} tests/fuzz/fuzz.cpp)
        target_compile_definitions(fuzz_${reader} PRIVATE LUCERNA_FUZZ_${upper})
        target_link_libraries(fuzz_${reader} PRIVATE lucerna_script lucerna_font lucerna_pack)
        target_link_options(fuzz_${reader} PRIVATE -fsanitize=fuzzer)
    endforeach()
endif()

if(LUCERNA_BUILD_TESTS)
    enable_testing()
    add_executable(lucerna_test tests/engine/test_main.cpp tests/engine/air_test.cpp tests/engine/core_test.cpp
                   tests/engine/map_test.cpp tests/engine/input_test.cpp tests/engine/font_test.cpp
                   tests/engine/pack_test.cpp tests/engine/script_test.cpp tests/engine/tape_test.cpp
                   tests/engine/tracer_test.cpp tests/engine/voxel_test.cpp)
    target_link_libraries(lucerna_test PRIVATE lucerna_script lucerna_font lucerna_pack)
    target_compile_options(lucerna_test PRIVATE ${LUCERNA_WARNINGS})
    add_test(NAME lucerna_test COMMAND lucerna_test ${CMAKE_CURRENT_SOURCE_DIR}/tests/engine/scripts
             ${CMAKE_CURRENT_SOURCE_DIR}/tests/tutorial)

    # Every Nox script of the repository is written the one way nox -f
    # writes it (Nox's tools/format.py, run with Nox's own command).
    find_package(Python3 COMPONENTS Interpreter)
    if(TARGET nox_cli AND Python3_FOUND)
        add_dependencies(lucerna_test nox_cli)
        # docs/tutorial.md shows the steps of tests/tutorial as they are.
        add_test(NAME tutorial COMMAND Python3::Interpreter ${CMAKE_CURRENT_SOURCE_DIR}/tools/tutorial.py
                 ${CMAKE_CURRENT_SOURCE_DIR})
        # The documents keep the rules of CONTRIBUTING.md that can be counted
        # (Nox's tools/docs.py, against tools/docs.txt).
        add_test(NAME docs COMMAND Python3::Interpreter ${CMAKE_CURRENT_SOURCE_DIR}/extern/nox/tools/docs.py
                 --root ${CMAKE_CURRENT_SOURCE_DIR})
        add_test(NAME format COMMAND Python3::Interpreter ${CMAKE_CURRENT_SOURCE_DIR}/extern/nox/tools/format.py
                 --check --root ${CMAKE_CURRENT_SOURCE_DIR} $<TARGET_FILE:nox_cli>)
    endif()
    # And the engine's C++ the one way .clang-format says, where the version
    # is found that wrote it: each version writes some things its own way.
    find_program(LUCERNA_CLANG_FORMAT clang-format-18)
    if(LUCERNA_CLANG_FORMAT)
        file(GLOB_RECURSE sources CONFIGURE_DEPENDS src/*.cpp src/*.hpp tests/*.cpp tests/*.hpp)
        add_test(NAME format_cpp COMMAND ${LUCERNA_CLANG_FORMAT} --dry-run --Werror ${sources})
    endif()
    # Every text the game asks for is in its languages, with its values, and
    # the game's own modules import none of its outputs.
    if(Python3_FOUND)
        foreach(name texts layers)
            add_test(NAME ${name}_avernus COMMAND Python3::Interpreter
                     ${CMAKE_CURRENT_SOURCE_DIR}/games/avernus/tools/${name}.py)
        endforeach()
    endif()

    if(LUCERNA_BUILD_APP)
        # The checks a program built with no window runs too come first in
        # each part; those of the window are left out of it (LUCERNA_TEXT_ONLY).
        add_test(NAME check_avernus COMMAND lucerna check ${CMAKE_CURRENT_SOURCE_DIR}/games/avernus)
        add_test(NAME check_based COMMAND lucerna check ${CMAKE_CURRENT_SOURCE_DIR}/tests/smoke/based)
        if(NOT LUCERNA_TEXT_ONLY)
            # Opens the window with no display and runs a few frames.
            add_test(NAME smoke_avernus COMMAND lucerna ${CMAKE_CURRENT_SOURCE_DIR}/games/avernus/main.nox --frames 5 --store ${CMAKE_CURRENT_BINARY_DIR}/store)
            # The same with a font from a PNG file.
            add_test(NAME smoke_font COMMAND lucerna ${CMAKE_CURRENT_SOURCE_DIR}/tests/smoke/font.nox --frames 5 --store ${CMAKE_CURRENT_BINARY_DIR}/store)
            # What shows the models of the game to who makes them.
            add_test(NAME smoke_models COMMAND lucerna ${CMAKE_CURRENT_SOURCE_DIR}/games/avernus/art/voxels/look.nox --frames 5 --store ${CMAKE_CURRENT_BINARY_DIR}/store)
            # The small game of the README.
            add_test(NAME smoke_lantern COMMAND lucerna ${CMAKE_CURRENT_SOURCE_DIR}/tests/smoke/lantern.nox --frames 5 --store ${CMAKE_CURRENT_BINARY_DIR}/store)
            # A game built on another one, and a picture kept of each of its frames.
            add_test(NAME smoke_based COMMAND lucerna ${CMAKE_CURRENT_SOURCE_DIR}/tests/smoke/based --frames 3 --store ${CMAKE_CURRENT_BINARY_DIR}/store
                     --picture "${CMAKE_CURRENT_BINARY_DIR}/based-#.png")
            add_test(NAME smoke_pictures COMMAND ${CMAKE_COMMAND} -E compare_files ${CMAKE_CURRENT_BINARY_DIR}/based-00000.png ${CMAKE_CURRENT_BINARY_DIR}/based-00002.png)
            set_tests_properties(smoke_based PROPERTIES FIXTURES_SETUP based)
            set_tests_properties(smoke_pictures PROPERTIES FIXTURES_REQUIRED based)
            add_test(NAME nox_based_test COMMAND lucerna --test ${CMAKE_CURRENT_SOURCE_DIR}/tests/smoke/based/based_test.nox)
            # Sounds whose device is not there at first (tests/engine/audio_test.cpp).
            add_executable(audio_test tests/engine/audio_test.cpp src/app/audio.cpp src/app/files.cpp)
            target_link_libraries(audio_test PRIVATE lucerna_core SDL3::SDL3)
            target_compile_options(audio_test PRIVATE ${LUCERNA_WARNINGS})
            add_test(NAME audio_test COMMAND audio_test ${CMAKE_CURRENT_SOURCE_DIR}/tests/smoke/blip.wav)
            # What is drawn again and what is not (tests/engine/view_test.cpp).
            add_executable(view_test tests/engine/view_test.cpp src/app/view.cpp)
            target_link_libraries(view_test PRIVATE lucerna_core lucerna_voxel lucerna_font SDL3::SDL3)
            target_compile_options(view_test PRIVATE ${LUCERNA_WARNINGS})
            add_test(NAME view_test COMMAND view_test ${CMAKE_CURRENT_SOURCE_DIR}/tests/engine/scripts/cube.vox)
            # Sounds, played on nothing.
            add_test(NAME smoke_sound COMMAND lucerna ${CMAKE_CURRENT_SOURCE_DIR}/tests/smoke/sound.nox --frames 5 --store ${CMAKE_CURRENT_BINARY_DIR}/store)
        else()
            # With no window, a game is not played in one, and that is said.
            add_test(NAME windowless COMMAND lucerna ${CMAKE_CURRENT_SOURCE_DIR}/games/avernus)
            set_tests_properties(windowless PROPERTIES PASS_REGULAR_EXPRESSION "built with no window")
        endif()
        # The tests written in Nox: the engine's library and the game's.
        file(GLOB LUCERNA_NOX_TESTS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/tests/smoke/*_test.nox
             ${CMAKE_CURRENT_SOURCE_DIR}/tests/lib/*_test.nox ${CMAKE_CURRENT_SOURCE_DIR}/games/avernus/tests/*_test.nox)
        foreach(test ${LUCERNA_NOX_TESTS})
            get_filename_component(name ${test} NAME_WE)
            add_test(NAME nox_${name} COMMAND lucerna --test ${test})
        endforeach()
        if(NOT LUCERNA_TEXT_ONLY)
            # Proofs (docs/proofs.md): each one in a game's tests/proofs/ folder
            # (proofs/, for the games that are tests themselves) is played again
            # and must now run to its end.
            file(GLOB LUCERNA_PROOFS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/games/*/tests/proofs/*.proof
                 ${CMAKE_CURRENT_SOURCE_DIR}/tests/*/proofs/*.proof)
            set(LUCERNA_PROOF_TESTS)
            foreach(proof ${LUCERNA_PROOFS})
                get_filename_component(folder ${proof} DIRECTORY)
                get_filename_component(game ${folder} DIRECTORY)
                if(NOT EXISTS ${game}/main.nox)
                    get_filename_component(game ${game} DIRECTORY)
                endif()
                get_filename_component(gameName ${game} NAME)
                get_filename_component(name ${proof} NAME_WE)
                add_test(NAME proof_${gameName}_${name} COMMAND lucerna ${game} --proof ${proof})
                list(APPEND LUCERNA_PROOF_TESTS proof_${gameName}_${name})
            endforeach()
            # Saved games (a game's tests/saves/ folder, one store in each folder): the
            # game starts from a copy of each and must take it up or turn it
            # down without failing, however old or broken it is.
            file(GLOB LUCERNA_SAVES LIST_DIRECTORIES true ${CMAKE_CURRENT_SOURCE_DIR}/games/*/tests/saves/*)
            foreach(saved ${LUCERNA_SAVES})
                if(IS_DIRECTORY ${saved})
                    get_filename_component(folder ${saved} DIRECTORY)
                    get_filename_component(tests ${folder} DIRECTORY)
                    get_filename_component(game ${tests} DIRECTORY)
                    get_filename_component(gameName ${game} NAME)
                    get_filename_component(name ${saved} NAME)
                    set(store ${CMAKE_CURRENT_BINARY_DIR}/saves/${gameName}/${name})
                    add_test(NAME save_copy_${gameName}_${name}
                             COMMAND ${CMAKE_COMMAND} -DFROM=${saved} -DTO=${store} -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/fresh_copy.cmake)
                    set_tests_properties(save_copy_${gameName}_${name} PROPERTIES FIXTURES_SETUP save_${gameName}_${name})
                    add_test(NAME save_${gameName}_${name} COMMAND lucerna ${game} --frames 400 --store ${store})
                    set_tests_properties(save_${gameName}_${name} PROPERTIES FIXTURES_REQUIRED save_${gameName}_${name})
                    list(APPEND LUCERNA_SAVE_TESTS save_${gameName}_${name})
                endif()
            endforeach()
        endif()
        # The game played in words, by the lines of a file (--text): a new one,
        # that one gone on with, and one left in the oldest version whose games
        # go on.
        function(lucerna_text_test name from says)
            add_test(NAME ${name}
                     COMMAND ${CMAKE_COMMAND} -DLUCERNA=$<TARGET_FILE:lucerna> -DGAME=${CMAKE_CURRENT_SOURCE_DIR}/games/avernus
                             -DLINES=${CMAKE_CURRENT_SOURCE_DIR}/games/avernus/tests/text.txt -DFROM=${from}
                             -DSTORE=${CMAKE_CURRENT_BINARY_DIR}/stores/${name} "-DSAYS=${says}" -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/text.cmake)
        endfunction()
        lucerna_text_test(text_avernus "" "The game is kept.")
        lucerna_text_test(text_avernus_again ${CMAKE_CURRENT_BINARY_DIR}/stores/text_avernus "Welcome back down here.")
        lucerna_text_test(text_avernus_older ${CMAKE_CURRENT_SOURCE_DIR}/games/avernus/tests/saves/older "The game has changed since you left.")
        set_tests_properties(text_avernus PROPERTIES FIXTURES_SETUP text_avernus)
        set_tests_properties(text_avernus_again PROPERTIES FIXTURES_REQUIRED text_avernus)
        # A game in words that fails leaves a proof that plays again to the
        # same end: a mistake of the script, and a loop that never ends.
        foreach(how fail spin)
            add_test(NAME proved_${how}
                     COMMAND ${CMAKE_COMMAND} -DLUCERNA=$<TARGET_FILE:lucerna> -DGAME=${CMAKE_CURRENT_SOURCE_DIR}/tests/proved
                             -DLINES=${CMAKE_CURRENT_SOURCE_DIR}/tests/proved/${how}.txt -DSTORE=${CMAKE_CURRENT_BINARY_DIR}/proved-${how}
                             "-DSAYS=Error (" -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/proved.cmake)
        endforeach()
        # Lines typed at a terminal, as a person types them (tools/typed.py).
        if(Python3_FOUND AND NOT WIN32)
            add_test(NAME typed COMMAND Python3::Interpreter ${CMAKE_CURRENT_SOURCE_DIR}/tools/typed.py $<TARGET_FILE:lucerna>
                     ${CMAKE_CURRENT_SOURCE_DIR}/tests/typed ${CMAKE_CURRENT_SOURCE_DIR}/extern/nox/tools)
        endif()
        # A game as one file, and as the program itself: packed, fused, run.
        add_test(NAME pack_avernus COMMAND lucerna pack ${CMAKE_CURRENT_SOURCE_DIR}/games/avernus ${CMAKE_CURRENT_BINARY_DIR}/avernus.lucerna)
        if(NOT LUCERNA_TEXT_ONLY)
            add_test(NAME smoke_package COMMAND lucerna ${CMAKE_CURRENT_BINARY_DIR}/avernus.lucerna --frames 5 --store ${CMAKE_CURRENT_BINARY_DIR}/store)
        endif()
        add_test(NAME fuse_avernus COMMAND lucerna fuse ${CMAKE_CURRENT_BINARY_DIR}/avernus.lucerna ${CMAKE_CURRENT_BINARY_DIR}/avernus${CMAKE_EXECUTABLE_SUFFIX})
        if(NOT LUCERNA_TEXT_ONLY)
            add_test(NAME smoke_fused COMMAND ${CMAKE_CURRENT_BINARY_DIR}/avernus${CMAKE_EXECUTABLE_SUFFIX} --frames 5 --store ${CMAKE_CURRENT_BINARY_DIR}/store)
        endif()
        if(NOT LUCERNA_TEXT_ONLY)
            # With no game named and none where it is started, the engine's own
            # screen of games.
            add_test(NAME smoke_launcher COMMAND lucerna --frames 5 WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
        endif()
        set_tests_properties(pack_avernus PROPERTIES FIXTURES_SETUP package)
        set_tests_properties(fuse_avernus PROPERTIES FIXTURES_SETUP fused FIXTURES_REQUIRED package)
        if(NOT LUCERNA_TEXT_ONLY)
            set_tests_properties(smoke_package PROPERTIES FIXTURES_REQUIRED package)
            set_tests_properties(smoke_fused PROPERTIES FIXTURES_REQUIRED fused)
            set_tests_properties(smoke_avernus smoke_font smoke_models smoke_lantern smoke_based smoke_sound smoke_package smoke_fused smoke_launcher ${LUCERNA_PROOF_TESTS} ${LUCERNA_SAVE_TESTS} PROPERTIES ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
        endif()
    endif()
endif()
