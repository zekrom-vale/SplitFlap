cmake_minimum_required(VERSION 3.13...3.27)

# --- Hardcode RP2350 / Pico 2W Settings ---
# We use CACHE ... FORCE to ensure these override any existing or default settings
set(PICO_BOARD pico2_w CACHE STRING "Board type" FORCE)
set(PICO_PLATFORM rp2350-arm-s CACHE STRING "Platform type" FORCE)

# --- Fetch the Pico SDK ---
include(FetchContent)
set(PICO_SDK_FETCH_FROM_GIT ON)

FetchContent_Declare(
    pico_sdk
    GIT_REPOSITORY https://github.com/raspberrypi/pico-sdk.git
    GIT_TAG        2.2.0
    GIT_SUBMODULES_RECURSE ON # Critical: SDK needs tinyusb, cyw43, etc.
)

FetchContent_GetProperties(pico_sdk)
if(NOT pico_sdk_POPULATED)
    FetchContent_MakeAvailable(pico_sdk)
    
    # FORCE the path to the fetched source so the SDK doesn't look in the project root
    set(PICO_SDK_PATH ${pico_sdk_SOURCE_DIR} CACHE PATH "Pico SDK path" FORCE)
    
    # Define the platform files location explicitly to prevent the error you saw
    set(PICO_CMAKE_PRELOAD_PLATFORM_FILE ${pico_sdk_SOURCE_DIR}/cmake/preload/platforms/rp2350-arm-s.cmake CACHE FILEPATH "" FORCE)
    
    include(${pico_sdk_SOURCE_DIR}/pico_sdk_init.cmake)
endif()


set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

project(SplitFlap C CXX ASM)
# This finds the source directory where FetchContent downloaded the SDK
set(CMAKE_C_STANDARD 23)
set(CMAKE_CXX_STANDARD 23)

# initialize the Raspberry Pi Pico SDK
pico_sdk_init()

# rest of your project
add_executable(main
    Conductor.cpp
    DisplayArbiter.cpp
    Flap.cpp
    Interpreter.cpp
    MqttManager.cpp
    Output.cpp
    SplitFlaps.cpp
    StepperMotor.cpp
    Creator.cpp
    DisplayMessage.cpp
    Input.cpp
    main.cpp
    ntp_utils.cpp
    ShiftRegister.cpp
    SplitFlapSection.cpp
)
pico_generate_pio_header(main ${CMAKE_CURRENT_LIST_DIR}/shift_register.pio)

# --- Fetch nlohmann_json ---
FetchContent_Declare(
    json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG        v3.11.3  # Using a stable tag is recommended over 'master'
)

# --- Fetch libcron ---
# libcron includes the 'date' library dependency automatically in its CMake flow
FetchContent_Declare(
    libcron
    GIT_REPOSITORY https://github.com/PerMalmberg/libcron.git
    GIT_TAG        v1.3.0
    # Patch: replace 'tm.tm_gmtoff' with '0' or a manual calculation.
    # Since Pico usually gets time via NTP/SNTP and handles offsets via TZ environment,
    # and tm_gmtoff isn't in Newlib, we force it to 0 or calculate it.
    PATCH_COMMAND sed -i "s/tm.tm_gmtoff/0/g" libcron/src/CronClock.cpp
)

# Make both available
FetchContent_MakeAvailable(json libcron)

# ... (Project and executable definitions, e.g., add_executable(main ...))

# Add libraries and link dependencies
target_link_libraries(main
    pico_stdlib
    pico_aon_timer
    hardware_gpio
    hardware_pio
    pico_lwip_sntp
    pico_cyw43_arch_lwip_poll
    pico_lwip_mqtt
    pico_multicore      # Essential for dual-core RP2350
    pico_sync           # Provides the hardware-backed sync primitives
    nlohmann_json::nlohmann_json
    libcron             # This now provides the include paths automatically
)

# 7. --- Troubleshooting Header Paths ---
# If #include <libcron/Cron.h> still fails, libcron's CMake might not be 
# exporting the include directory properly to the parent. We can force it:
target_include_directories(main PRIVATE 
    ${libcron_SOURCE_DIR}/libcron/include
    ${libcron_SOURCE_DIR}/libcron/externals/date/include
)

# Crucial for 'uint32_t' in some environments: link pico_stdlib to libcron target directly
# This injects the Pico SDK's system headers into libcron's build process.
target_link_libraries(libcron INTERFACE pico_stdlib)

# Add these definitions to tell the C++ library that we have a threading provider
target_compile_definitions(main PRIVATE
    _GNU_SOURCE
    _POSIX_THREADS
)

# Crucial: This flag tells the linker to allow standard C++ threading headers
target_compile_options(main PRIVATE
    -fexceptions
)

# You MUST define the country code for the Wi-Fi chip
target_compile_definitions(main PRIVATE
    CYW43_LWIP=1
)

# create map/bin/hex/uf2 file in addition to ELF.
pico_add_extra_outputs(main)

# Enable USB or UART output (Standard I/O)
#pico_enable_stdio_usb(SplitFlap 1)
#pico_enable_stdio_uart(SplitFlap 0)

target_include_directories(main PRIVATE
    ${CMAKE_CURRENT_BINARY_DIR}
)

target_include_directories(main PRIVATE
    ${WORKING_DIRECTORY}/include
)