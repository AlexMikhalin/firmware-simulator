#include "firmware/Device.hpp"
#include "firmware/Protocol.hpp"

#include <cmath>
#include <iostream>
#include <limits>

namespace {

class TestClock final : public firmware::Clock {
public:
    firmware::Milliseconds now() const override
    {
        return now_;
    }
    void advance(firmware::Milliseconds milliseconds)
    {
        now_ += milliseconds;
    }
private:
    firmware::Milliseconds now_ = 0U;
};

class TestSensor final : public firmware::TemperatureSensor {
public:
    float readCelsius() override
    {
        return temperature_;
    }
    void set(float temperature)
    {
        temperature_ = temperature;
    }
private:
    float temperature_ = 20.0F;
};

class TestRelay final : public firmware::Relay {
public:
    void setEnabled(bool enabled) override
    {
        enabled_ = enabled;
    }
    bool enabled() const
    {
        return enabled_;
    }
private:
    bool enabled_ = false;
};

int failures = 0;

void expect(bool condition, const char* name)
{
    if (!condition) {
        std::cerr << "FAIL: " << name << '\n';
        ++failures;
    } else {
        std::cout << "PASS: " << name << '\n';
    }
}

} // namespace

int main()
{
    TestClock clock;
    TestSensor sensor;
    TestRelay relay;
    firmware::Device device(clock, sensor, relay);

    device.initialize();
    device.tick();
    expect(device.state() == firmware::DeviceState::Nominal,
           "normal temperature enters nominal state");
    expect(relay.enabled(), "nominal state enables relay");

    sensor.set(80.0F);
    device.tick();
    expect(device.state() == firmware::DeviceState::SafeMode,
           "limit temperature enters safe mode");
    expect(!relay.enabled(), "safe mode disables relay");

    sensor.set(std::numeric_limits<float>::quiet_NaN());
    device.tick();
    expect(device.state() == firmware::DeviceState::SensorFault,
           "invalid sensor value enters sensor fault");
    expect(!relay.enabled(), "sensor fault disables relay");

    firmware::Telemetry telemetry{};
    std::uint8_t sequence = 0U;
    const bool decoded = firmware::Protocol::decode(
        device.latestTelemetry(), telemetry, sequence);
    expect(decoded, "protocol decodes valid frame");
    expect(sequence == 2U, "protocol increments frame sequence");

    auto corrupted = device.latestTelemetry();
    corrupted[5] ^= 0x80U;
    firmware::Telemetry ignored{};
    std::uint8_t ignoredSequence = 0U;
    expect(!firmware::Protocol::decode(corrupted, ignored, ignoredSequence),
           "protocol rejects corrupt frame");

    return failures == 0 ? 0 : 1;
}
