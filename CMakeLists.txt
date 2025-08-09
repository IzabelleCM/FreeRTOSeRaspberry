# Generated Cmake Pico project file

cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
include(FetchContent) #utilizando isso para baixar dependencias como cmake

# Initialise pico_sdk from installed location
# (note this can come from environment, CMake cache etc)

# == DO NOT EDIT THE FOLLOWING LINES for the Raspberry Pi Pico VS Code Extension to work ==
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 2.1.1)
set(toolchainVersion 14_2_Rel1)
set(picotoolVersion 2.1.1)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================

set(PICO_BOARD pico_w CACHE STRING "Board type")

# Pull in Raspberry Pi Pico SDK (must be before project)
include(pico_sdk_import.cmake)

project(Tarefa-1 C CXX ASM)

# Initialise the Raspberry Pi Pico SDK
pico_sdk_init()

# Add executable. Default name is the project name, version 0.1

add_executable(Tarefa-1 Tarefa-1.c)

pico_set_program_name(Tarefa-1 "Tarefa-1")
pico_set_program_version(Tarefa-1 "0.1")

# Modify the below lines to enable/disable output over UART/USB
pico_enable_stdio_uart(Tarefa-1 1)
pico_enable_stdio_usb(Tarefa-1 1)

# Add the standard library to the build
target_link_libraries(Tarefa-1
        pico_stdlib
        hardware_pwm)

# Add the standard include files to the build
target_include_directories(Tarefa-1 PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}
)


add_subdirectory(include/oled)

# Add any user requested libraries
target_link_libraries(Tarefa-1
        hardware_adc
        hardware_i2c
        freertos_kernel
        oled
        hardware_pwm
        )

target_include_directories(Tarefa-1 PUBLIC
  include/oled
)


pico_add_extra_outputs(Tarefa-1)

#Adicionando Freertos vvvvv

FetchContent_Declare( freertos_kernel
  GIT_REPOSITORY https://github.com/FreeRTOS/FreeRTOS-Kernel.git
  GIT_TAG        main #Note: Best practice to use specific git-hash or tagged version
)

add_library(freertos_config INTERFACE)
target_include_directories(freertos_config SYSTEM
INTERFACE
    include
)

set( FREERTOS_HEAP "4" CACHE STRING "" FORCE)
# Select the native compile PORT
set( FREERTOS_PORT "GCC_RP2040" CACHE STRING "" FORCE)
# Select the cross-compile PORT
if (CMAKE_CROSSCOMPILING)
  set(FREERTOS_PORT "GCC_RP2040" CACHE STRING "" FORCE)
endif()

FetchContent_MakeAvailable(freertos_kernel)

#include($ENV{FREERTOS_KERNEL_PATH}/portable/ThirdyParty/GCC/RP2040/Freertos_KERNEL_import.cmake)

# ====================================================================================

