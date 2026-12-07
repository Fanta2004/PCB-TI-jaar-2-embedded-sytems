# Generated Cmake Pico project file

cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Initialise pico_sdk from installed location
# (note this can come from environment, CMake cache etc)

# == DO NOT EDIT THE FOLLOWING LINES for the Raspberry Pi Pico VS Code Extension to work ==
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 2.3.1)
set(toolchainVersion 15_2_Rel1)
set(picotoolVersion 2.3.1)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================
set(PICO_BOARD pico CACHE STRING "Board type")

# Pull in Raspberry Pi Pico SDK (must be before project)
include(pico_sdk_import.cmake)

project(embedsyst C CXX ASM)

# Initialise the Raspberry Pi Pico SDK
pico_sdk_init()

# Add executable. Default name is the project name, version 0.1
add_executable(embedsyst embedsyst.c ir.c oled.c timer_main.c leds.c rotary.c potmeter.c rotary_pot_logic.c)

pico_set_program_name(embedsyst "embedsyst")
pico_set_program_version(embedsyst "0.1")

# Genereer automatisch nec_rx.pio.h uit nec_rx.pio
pico_generate_pio_header(embedsyst ${CMAKE_CURRENT_LIST_DIR}/nec_rx.pio)

# Add the standard include files to the build
target_include_directories(embedsyst PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}
)

# Add the standard library to the build
target_link_libraries(embedsyst
    pico_stdlib
    hardware_spi
    hardware_pio
    hardware_clocks
    hardware_gpio
    hardware_sync
    hardware_adc
    hardware_timer
)
        

# Modify the below lines to enable/disable output over UART/USB
# Standaard USB Serial ingeschakeld voor printf over de USB-kabel
pico_enable_stdio_usb(embedsyst 1)
pico_enable_stdio_uart(embedsyst 1)

pico_add_extra_outputs(embedsyst)
