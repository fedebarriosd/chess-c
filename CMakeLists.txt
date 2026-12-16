cmake_minimum_required(VERSION 3.16)
project(chess
        VERSION 1.0.0
        DESCRIPTION "A chess game written in C with raylib"
        LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(CHESS_IS_TOP_LEVEL ON)
else()
    set(CHESS_IS_TOP_LEVEL OFF)
endif()

option(CHESS_BUILD_APP     "Build the graphical application (needs raylib)" ON)
option(CHESS_BUILD_TESTS   "Build the test suite"                          ${CHESS_IS_TOP_LEVEL})
option(CHESS_BUILD_TOOLS   "Build command line tools (perft)"               ${CHESS_IS_TOP_LEVEL})
option(CHESS_FETCH_RAYLIB  "Download raylib when it is not installed"       ON)
option(CHESS_SANITIZE      "Build with AddressSanitizer and UBSan"          OFF)

include(GNUInstallDirs)

function(chess_set_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive-)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wshadow)
        if(CHESS_SANITIZE)
            target_compile_options(${target} PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
            target_link_options(${target} PRIVATE -fsanitize=address,undefined)
        endif()
    endif()
endfunction()

# ---------------------------------------------------------------------------
# Rules engine: no graphics dependencies, usable and testable on its own.
# ---------------------------------------------------------------------------
add_library(chess_core STATIC
        src/core/attacks.c
        src/core/game.c
        src/core/movegen.c
        src/core/notation.c
        src/core/position.c)
target_include_directories(chess_core PUBLIC src/core)
chess_set_warnings(chess_core)

# ---------------------------------------------------------------------------
# Application
# ---------------------------------------------------------------------------
if(CHESS_BUILD_APP)
    find_package(raylib QUIET)
    if(raylib_FOUND AND raylib_VERSION VERSION_LESS 5.5)
        message(STATUS "Found raylib ${raylib_VERSION}, but 5.5 or newer is required")
        set(raylib_FOUND FALSE)
    endif()

    if(NOT raylib_FOUND)
        if(NOT CHESS_FETCH_RAYLIB)
            message(FATAL_ERROR "raylib >= 5.5 not found. Install it or configure with -DCHESS_FETCH_RAYLIB=ON.")
        endif()
        message(STATUS "raylib not found, downloading it with FetchContent")
        include(FetchContent)
        set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
        FetchContent_Declare(raylib
                GIT_REPOSITORY https://github.com/raysan5/raylib.git
                GIT_TAG 5.5
                GIT_SHALLOW TRUE)
        FetchContent_MakeAvailable(raylib)
        # Keep the downloaded copy out of `cmake --install`: it is only a build dependency.
        set_property(DIRECTORY ${raylib_SOURCE_DIR} PROPERTY EXCLUDE_FROM_ALL TRUE)
    else()
        message(STATUS "Using raylib ${raylib_VERSION}")
    endif()

    add_executable(chess
            src/app/app.c
            src/app/assets.c
            src/app/main.c
            src/app/view.c)
    target_link_libraries(chess PRIVATE chess_core raylib)
    if(UNIX AND NOT APPLE)
        target_link_libraries(chess PRIVATE m)
    endif()
    target_include_directories(chess PRIVATE src/app)
    chess_set_warnings(chess)

    # Lets the executable find its assets after `cmake --install`.
    set_source_files_properties(src/app/assets.c PROPERTIES COMPILE_DEFINITIONS
            "CHESS_INSTALL_ASSET_DIR=\"${CMAKE_INSTALL_FULL_DATADIR}/chess/assets\"")

    # Run straight from the build directory: assets/ sits next to the binary.
    add_custom_command(TARGET chess POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_directory
                    ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:chess>/assets
            COMMENT "Copying assets next to the executable")

    install(TARGETS chess RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
    install(DIRECTORY assets/ DESTINATION ${CMAKE_INSTALL_DATADIR}/chess/assets)
    install(FILES LICENSE CREDITS.md DESTINATION ${CMAKE_INSTALL_DOCDIR})
endif()

# ---------------------------------------------------------------------------
# Tools and tests
# ---------------------------------------------------------------------------
if(CHESS_BUILD_TOOLS)
    add_executable(chess-perft tools/perft.c)
    target_link_libraries(chess-perft PRIVATE chess_core)
    chess_set_warnings(chess-perft)
endif()

if(CHESS_BUILD_TESTS)
    enable_testing()
    foreach(name perft rules)
        add_executable(test_${name} tests/test_${name}.c)
        target_link_libraries(test_${name} PRIVATE chess_core)
        target_include_directories(test_${name} PRIVATE tests)
        chess_set_warnings(test_${name})
        add_test(NAME ${name} COMMAND test_${name})
    endforeach()
endif()
