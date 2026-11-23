include(FetchContent)

set(hal "${CMAKE_CURRENT_SOURCE_DIR}/Drivers/STM32C0xx_HAL_Driver")
if(NOT EXISTS "${hal}/Inc/stm32c0xx_ll_i2c.h")
    message(FATAL_ERROR "Initialize the STM32C0xx_HAL_Driver submodule before configuring firmware")
endif()

# STM32CubeC0 v1.4.1 supplies the Core headers and pins the Device revision below.
FetchContent_Declare(cmsis_core
    URL https://codeload.github.com/STMicroelectronics/STM32CubeC0/tar.gz/e044287c0582f76d55455426355f133553368d52
    URL_HASH SHA256=efe1501374ccf2f5b84789e886633e865a9eabf137c797d9a5afd934f76bd476
    DOWNLOAD_EXTRACT_TIMESTAMP FALSE)
FetchContent_Declare(cmsis_device
    URL https://codeload.github.com/STMicroelectronics/cmsis-device-c0/tar.gz/bcc8d94fecb767d1afb53d8c12a8f87ebeb503a2
    URL_HASH SHA256=ee9030a5791551bc3039340c36d6bd280adbee43846b22e51601d0ab68013000
    DOWNLOAD_EXTRACT_TIMESTAMP FALSE)
FetchContent_MakeAvailable(cmsis_core cmsis_device)

target_sources(bpsu PRIVATE
    Src/main.c Src/gpio.c Src/i2c.c Src/stm32c0xx_it.c Src/system_stm32c0xx.c
    Src/syscalls.c Src/sysmem.c
    Src/board.c Src/i2c2_controller.c Src/mcu_adc.c
    Startup/startup_stm32c051k6tx.s
    "${hal}/Src/stm32c0xx_ll_gpio.c"
    "${hal}/Src/stm32c0xx_ll_i2c.c"
    "${hal}/Src/stm32c0xx_ll_utils.c")
target_include_directories(bpsu PRIVATE Inc)
target_include_directories(bpsu SYSTEM PRIVATE
    "${hal}/Inc" "${cmsis_core_SOURCE_DIR}/Drivers/CMSIS/Include" "${cmsis_device_SOURCE_DIR}/Include")
target_compile_definitions(bpsu PRIVATE STM32C051xx USE_FULL_LL_DRIVER BPSU_AUX_OUTPUT_MV=${BPSU_AUX_OUTPUT_MV})

set(linker_script "${CMAKE_CURRENT_SOURCE_DIR}/STM32C051K6TX_FLASH.ld")
set_property(TARGET bpsu APPEND PROPERTY LINK_DEPENDS "${linker_script}")
target_link_options(bpsu PRIVATE
    -mcpu=cortex-m0plus -mthumb --specs=nano.specs --specs=nosys.specs
    "-T${linker_script}" -Wl,--gc-sections "-Wl,-Map,${PROJECT_BINARY_DIR}/bpsu.map")
