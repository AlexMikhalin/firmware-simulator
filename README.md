# Firmware Simulator

A hardware-independent embedded firmware simulator written in C++17.

## Goals

- Demonstrate clean embedded software architecture.
- Separate firmware logic from clocks, sensors, relays, and UART boundaries.
- Model deterministic periodic tasks and device state transitions.
- Validate binary protocol framing and CRC integrity.
- Run the same core under host tests and CI.

## Build

Requirements: CMake 3.20+, Python 3.12, and a C++17 compiler.

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
.\build\app\Debug\firmware_sim.exe
```

## Architecture

- `Interfaces.hpp`: hardware abstraction boundaries.
- `Can.hpp`: simulated CAN bus, ECU nodes, CRC validation, and fixed-capacity ring buffers.
- `Scheduler.hpp`: cooperative periodic task scheduler.
- `Device.hpp`: device state machine and telemetry generation.
- `Protocol.hpp`: compact binary protocol with CRC16.
- `app`: host simulation composition root.
- `tests`: behavior and protocol tests.

The project does not require physical hardware. Mock implementations replace the
clock, temperature sensor, and relay; real HAL implementations can later satisfy
the same interfaces.
