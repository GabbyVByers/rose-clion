cmake_minimum_required(VERSION 4.4)
project(rose C)

set(CMAKE_C_STANDARD 23)

file(TO_CMAKE_PATH "$ENV{VULKAN_SDK}" VULKAN_SDK)
find_program(GLSLC glslc HINTS "${VULKAN_SDK}/Bin" REQUIRED)

set(ROSE_SHADER_SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/rose/shaders)
set(ROSE_SHADER_BINARY_DIR ${CMAKE_CURRENT_BINARY_DIR}/shaders)
set(ROSE_SHADER_OUTPUTS)

foreach(shader rose.vert rose.frag)
    add_custom_command(
            OUTPUT  ${ROSE_SHADER_BINARY_DIR}/${shader}.spv
            COMMAND ${CMAKE_COMMAND} -E make_directory ${ROSE_SHADER_BINARY_DIR}
            COMMAND ${GLSLC} ${ROSE_SHADER_SOURCE_DIR}/${shader} -o ${ROSE_SHADER_BINARY_DIR}/${shader}.spv
            DEPENDS ${ROSE_SHADER_SOURCE_DIR}/${shader}
            COMMENT "Compiling shader ${shader}"
            VERBATIM)
    list(APPEND ROSE_SHADER_OUTPUTS ${ROSE_SHADER_BINARY_DIR}/${shader}.spv)
endforeach()

add_executable(rose main.c
        rose/rose.h
        rose/source/rose.c
        rose/source/rose_internal.h
        rose/source/rose_internal.c
        rose/source/rose_image.c
        rose/source/rose_texture.c
        rose/source/rose_shape.c
        rose/source/rose_sprite.c
        rose/source/png.h
        rose/source/png.c
        ${ROSE_SHADER_OUTPUTS})

set_source_files_properties(rose/source/rose_internal.c PROPERTIES OBJECT_DEPENDS "${ROSE_SHADER_OUTPUTS}")

target_include_directories(rose PRIVATE rose ${VULKAN_SDK}/Include)
target_compile_options(rose PRIVATE -Wall -Wextra -Wpedantic "--embed-dir=${ROSE_SHADER_BINARY_DIR}")
target_link_libraries(rose PRIVATE ${VULKAN_SDK}/Lib/SDL3.lib)

