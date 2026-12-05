cmake_minimum_required(VERSION 4.4)
project(rose C)

set(CMAKE_C_STANDARD 23)

add_executable(rose main.c
        rose/rose.h
        rose/source/rose.c
        rose/source/rose_arena.c
        rose/source/rose_internal.h
        rose/source/rose_internal.c
        rose/source/rose_image.c)

target_include_directories(rose PRIVATE rose $ENV{VULKAN_SDK}/Include)
target_compile_options(rose PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(rose PRIVATE $ENV{VULKAN_SDK}/Lib/SDL3.lib)

