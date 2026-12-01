#pragma once

#include "firmware/Interfaces.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace firmware {

struct CanFrame {
    std::uint32_t id = 0U;
    std::uint8_t dlc = 0U;
    std::array<std::uint8_t, 8U> payload{};
};

template <std::size_t Capacity>
class RingBuffer {
public:
    bool push(const CanFrame& frame)
    {
        if (size_ == Capacity) {
            ++dropped_;
            return false;
        }
        buffer_[head_] = frame;
        head_ = (head_ + 1U) % Capacity;
        ++size_;
        return true;
    }

    bool pop(CanFrame& frame)
    {
        if (size_ == 0U) {
            return false;
        }
        frame = buffer_[tail_];
        tail_ = (tail_ + 1U) % Capacity;
        --size_;
        return true;
    }

    std::size_t size() const
    {
        return size_;
    }

    std::size_t dropped() const
    {
        return dropped_;
    }

private:
    std::array<CanFrame, Capacity> buffer_{};
    std::size_t head_ = 0U;
    std::size_t tail_ = 0U;
    std::size_t size_ = 0U;
    std::size_t dropped_ = 0U;
};

class CanBus {
public:
    using Queue = RingBuffer<32U>;

    void attach(std::uint32_t nodeId, Queue* queue);
    bool transmit(std::uint32_t sourceId, CanFrame frame);
    std::size_t deliveredFrames() const;
    std::size_t droppedFrames() const;

private:
    struct Endpoint {
        std::uint32_t nodeId;
        Queue* queue;
    };

    std::vector<Endpoint> endpoints_;
    std::size_t deliveredFrames_ = 0U;
    std::size_t droppedFrames_ = 0U;
};

class CanNode {
public:
    CanNode(std::uint32_t nodeId, CanBus& bus);

    std::uint32_t nodeId() const;
    bool transmit(CanFrame frame);
    bool poll(CanFrame& frame);
    std::size_t receivedCount() const;
    std::size_t droppedCount() const;

private:
    std::uint32_t nodeId_;
    CanBus& bus_;
    CanBus::Queue receiveQueue_;
    std::size_t receivedCount_ = 0U;
};

std::uint16_t canCrc16(const CanFrame& frame);
bool validateCanFrame(const CanFrame& frame);

} // namespace firmware
