#include "firmware/Device.hpp"
#include "firmware/Can.hpp"
#include "firmware/Protocol.hpp"
#include "firmware/Scheduler.hpp"

#include <iostream>

namespace {

class HostClock final : public firmware::Clock {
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

class HostTemperatureSensor final : public firmware::TemperatureSensor {
public:
    float readCelsius() override
    {
        return temperatureCelsius_;
    }

    void setTemperature(float temperature)
    {
        temperatureCelsius_ = temperature;
    }

private:
    float temperatureCelsius_ = 42.5F;
};

class HostRelay final : public firmware::Relay {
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

} // namespace

int main()
{
    HostClock clock;
    HostTemperatureSensor sensor;
    HostRelay relay;
    firmware::Device device(clock, sensor, relay);
    firmware::Scheduler scheduler(clock);
    firmware::CanBus bus;
    firmware::CanNode sensorNode(0x100U, bus);
    firmware::CanNode gatewayNode(0x700U, bus);

    device.initialize();
    scheduler.addPeriodic(100U, [&device]() {
        device.tick();
    });

    clock.advance(100U);
    scheduler.runOnce();

    firmware::CanFrame frame{};
    frame.id = 0x123U;
    frame.dlc = 8U;
    frame.payload[0] = 42U;
    sensorNode.transmit(frame);

    firmware::CanFrame received{};
    gatewayNode.poll(received);
    std::cout << "can_valid=" << (firmware::validateCanFrame(received) ? "yes" : "no")
              << " can_id=0x" << std::hex << received.id << std::dec << '\n';

    sensor.setTemperature(85.0F);
    clock.advance(100U);
    scheduler.runOnce();

    firmware::Telemetry telemetry{};
    std::uint8_t sequence = 0U;
    if (!firmware::Protocol::decode(device.latestTelemetry(), telemetry, sequence)) {
        std::cerr << "Failed to decode telemetry\n";
        return 1;
    }

    std::cout << "state=" << static_cast<int>(device.state())
              << " temperature=" << telemetry.temperatureCelsius
              << " relay=" << (telemetry.relayEnabled ? "on" : "off")
              << " sequence=" << static_cast<int>(sequence) << '\n';
    return 0;
}
