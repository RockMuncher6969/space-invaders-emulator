cmake_minimum_required(VERSION 3.10)
project(space-invaders)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_FLAGS -Wall)

add_executable(${CMAKE_PROJECT_NAME} ${CMAKE_SOURCE_DIR}/src/main.c ${CMAKE_SOURCE_DIR}/src/opcodes.c)
target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE ${CMAKE_SOURCE_DIR}/lib/unix/SDL3/libSDL3.so)
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE ${CMAKE_SOURCE_DIR}/include/unix)