cmake_minimum_required(VERSION 3.24)
project(bpsu_firmware LANGUAGES C ASM)

if(NOT CMAKE_SYSTEM_NAME STREQUAL "Generic" OR NOT CMAKE_C_COMPILER_VERSION VERSION_EQUAL "14.3.1")
    message(FATAL_ERROR "Configure with -DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi.cmake and Arm GNU Toolchain 14.3.Rel1")
endif()

find_program(KAITAI_COMPILER NAMES kaitai-struct-compiler REQUIRED)
execute_process(COMMAND "${KAITAI_COMPILER}" --version
    RESULT_VARIABLE kaitai_result OUTPUT_VARIABLE kaitai_version OUTPUT_STRIP_TRAILING_WHITESPACE)
if(NOT kaitai_result EQUAL 0 OR NOT kaitai_version STREQUAL "kaitai-struct-compiler 0.11")
    message(FATAL_ERROR "Kaitai Struct compiler 0.11 is required (found '${kaitai_version}')")
endif()

set(protocol_schema "${CMAKE_CURRENT_SOURCE_DIR}/src/protocol/bpsu_frame.ksy")
set(protocol_output "${CMAKE_CURRENT_BINARY_DIR}/generated/protocol")
add_custom_command(
    OUTPUT "${protocol_output}/bpsu_frame.h" "${protocol_output}/bpsu_frame.cpp"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${protocol_output}"
    COMMAND "${KAITAI_COMPILER}" -t cpp_stl --cpp-standard 11 --outdir "${protocol_output}" "${protocol_schema}"
    DEPENDS "${protocol_schema}" "${KAITAI_COMPILER}"
    VERBATIM)
add_custom_target(protocol_codegen DEPENDS "${protocol_output}/bpsu_frame.h" "${protocol_output}/bpsu_frame.cpp")

set(BPSU_AUX_OUTPUT_MV "5000" CACHE STRING "Nominal auxiliary output for the fitted JP1 and JP2 settings")
set_property(CACHE BPSU_AUX_OUTPUT_MV PROPERTY STRINGS 5000 9000)
if(NOT BPSU_AUX_OUTPUT_MV MATCHES "^(5000|9000)$")
    message(FATAL_ERROR "BPSU_AUX_OUTPUT_MV must be 5000 or 9000")
endif()

add_executable(bpsu
    src/bringup.c
    src/drivers/bq25730.c
    src/drivers/ina226.c
    src/drivers/hdc1080.c
    src/drivers/tps25730.c)
set_target_properties(bpsu PROPERTIES SUFFIX ".elf")
target_compile_features(bpsu PRIVATE c_std_11)
target_include_directories(bpsu PRIVATE src)
target_compile_options(bpsu PRIVATE
    -mcpu=cortex-m0plus -mthumb -Os -g3 -ffunction-sections -fdata-sections
    $<$<COMPILE_LANGUAGE:C>:-Wall;-Wextra>)
add_subdirectory(bsp)
add_dependencies(bpsu protocol_codegen)

add_custom_command(TARGET bpsu POST_BUILD
    COMMAND "${CMAKE_OBJCOPY}" -O binary "$<TARGET_FILE:bpsu>" "${CMAKE_CURRENT_BINARY_DIR}/bpsu.bin"
    BYPRODUCTS "${CMAKE_CURRENT_BINARY_DIR}/bpsu.bin"
    VERBATIM)
