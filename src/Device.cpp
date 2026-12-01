#include "firmware/Device.hpp"

#include <cmath>
#include <limits>
#include <stdexcept>

namespace firmware {

Device::Device(Clock& clock, TemperatureSensor& sensor, Relay& relay)
    : clock_(clock)
    , sensor_(sensor)
    , relay_(relay)
{}

void Device::initialize()
{
    relay_.setEnabled(false);
    state_ = DeviceState::Nominal;
}

void Device::tick()
{
    if (state_ == DeviceState::Starting) {
        throw std::logic_error("Device must be initialized before tick");
    }

    const float temperature = sensor_.readCelsius();
    if (!std::isfinite(temperature)) {
        state_ = DeviceState::SensorFault;
        relay_.setEnabled(false);
    } else if (temperature >= temperatureLimitCelsius_) {
        state_ = DeviceState::SafeMode;
        relay_.setEnabled(false);
    } else {
        state_ = DeviceState::Nominal;
        relay_.setEnabled(true);
    }

    const float protocolTemperature =
        std::isfinite(temperature) ? temperature : 0.0F;
    const Telemetry telemetry{
        clock_.now(),
        protocolTemperature,
        state_ == DeviceState::Nominal
    };
    latestTelemetry_ = Protocol::encode(telemetry, sequence_++);
}

DeviceState Device::state() const
{
    return state_;
}

Protocol::Frame Device::latestTelemetry() const
{
    return latestTelemetry_;
}

std::uint32_t Device::telemetryCount() const
{
    return sequence_;
}

} // namespace firmware
