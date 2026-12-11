# Perfect Paul ][ -- Votrax SC-01 firmware.
# SPDX-License-Identifier: GPL-3.0-or-later
#
# A SEPARATE project from the DECtalk firmware in the parent directory, for
# the reason the SP0256 one is: the DECtalk core carries proprietary notices,
# so nothing distributable can link it. This one links the SC-01 core
# (BSD-3, core/), the SP0256 firmware's letter-to-sound rules (GPL-3,
# ../sp0256/nrl.c) and the MIT slot PIO program shared with the DECtalk
# firmware, so the UF2 is GPL-3.
#
# The SC-01-A phoneme ROM, rom/sc01a.bin, is embedded at build time.
#
#   export PICO_SDK_PATH=/path/to/pico-sdk
#   export PICO_EXTRAS_PATH=/path/to/pico-extras
#   cmake --preset pico-pwm-release
#   cmake --build --preset pico-pwm-release

cmake_minimum_required(VERSION 3.13)

if(NOT DEFINED PICO_BOARD)
    set(PICO_BOARD pico)
endif()

# Before pico_sdk_init(), or they never reach the SDK's own sources. As in
# the SP0256 firmware: 4 KB stacks, and printf must never stall the audio.
add_compile_definitions(
    PICO_STACK_SIZE=4096
    PICO_CORE1_STACK_SIZE=4096
    PICO_STDIO_USB_STDOUT_TIMEOUT_US=0
)

include(${CMAKE_CURRENT_LIST_DIR}/pico_sdk_import.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/pico_extras_import.cmake)

project(perfectpaul2_sc01 C CXX ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

pico_sdk_init()

option(SC01_AUDIO_I2S "Use an I2S DAC/amplifier" ON)
option(SC01_SPEAK_STARTUP_BANNER "Speak a ready message after boot" ON)
set(SC01_PWM_GPIO 28 CACHE STRING "GPIO for PWM audio when I2S is disabled")

if(NOT PICO_PLATFORM STREQUAL "rp2040")
    message(WARNING "The SC-01 core is built in fixed point for the RP2040; "
                    "an RP2350 would run its float build faster.")
endif()

set(ROM ${CMAKE_CURRENT_LIST_DIR}/rom/sc01a.bin)
if(NOT EXISTS ${ROM})
    message(FATAL_ERROR "${ROM} is missing -- see rom/README.md")
endif()

# rom/sc01a.bin -> a C array, regenerated when the ROM changes.
set(ROM_C ${CMAKE_CURRENT_BINARY_DIR}/sc01_rom.c)
add_custom_command(
    OUTPUT ${ROM_C}
    COMMAND ${CMAKE_COMMAND} -DIN=${ROM} -DOUT=${ROM_C}
            -P ${CMAKE_CURRENT_LIST_DIR}/bin2c.cmake
    DEPENDS ${ROM} ${CMAKE_CURRENT_LIST_DIR}/bin2c.cmake)

set(SC01_VOICE_SOURCES
    ${CMAKE_CURRENT_LIST_DIR}/pp2_sc01.c
    ${CMAKE_CURRENT_LIST_DIR}/pp2_audio.c
    ${CMAKE_CURRENT_LIST_DIR}/text_sc01.c
    ${CMAKE_CURRENT_LIST_DIR}/../sp0256/nrl.c
    ${CMAKE_CURRENT_LIST_DIR}/core/sc01.c
    ${ROM_C}
)

# Everything that makes a sound goes through this, so the self test is
# always built against the backend, the core build and the optimisation the
# firmware uses.
#
# SC01_FIXED: integer filters, as the RP2040 has no FPU. SC01_IN_RAM and
# PICO_INT64_OPS_IN_RAM: the sample path, its tables and the 64-bit multiply
# it calls 22 times a sample run from SRAM. -O2 because that is what the
# core was measured at on this card (1401 cycles a sample, 2026-12-11).
function(pp2_configure_voice target)
    target_include_directories(${target} PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}
        ${CMAKE_CURRENT_LIST_DIR}/core
        ${CMAKE_CURRENT_LIST_DIR}/../sp0256
    )
    target_compile_definitions(${target} PRIVATE
        SC01_FIXED
        SC01_IN_RAM
        PICO_INT64_OPS_IN_RAM=1
    )
    target_compile_options(${target} PRIVATE -O2 -Wall)
    target_link_libraries(${target} PRIVATE pico_stdlib hardware_clocks)

    if(SC01_AUDIO_I2S)
        target_compile_definitions(${target} PRIVATE
            SC01_AUDIO_I2S=1
            PICO_AUDIO_I2S_MONO_OUTPUT=1
            PICO_AUDIO_I2S_MONO_INPUT=1
            PICO_AUDIO_I2S_CLOCK_PIN_BASE=20
            PICO_AUDIO_I2S_DATA_PIN=22
        )
        target_link_libraries(${target} PRIVATE pico_audio_i2s)
    else()
        target_compile_definitions(${target} PRIVATE
            SC01_AUDIO_I2S=0
            SC01_PWM_GPIO=${SC01_PWM_GPIO}
        )
        target_link_libraries(${target} PRIVATE pico_audio_pwm hardware_pwm)
    endif()

    pico_enable_stdio_usb(${target} 1)
    pico_enable_stdio_uart(${target} 0)
    pico_add_extra_outputs(${target})
endfunction()

add_executable(perfectpaul2_sc01 main_sc01.c ${SC01_VOICE_SOURCES})

# Shared verbatim with the DECtalk firmware, which is where it is maintained.
pico_generate_pio_header(perfectpaul2_sc01
    ${CMAKE_CURRENT_LIST_DIR}/../apple2_slot_rx.pio
)
target_compile_definitions(perfectpaul2_sc01 PRIVATE
    SC01_SPEAK_STARTUP_BANNER=$<BOOL:${SC01_SPEAK_STARTUP_BANNER}>
)
target_link_libraries(perfectpaul2_sc01 PRIVATE pico_multicore hardware_pio)
pp2_configure_voice(perfectpaul2_sc01)

# Standalone bring-up test and demo: speaks a script in a loop, needs no
# Apple II and no slot traffic. Single core.
option(SC01_BUILD_SELFTEST "Build the standalone self test" ON)
if(SC01_BUILD_SELFTEST)
    add_executable(perfectpaul2_sc01_selftest sc01_selftest.c ${SC01_VOICE_SOURCES})
    pp2_configure_voice(perfectpaul2_sc01_selftest)
endif()
