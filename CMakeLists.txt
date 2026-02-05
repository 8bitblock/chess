cmake_minimum_required(VERSION 3.14)
project(LANChess)

# Organize projects into folders in VS
set_property(GLOBAL PROPERTY USE_FOLDERS ON)

set(CMAKE_CXX_STANDARD 17)

# --- Options ---
# Renamed from BUILD_HEADLESS to avoid stale cache issues on user machines
option(ENABLE_HEADLESS_MODE "Build without Graphics for testing" OFF)
message(STATUS "ENABLE_HEADLESS_MODE: ${ENABLE_HEADLESS_MODE}")

# --- Dependencies ---
include(FetchContent)

# THC Chess Library
FetchContent_Declare(
    thc_chess
    GIT_REPOSITORY https://github.com/billforsternz/thc-chess-library.git
    GIT_TAG master
    PATCH_COMMAND ${CMAKE_COMMAND} -DSOURCE_DIR=. -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/patch_thc.cmake
)
FetchContent_MakeAvailable(thc_chess)

# Raylib
if(NOT ENABLE_HEADLESS_MODE)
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
    ${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/game.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/network.cpp
    # Include headers for IDE visibility
    ${CMAKE_CURRENT_SOURCE_DIR}/src/game.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/network.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/utils.h
)

if(NOT ENABLE_HEADLESS_MODE)
    list(APPEND SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/src/ui.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/src/ui.h
        ${CMAKE_CURRENT_SOURCE_DIR}/src/embedded_assets.h
    )
else()
    # In headless, we might still want ui.h visible, or not.
    # But usually ui.h depends on raylib types if not mocked.
    # We mocked Color in ui.h, so it is safe to include.
    list(APPEND SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/src/ui.h)
endif()

list(REMOVE_DUPLICATES SOURCES)

# --- Executable ---
add_executable(LANChess ${SOURCES})
set_target_properties(LANChess PROPERTIES FOLDER "App")

# --- Linking ---

# THC Link
# The library might expose THC_CHESS_INCLUDE but we can't rely on variable scope propagation.
# We will verify the include path. Assuming it is under src based on the repo structure.
target_include_directories(LANChess PRIVATE ${thc_chess_SOURCE_DIR}/src)
target_link_libraries(LANChess PRIVATE thc_chess_static)


# Raylib Link
if(NOT ENABLE_HEADLESS_MODE)
    target_link_libraries(LANChess PRIVATE raylib)
    if(WIN32)
        # Windows specific linking for Raylib
        target_link_libraries(LANChess PRIVATE winmm gdi32 user32 shell32)
    endif()
    target_compile_definitions(LANChess PRIVATE USE_RAYLIB)
else()
    target_compile_definitions(LANChess PRIVATE HEADLESS)
endif()

# Networking libraries (Winsock)
if(WIN32)
    target_link_libraries(LANChess PRIVATE ws2_32)
endif()

# Networking libraries for Linux (if any extra needed, usually builtin)
if(UNIX)
    target_link_libraries(LANChess PRIVATE pthread)
endif()

# Windows Static Linking flags for the final distribution
if(WIN32)
    # Prevent conflicts between Windows.h (included via Winsock) and Raylib
    target_compile_definitions(LANChess PRIVATE WIN32_LEAN_AND_MEAN NOGDI NOUSER)

    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU")
        set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -static -static-libgcc -static-libstdc++")
    endif()
endif()
