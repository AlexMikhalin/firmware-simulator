#pragma once

#include <array>
#include <cstdint>
#include <cstddef>

namespace firmware {

struct Telemetry {
    std::uint32_t timestampMs;
    float temperatureCelsius;
    bool relayEnabled;
};

class Protocol {
public:
    static constexpr std::size_t frameSize = 13;
    using Frame = std::array<std::uint8_t, frameSize>;

    static Frame encode(const Telemetry& telemetry, std::uint8_t sequence);
    static bool decode(const Frame& frame, Telemetry& telemetry, std::uint8_t& sequence);
    static std::uint16_t crc16(const std::uint8_t* data, std::size_t size);
};

} // namespace firmware
