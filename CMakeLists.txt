cmake_minimum_required(VERSION 3.20)
project(PokeRogalik LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
set(BUILD_TESTING OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG 5.5
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(raylib)

set(GAME_SOURCES pokemon.cpp map.cpp game.cpp storage.cpp)

add_executable(pokerogalik main.cpp raylib_ui.cpp ${GAME_SOURCES})
set_target_properties(pokerogalik PROPERTIES OUTPUT_NAME "pokerogalik-3d")
target_link_libraries(pokerogalik PRIVATE raylib)
target_include_directories(pokerogalik PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
file(GLOB_RECURSE POKEROGALIK_ASSET_FILES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/*")
add_custom_target(pokerogalik-assets ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/assets"
            "$<TARGET_FILE_DIR:pokerogalik>/assets"
    SOURCES ${POKEROGALIK_ASSET_FILES}
)
add_dependencies(pokerogalik pokerogalik-assets)

add_executable(pokerogalik-console console_main.cpp ${GAME_SOURCES})
target_include_directories(pokerogalik-console PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

if(MSVC)
    target_compile_options(pokerogalik PRIVATE /W4 /EHsc /utf-8)
    target_compile_options(pokerogalik-console PRIVATE /W4 /EHsc /utf-8)
else()
    target_compile_options(pokerogalik PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(pokerogalik-console PRIVATE -Wall -Wextra -Wpedantic)
endif()
