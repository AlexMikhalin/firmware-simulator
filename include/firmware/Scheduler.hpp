#pragma once

#include "firmware/Interfaces.hpp"

#include <functional>
#include <stdexcept>
#include <utility>
#include <vector>

namespace firmware {

class Scheduler {
public:
    using Task = std::function<void()>;

    struct Entry {
        Milliseconds periodMs;
        Milliseconds nextRunMs;
        Task task;
    };

    explicit Scheduler(const Clock& clock);

    void addPeriodic(Milliseconds periodMs, Task task);
    void runOnce();

private:
    const Clock& clock_;
    std::vector<Entry> entries_;
};

} // namespace firmware
