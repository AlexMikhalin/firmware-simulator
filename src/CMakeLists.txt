add_library(firmware_simulator
    Can.cpp
    Device.cpp
    Protocol.cpp
    Scheduler.cpp
)

target_include_directories(firmware_simulator
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/../include
)

target_compile_features(firmware_simulator PUBLIC cxx_std_17)
