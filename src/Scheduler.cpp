#include "firmware/Scheduler.hpp"

namespace firmware {

Scheduler::Scheduler(const Clock& clock)
    : clock_(clock)
{}

void Scheduler::addPeriodic(Milliseconds periodMs, Task task)
{
    if (periodMs == 0U) {
        throw std::invalid_argument("Periodic task period must be positive");
    }
    entries_.push_back(Entry{periodMs, clock_.now() + periodMs, std::move(task)});
}

void Scheduler::runOnce()
{
    const Milliseconds now = clock_.now();
    for (Entry& entry : entries_) {
        if (now >= entry.nextRunMs) {
            entry.task();
            entry.nextRunMs = now + entry.periodMs;
        }
    }
}

} // namespace firmware
