# One Xbox 360 game, statically recompiled

cmake_minimum_required(VERSION 3.25)
project(game LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(SDK "${CMAKE_CURRENT_SOURCE_DIR}/sdk")
include(${SDK}/cmake/XexRecomp.cmake)

file(GLOB XEX_HOST_SOURCES CONFIGURE_DEPENDS src/*/*.cpp)
list(FILTER XEX_HOST_SOURCES EXCLUDE REGEX "/src/game/")

# build.bat passes GAME_XEX and scans it with the target `symbols`
if(GAME_XEX)
    add_xex_scan(${GAME_XEX} game.toml)
endif()

# no config yet: the scan writes it, the change reconfigures
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS config/game.toml)
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/config/game.toml)
    file(STRINGS config/game.toml GAME_SYMBOLS REGEX "^\\[symbols\\]")
endif()
if(NOT GAME_SYMBOLS)
    message(STATUS "config/game.toml is not written yet, run build.bat")
    return()
endif()

# the game's names and partitions, as config/game.toml has them
xex_config_value(GAME_PATH game.toml path)
xex_config_value(GAME_LIBRARY game.toml library)
xex_config_value(GAME_TITLE game.toml title_name)
xex_config_value(GAME_PARTITIONS game.toml partitions)
get_filename_component(GAME_XEX "${GAME_PATH}" NAME)
get_filename_component(GAME_EXE "${GAME_LIBRARY}" NAME_WLE)

# for build.bat and release.bat, and for src/common/game_info.cpp
file(WRITE ${CMAKE_BINARY_DIR}/game_exe.txt "${GAME_EXE}\n")
file(CONFIGURE OUTPUT ${CMAKE_BINARY_DIR}/names/game_names.h @ONLY CONTENT
"#define GAME_TITLE \"${GAME_TITLE}\"
#define GAME_EXE \"${GAME_EXE}\"
#define GAME_XEX \"${GAME_XEX}\"
")

add_xex_image(${GAME_EXE} ${GAME_XEX} game.toml ${GAME_PARTITIONS} game)
target_include_directories(${GAME_EXE} PRIVATE ${CMAKE_BINARY_DIR}/names)

# Only the Zstandard decoder is linked into the Windows host.
FetchContent_Declare(fnc_zstd GIT_REPOSITORY https://github.com/facebook/zstd.git
    GIT_TAG f8745da6ff1ad1e7bab384bd1f9d742439278e99 SOURCE_SUBDIR unused)
FetchContent_MakeAvailable(fnc_zstd)
set(Z ${fnc_zstd_SOURCE_DIR}/lib)
file(GLOB ZSTD_DECODER "${Z}/decompress/*.c")
add_library(fnc_decoder STATIC ${ZSTD_DECODER} ${Z}/common/debug.c
    ${Z}/common/entropy_common.c ${Z}/common/error_private.c ${Z}/common/fse_decompress.c
    ${Z}/common/xxhash.c ${Z}/common/zstd_common.c)
target_compile_definitions(fnc_decoder PRIVATE ZSTD_DISABLE_ASM ZSTD_LEGACY_SUPPORT=0)
target_include_directories(fnc_decoder PUBLIC ${Z})
target_link_libraries(${GAME_EXE} PRIVATE fnc_decoder ole32 uuid bcrypt)
target_link_options(${GAME_EXE} PRIVATE "-Wl,/pdbaltpath:${GAME_EXE}.pdb")
configure_file("${fnc_zstd_SOURCE_DIR}/LICENSE" "${CMAKE_BINARY_DIR}/ZSTD-LICENSE.txt" COPYONLY)
