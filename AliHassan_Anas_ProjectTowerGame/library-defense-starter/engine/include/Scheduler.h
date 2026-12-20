// Scheduler.h — Milestone 3: timed events in a priority_queue.
//
// Replaces the per-tower cooldown counters and the spawn counter used in M2.
// A priority_queue cannot erase an event, so events whose subject has gone
// (a pest that was stopped) are skipped when popped: lazy deletion.
#pragma once

#include <cstddef>

#include "Types.h"

namespace ld {

class Scheduler {
public:
    // Pushes an event; gives it the next seq number.
    void schedule(long tick, EventType type, int subjectId);

    // True if the earliest event is due at or before `now`.
    bool hasDue(long now) const;

    // Removes and returns the earliest event (precondition: !empty()).
    Event popNext();

    bool empty() const { return events_.empty(); }
    std::size_t size() const { return events_.size(); }
    void clear() { events_ = EventQueue{}; }

private:
    EventQueue events_;
    long nextSeq_ = 0;
};

}  // namespace ld
