set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR cortex-m0plus)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

find_program(CMAKE_C_COMPILER NAMES arm-none-eabi-gcc REQUIRED)
find_program(CMAKE_CXX_COMPILER NAMES arm-none-eabi-g++ REQUIRED)
find_program(CMAKE_OBJCOPY NAMES arm-none-eabi-objcopy REQUIRED)
set(CMAKE_ASM_COMPILER "${CMAKE_C_COMPILER}")

foreach(compiler IN ITEMS "${CMAKE_C_COMPILER}" "${CMAKE_CXX_COMPILER}")
    execute_process(COMMAND "${compiler}" --version
        RESULT_VARIABLE result OUTPUT_VARIABLE banner)
    if(NOT result EQUAL 0 OR NOT banner MATCHES "Arm GNU Toolchain 14\\.3\\.Rel1 \\(Build arm-14\\.174\\)\\) 14\\.3\\.1")
        message(FATAL_ERROR "${compiler} must be from Arm GNU Toolchain 14.3.Rel1 (Build arm-14.174)")
    endif()
endforeach()
