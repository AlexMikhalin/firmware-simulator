#include "firmware/Can.hpp"

#include <utility>

namespace firmware {

namespace {

std::uint16_t crc16(const std::uint8_t* data, std::size_t size)
{
    std::uint16_t crc = 0xffffU;
    for (std::size_t i = 0U; i < size; ++i) {
        crc ^= data[i];
        for (int bit = 0; bit < 8; ++bit) {
            crc = (crc & 1U) != 0U
                ? static_cast<std::uint16_t>((crc >> 1U) ^ 0xa001U)
                : static_cast<std::uint16_t>(crc >> 1U);
        }
    }
    return crc;
}

} // namespace

void CanBus::attach(std::uint32_t nodeId, Queue* queue)
{
    endpoints_.push_back(Endpoint{nodeId, queue});
}

bool CanBus::transmit(std::uint32_t sourceId, CanFrame frame)
{
    bool delivered = false;
    for (const Endpoint& endpoint : endpoints_) {
        if (endpoint.nodeId == sourceId) {
            continue;
        }
        if (endpoint.queue->push(frame)) {
            ++deliveredFrames_;
            delivered = true;
        } else {
            ++droppedFrames_;
        }
    }
    return delivered;
}

std::size_t CanBus::deliveredFrames() const
{
    return deliveredFrames_;
}

std::size_t CanBus::droppedFrames() const
{
    return droppedFrames_;
}

CanNode::CanNode(std::uint32_t nodeId, CanBus& bus)
    : nodeId_(nodeId)
    , bus_(bus)
{
    bus_.attach(nodeId_, &receiveQueue_);
}

std::uint32_t CanNode::nodeId() const
{
    return nodeId_;
}

bool CanNode::transmit(CanFrame frame)
{
    if (frame.dlc > 8U) {
        return false;
    }
    frame.dlc = 8U;
    const std::uint16_t crc = canCrc16(frame);
    frame.payload[6] = static_cast<std::uint8_t>(crc & 0xffU);
    frame.payload[7] = static_cast<std::uint8_t>(crc >> 8U);
    return bus_.transmit(nodeId_, frame);
}

bool CanNode::poll(CanFrame& frame)
{
    if (!receiveQueue_.pop(frame)) {
        return false;
    }
    ++receivedCount_;
    return true;
}

std::size_t CanNode::receivedCount() const
{
    return receivedCount_;
}

std::size_t CanNode::droppedCount() const
{
    return receiveQueue_.dropped();
}

std::uint16_t canCrc16(const CanFrame& frame)
{
    std::array<std::uint8_t, 12U> bytes{};
    bytes[0] = static_cast<std::uint8_t>(frame.id);
    bytes[1] = static_cast<std::uint8_t>(frame.id >> 8U);
    bytes[2] = static_cast<std::uint8_t>(frame.id >> 16U);
    bytes[3] = static_cast<std::uint8_t>(frame.id >> 24U);
    bytes[4] = frame.dlc;
    for (std::size_t i = 0U; i < 6U; ++i) {
        bytes[5U + i] = frame.payload[i];
    }
    return crc16(bytes.data(), 11U);
}

bool validateCanFrame(const CanFrame& frame)
{
    if (frame.dlc != 8U) {
        return false;
    }
    const std::uint16_t actual =
        static_cast<std::uint16_t>(frame.payload[6])
        | static_cast<std::uint16_t>(frame.payload[7] << 8U);
    return canCrc16(frame) == actual;
}

} // namespace firmware
