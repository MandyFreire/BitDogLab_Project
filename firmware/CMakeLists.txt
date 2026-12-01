cmake_minimum_required(VERSION 3.13)

set(PICO_BOARD pico_w CACHE STRING "Placa")

# Pico SDK: defina a variável de ambiente PICO_SDK_PATH apontando para o SDK
include(pico_sdk_import.cmake)

project(monitor_energia C CXX ASM)
set(CMAKE_C_STANDARD 11)
pico_sdk_init()

add_executable(monitor_energia main.c)
target_include_directories(monitor_energia PRIVATE ${CMAKE_CURRENT_LIST_DIR})
target_link_libraries(monitor_energia
    pico_stdlib
    hardware_adc
    pico_cyw43_arch_lwip_threadsafe_background
    pico_lwip_http)

# saída de texto pela USB (monitor serial a 115200)
pico_enable_stdio_usb(monitor_energia 1)
pico_enable_stdio_uart(monitor_energia 0)

pico_add_extra_outputs(monitor_energia)   # gera o .uf2 para arrastar na placa
