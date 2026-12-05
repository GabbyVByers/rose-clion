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

add_library(rose_library STATIC
        rose/rose.h
        rose/source/rose.c
        rose/source/rose_internal.h
        rose/source/rose_internal.c
        rose/source/rose_image.c
        rose/source/rose_texture.c
        rose/source/rose_shape.c
        rose/source/rose_sprite.c
        rose/source/rose_font.c
        rose/source/rose_text.c
        rose/source/png.h
        rose/source/png.c
        rose/source/font.h
        rose/source/font.c
        ${ROSE_SHADER_OUTPUTS})

set_source_files_properties(rose/source/rose_internal.c PROPERTIES OBJECT_DEPENDS "${ROSE_SHADER_OUTPUTS}")

target_include_directories(rose_library PUBLIC rose PRIVATE rose/source ${VULKAN_SDK}/Include)
target_compile_options(rose_library PRIVATE -Wall -Wextra -Wpedantic "--embed-dir=${ROSE_SHADER_BINARY_DIR}")
target_link_libraries(rose_library PRIVATE ${VULKAN_SDK}/Lib/SDL3.lib)

add_executable(rose main.c)
target_compile_options(rose PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(rose PRIVATE rose_library)

# The tests reach into rose's internals, so they see its private headers and SDL.
add_executable(rose_test tests/rose_test.c)
target_include_directories(rose_test PRIVATE rose/source ${VULKAN_SDK}/Include)
target_compile_options(rose_test PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(rose_test PRIVATE rose_library ${VULKAN_SDK}/Lib/SDL3.lib)

foreach(target rose rose_test)
    add_custom_command(TARGET ${target} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different ${VULKAN_SDK}/Bin/SDL3.dll $<TARGET_FILE_DIR:${target}>
            VERBATIM)
endforeach()

enable_testing()
add_test(NAME rose_test COMMAND rose_test WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

# Each misuse must be caught with the given message.
foreach(misuse png_missing:PNG.CHECK.FAILED
               font_missing:FONT.CHECK.FAILED
               font_in_use:ROSE.ASSERT.VIOLATED
               quit_leak:ROSE.ASSERT.VIOLATED
               draw_outside_frame:ROSE.CALL.ORDER.VIOLATED)
    string(REPLACE ":" ";" misuse ${misuse})
    list(GET misuse 0 name)
    list(GET misuse 1 message)
    add_test(NAME rose_test_${name} COMMAND rose_test ${name} WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
    set_tests_properties(rose_test_${name} PROPERTIES PASS_REGULAR_EXPRESSION ${message} FAIL_REGULAR_EXPRESSION "MISUSE NOT CAUGHT")
endforeach()
