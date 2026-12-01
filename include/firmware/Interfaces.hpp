#pragma once

#include <cstdint>

namespace firmware {

using Milliseconds = std::uint32_t;

class Clock {
public:
    virtual ~Clock() = default;
    virtual Milliseconds now() const = 0;
};

class TemperatureSensor {
public:
    virtual ~TemperatureSensor() = default;
    virtual float readCelsius() = 0;
};

class Relay {
public:
    virtual ~Relay() = default;
    virtual void setEnabled(bool enabled) = 0;
};

} // namespace firmware
