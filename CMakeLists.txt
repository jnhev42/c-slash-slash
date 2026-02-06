cmake_minimum_required(VERSION 3.19)
include(CMakePrintHelpers)
project(KNIGHT_GAME)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
add_definitions(-std=c++20)

add_custom_target(copy_assets
        COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_CURRENT_LIST_DIR}/resources ${CMAKE_CURRENT_BINARY_DIR}
)

cmake_print_variables(KNIGHT_GAME_SOURCE_DIR SDL2_PATH)

# includes cmake/FindSDL2.cmake
set(CMAKE_MODULE_PATH ${KNIGHT_GAME_SOURCE_DIR}/cmake)
set(CMAKE_BUILD_TYPE Debug)

add_compile_options("-O3")
add_compile_options("-g" "-Wall" "-Wextra" "-Wno-unused-parameter" "-Wno-sign-compare")

set(SDL2_PATH ".\\sdl2")
find_package(SDL2 REQUIRED)
find_package(SDL2_ttf REQUIRED)
find_package(SDL2_image REQUIRED)
include_directories(${SDL2_INCLUDE_DIR} ${SDL2_TTF_INCLUDE_DIR} ${SDL2_IMAGE_INCLUDE_DIR})
cmake_print_variables(SDL2_INCLUDE_DIR)

set(
        GAME_FILES
        game/mainfunction.cpp
)

file(GLOB_RECURSE ENGINE_FILES "engine/*.cpp")

cmake_print_variables(ENGINE_FILES)

file(GLOB_RECURSE FRAMEWORK_FILES "src/*.cpp")

cmake_print_variables(FRAMEWORK_FILES)

set(ENV{LSAN_OPTIONS} "suppressions=supp.txt")
set(SOURCE_FILES ${GAME_FILES} ${FRAMEWORK_FILES} ${ENGINE_FILES})

add_executable(SDL2_App ${SOURCE_FILES})
target_link_libraries(SDL2_App ${SDL2_LIBRARY} ${SDL2_TTF_LIBRARY} ${SDL2_IMAGE_LIBRARY})

target_compile_options(SDL2_App PRIVATE -g -D_REENTRANT)
#need to compile SDL2 with debuginfo to trace SDL-based leaks
#target_compile_options(SDL2_App PRIVATE -fsanitize=address,undefined,leak -fno-omit-frame-pointer)
#target_link_options(SDL2_App PRIVATE -fsanitize=address,undefined,leak -fno-omit-frame-pointer)
target_link_options(SDL2_App PRIVATE -g)
target_link_options(SDL2_App PRIVATE -L/usr/local/lib -Wl,-rpath,/usr/local/lib -Wl,--enable-new-dtags -lSDL2)


add_dependencies(SDL2_App copy_assets)
