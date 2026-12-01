#include "firmware/Protocol.hpp"

#include <cstring>

namespace firmware {

std::uint16_t Protocol::crc16(const std::uint8_t* data, std::size_t size)
{
    std::uint16_t crc = 0xffffU;

    for (std::size_t i = 0; i < size; ++i) {
        crc ^= data[i];
        for (int bit = 0; bit < 8; ++bit) {
            crc = (crc & 1U) != 0U
                ? static_cast<std::uint16_t>((crc >> 1U) ^ 0xa001U)
                : static_cast<std::uint16_t>(crc >> 1U);
        }
    }

    return crc;
}

Protocol::Frame Protocol::encode(const Telemetry& telemetry, std::uint8_t sequence)
{
    Frame frame{};
    frame[0] = 0xaaU;
    frame[1] = 0x55U;
    frame[2] = 0x01U;
    frame[3] = sequence;

    const std::uint32_t timestamp = telemetry.timestampMs;
    for (int i = 0; i < 4; ++i) {
        frame[4 + i] = static_cast<std::uint8_t>(timestamp >> (8 * i));
    }

    std::int16_t temperature = static_cast<std::int16_t>(telemetry.temperatureCelsius * 100.0F);
    frame[8] = static_cast<std::uint8_t>(temperature & 0xffU);
    frame[9] = static_cast<std::uint8_t>((temperature >> 8U) & 0xffU);
    frame[10] = telemetry.relayEnabled ? 1U : 0U;

    const std::uint16_t crc = crc16(frame.data(), 11);
    frame[11] = static_cast<std::uint8_t>(crc & 0xffU);
    frame[12] = static_cast<std::uint8_t>(crc >> 8U);
    return frame;
}

bool Protocol::decode(const Frame& frame, Telemetry& telemetry, std::uint8_t& sequence)
{
    if (frame[0] != 0xaaU || frame[1] != 0x55U || frame[2] != 0x01U) {
        return false;
    }

    const std::uint16_t expected = crc16(frame.data(), 11);
    const std::uint16_t actual =
        static_cast<std::uint16_t>(frame[11])
        | static_cast<std::uint16_t>(frame[12] << 8U);
    if (expected != actual) {
        return false;
    }

    sequence = frame[3];
    telemetry.timestampMs =
        static_cast<std::uint32_t>(frame[4])
        | (static_cast<std::uint32_t>(frame[5]) << 8U)
        | (static_cast<std::uint32_t>(frame[6]) << 16U)
        | (static_cast<std::uint32_t>(frame[7]) << 24U);

    const std::int16_t temperature =
        static_cast<std::int16_t>(
            static_cast<std::uint16_t>(frame[8])
            | static_cast<std::uint16_t>(frame[9] << 8U));
    telemetry.temperatureCelsius = static_cast<float>(temperature) / 100.0F;
    telemetry.relayEnabled = frame[10] != 0U;
    return true;
}

} // namespace firmware
