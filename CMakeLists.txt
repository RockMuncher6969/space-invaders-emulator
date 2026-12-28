cmake_minimum_required(VERSION 3.10)
project(space-invaders)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_FLAGS -Wall)

include(FetchContent)

FetchContent_Declare(
    SDL3
    GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
    GIT_TAG release-3.4.22
)
FetchContent_Declare(
    SDL3_Mixer
    GIT_REPOSITORY https://github.com/libsdl-org/SDL_mixer.git
    GIT_TAG release-3.2.4
)
FetchContent_MakeAvailable(SDL3 SDL3_mixer)

add_executable(
    ${CMAKE_PROJECT_NAME}
    ${CMAKE_SOURCE_DIR}/src/main.c
    ${CMAKE_SOURCE_DIR}/src/i8080.c
    ${CMAKE_SOURCE_DIR}/src/sound.c
    )
target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE SDL3::SDL3 SDL3_mixer::SDL3_mixer)
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE ${CMAKE_SOURCE_DIR}/include/unix)

add_custom_command(
    TARGET space-invaders POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    ${CMAKE_SOURCE_DIR}/sfx
    ${CMAKE_CURRENT_BINARY_DIR}/sfx
    )