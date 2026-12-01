#pragma once

#include "firmware/Interfaces.hpp"
#include "firmware/Protocol.hpp"

#include <cstdint>

namespace firmware {

enum class DeviceState : std::uint8_t {
    Starting,
    Nominal,
    SensorFault,
    SafeMode
};

class Device {
public:
    Device(Clock& clock, TemperatureSensor& sensor, Relay& relay);

    void initialize();
    void tick();

    DeviceState state() const;
    Protocol::Frame latestTelemetry() const;
    std::uint32_t telemetryCount() const;

private:
    Clock& clock_;
    TemperatureSensor& sensor_;
    Relay& relay_;

    DeviceState state_ = DeviceState::Starting;
    float temperatureLimitCelsius_ = 80.0F;
    std::uint8_t sequence_ = 0U;
    Protocol::Frame latestTelemetry_{};
};

} // namespace firmware
