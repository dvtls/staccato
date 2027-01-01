# Generated Cmake Pico project file

cmake_minimum_required(VERSION 3.13)

# Enable debug mode (only if asserts desired)
# set(CMAKE_BUILD_TYPE Debug)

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
set(sdkVersion 2.2.0)
set(toolchainVersion 14_2_Rel1)
set(picotoolVersion 2.2.0-a4)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================
set(PICO_BOARD pico2_w CACHE STRING "Board type")

# Pull in Raspberry Pi Pico SDK (must be before project)
include(pico_sdk_import.cmake)

project(staccato C CXX ASM)

# Initialise the Raspberry Pi Pico SDK
pico_sdk_init()

# Add executable. Default name is the project name, version 0.1
add_executable(staccato 
main.cpp
key.cpp
mux.cpp
core1_scanning.cpp
piano.cpp
usb_descriptors.c
)

pico_set_program_name(staccato "staccato")
pico_set_program_version(staccato "0.1")

# Modify the below lines to enable/disable output over UART/USB
pico_enable_stdio_uart(staccato 0)
pico_enable_stdio_usb(staccato 0)

# Add the standard library to the build
target_link_libraries(staccato      
pico_stdlib)

# Add the standard include files to the build
target_include_directories(staccato PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}
)

# Add any user requested libraries
target_link_libraries(staccato 
    hardware_spi        
    pico_multicore
    tinyusb_device
    tinyusb_board
    # Only if planning to run a blink diagnosis
    # pico_cyw43_arch_none  
)

# Define any user defined macros
# When defined, turns on time and missed cycle monitoring utilities for sensor scan time (all 85 keys)
# target_compile_definitions(staccato PRIVATE SCAN_TIME_MONITOR)
# When defined, turns on time monitoring utilities for sensor process time (one key at a time)
# target_compile_definitions(staccato PRIVATE PROCESS_TIME_MONITOR)
# When defined, enables printf serial reporting (high chance of frequent multicoreQueue overload; use with debug mode OFF only)
# target_compile_definitions(staccato PRIVATE SERIAL_MONITOR)
# When defined, enables printf MIDI reporting via serial (prints when key is pressed)
# target_compile_definitions(staccato PRIVATE MIDI_MONITOR)
# When defined, enables hardware calibration mode
# target_compile_definitions(staccato PRIVATE HARDWARE_CALIBRATION_MODE)
pico_add_extra_outputs(staccato)

