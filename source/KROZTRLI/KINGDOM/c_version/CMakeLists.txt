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

# ─── Variant level data headers (other Kroz games) ───────────────────────────
# One src/levels_data_<game>.hpp per game, parsed from the Pascal sources in
# source/{KROZTRLI,SUPERKZ,LOSTKROZ,ADVKROZ}.
set(VARIANT_LEVELS_SCRIPT "${CMAKE_CURRENT_SOURCE_DIR}/assets/generate_variant_levels.py")
set(VARIANT_LEVEL_HEADERS)
foreach(game kingdom caverns dungeons return temple crusade lost lost_demo)
    list(APPEND VARIANT_LEVEL_HEADERS "${CMAKE_CURRENT_SOURCE_DIR}/src/levels_data_${game}.hpp")
endforeach()

add_custom_command(
    OUTPUT  ${VARIANT_LEVEL_HEADERS}
    COMMAND python3 "${VARIANT_LEVELS_SCRIPT}"
    DEPENDS "${VARIANT_LEVELS_SCRIPT}"
    COMMENT "Generating variant level data headers (levels_data_<game>.hpp)"
    VERBATIM
)
add_custom_target(generate_variant_levels DEPENDS ${VARIANT_LEVEL_HEADERS})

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
    src/level_select.cpp
    src/data_dir.cpp
    src/savegame.cpp
    src/effects.cpp
    src/player.cpp
    src/creatures.cpp
    src/game.cpp
)

add_executable(kroz ${SOURCES})

# font_data.hpp and levels_data_<game>.hpp must exist before compiling
add_dependencies(kroz generate_font generate_variant_levels)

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

# ─── Install ─────────────────────────────────────────────────────────────────
#   cmake --install build --prefix <dir>
# installs <dir>/bin/kroz and creates <dir>/game_data, where the game keeps its
# save files and high scores (it finds it as <exe dir>/../game_data).  That
# directory must be writable by the player, so prefer a user-owned prefix,
# e.g. --prefix ~/games/kroz.  $KROZ_DATA_DIR overrides the location.
install(TARGETS kroz RUNTIME DESTINATION bin)
install(DIRECTORY DESTINATION game_data)

# ─── Build type defaults ─────────────────────────────────────────────────────
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "" FORCE)
endif()
