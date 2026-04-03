cmake_minimum_required(VERSION 3.16)
project(KingdomOfKrozII CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ─── Find SDL2 ───────────────────────────────────────────────────────────────
find_package(SDL2 REQUIRED)

# ─── Font header generation ──────────────────────────────────────────────────
# Run generate_font.py at configure time to produce src/font_data.hpp.
# Only regenerate if the script is newer than the output.
set(FONT_SCRIPT  "${CMAKE_CURRENT_SOURCE_DIR}/assets/generate_font.py")
set(FONT_HEADER  "${CMAKE_CURRENT_SOURCE_DIR}/src/font_data.hpp")

add_custom_command(
    OUTPUT  "${FONT_HEADER}"
    COMMAND python3 "${FONT_SCRIPT}"
    DEPENDS "${FONT_SCRIPT}"
    COMMENT "Generating CP437 font atlas header (font_data.hpp)"
    VERBATIM
)
add_custom_target(generate_font DEPENDS "${FONT_HEADER}")

# ─── Level data header generation ────────────────────────────────────────────
set(LEVELS_SCRIPT "${CMAKE_CURRENT_SOURCE_DIR}/assets/generate_levels.py")
set(LEVELS_HEADER "${CMAKE_CURRENT_SOURCE_DIR}/src/levels_data.hpp")

add_custom_command(
    OUTPUT  "${LEVELS_HEADER}"
    COMMAND python3 "${LEVELS_SCRIPT}"
    DEPENDS "${LEVELS_SCRIPT}"
    COMMENT "Generating level data header (levels_data.hpp)"
    VERBATIM
)
add_custom_target(generate_levels DEPENDS "${LEVELS_HEADER}")

# ─── Source files ────────────────────────────────────────────────────────────
set(SOURCES
    src/main.cpp
    src/globals.cpp
    src/renderer.cpp
    src/audio.cpp
    src/input.cpp
    src/ui.cpp
    src/playfield.cpp
    src/levels.cpp
    src/effects.cpp
    src/player.cpp
    src/creatures.cpp
    src/game.cpp
)

add_executable(kroz ${SOURCES})

# font_data.hpp and levels_data.hpp must exist before compiling
add_dependencies(kroz generate_font generate_levels)

# ─── Include paths ───────────────────────────────────────────────────────────
target_include_directories(kroz PRIVATE
    ${SDL2_INCLUDE_DIRS}
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
)

# ─── Link libraries ──────────────────────────────────────────────────────────
target_link_libraries(kroz PRIVATE ${SDL2_LIBRARIES})

# ─── Compiler warnings ───────────────────────────────────────────────────────
target_compile_options(kroz PRIVATE
    -Wall -Wextra -Wshadow -Wno-unused-parameter
)

# ─── charview — CH_ constant debug viewer ────────────────────────────────────
add_executable(charview src/charview.cpp src/renderer.cpp)
add_dependencies(charview generate_font)
target_include_directories(charview PRIVATE
    ${SDL2_INCLUDE_DIRS}
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
)
target_link_libraries(charview PRIVATE ${SDL2_LIBRARIES})
target_compile_options(charview PRIVATE -Wall -Wextra -Wno-unused-parameter)

# ─── Build type defaults ─────────────────────────────────────────────────────
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "" FORCE)
endif()
