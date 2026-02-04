cmake_minimum_required(VERSION 3.14)
project(LANChess)

set(CMAKE_CXX_STANDARD 17)

# --- Options ---
option(BUILD_HEADLESS "Build without Graphics for testing" OFF)

# --- Dependencies ---
include(FetchContent)

# THC Chess Library
FetchContent_Declare(
    thc_chess
    GIT_REPOSITORY https://github.com/billforsternz/thc-chess-library.git
    GIT_TAG master
    PATCH_COMMAND sh -c "sed -i '1i #include <cstdint>' src/ChessPosition.h && sed -i '1i #include <cstdint>' src/ChessDefs.h"
)
FetchContent_MakeAvailable(thc_chess)

# Raylib
if(NOT BUILD_HEADLESS)
    FetchContent_Declare(
        raylib
        GIT_REPOSITORY https://github.com/raysan5/raylib.git
        GIT_TAG master
    )
    # Build raylib as static
    set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(raylib)
endif()


# --- Sources ---
set(SOURCES
    src/main.cpp
    src/game.cpp
    src/network.cpp
)

if(NOT BUILD_HEADLESS)
    list(APPEND SOURCES src/ui.cpp)
endif()

# --- Executable ---
add_executable(LANChess ${SOURCES})

# --- Linking ---

# THC Link
# The library might expose THC_CHESS_INCLUDE but we can't rely on variable scope propagation.
# We will verify the include path. Assuming it is under src based on the repo structure.
target_include_directories(LANChess PRIVATE ${thc_chess_SOURCE_DIR}/src)
target_link_libraries(LANChess PRIVATE thc_chess_static)


# Raylib Link
if(NOT BUILD_HEADLESS)
    target_link_libraries(LANChess PRIVATE raylib)
    if(WIN32)
        # Windows specific linking for Raylib and Networking
        target_link_libraries(LANChess PRIVATE winmm gdi32 user32 shell32 ws2_32)
    endif()
    target_compile_definitions(LANChess PRIVATE USE_RAYLIB)
else()
    target_compile_definitions(LANChess PRIVATE HEADLESS)
endif()

# Networking libraries for Linux (if any extra needed, usually builtin)
if(UNIX)
    target_link_libraries(LANChess PRIVATE pthread)
endif()

# Windows Static Linking flags for the final distribution
if(WIN32)
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -static -static-libgcc -static-libstdc++")
endif()
