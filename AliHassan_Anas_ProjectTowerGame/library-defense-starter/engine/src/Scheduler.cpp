// Scheduler.cpp — Milestone 3.
#include "Scheduler.h"

namespace ld {

void Scheduler::schedule(long tick, EventType type, int subjectId) {
    // seq grows by one every time, so two events with the same tick can be
    // told apart: the one scheduled first has the smaller seq and comes out first.
    events_.push(Event{tick, nextSeq_++, type, subjectId});
}

bool Scheduler::hasDue(long now) const {
    // top() is the earliest event (see LaterFirst in Types.h), so if even the
    // earliest one is in the future, nothing is due.
    return !events_.empty() && events_.top().tick <= now;
}

Event Scheduler::popNext() {
    // pop() does not return the value, so we copy top() first.
    Event next = events_.top();
    events_.pop();
    return next;
}

}  // namespace ld
