#include <og/event_loop.hpp>
#include <algorithm>
#include <iterator>
#include <limits>
#include <stdexcept>

namespace og {
namespace {

// Per-thread loop instance (project rule 3: EventLoop via thread_local).
thread_local EventLoop t_current;

} // namespace

EventLoop::~EventLoop() {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        exitRequested_ = true;
        ++version_;
    }
    cv_.notify_all();
}

EventLoop& EventLoop::current() {
    return t_current;
}

void EventLoop::post(std::function<void()> fn) {
    if (!fn) return;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        queue_.push_back(std::move(fn));
        ++version_;
    }
    cv_.notify_all();
}

void EventLoop::postDelayed(std::function<void()> fn, Duration delay) {
    if (!fn) return;
    if (delay <= Duration::zero()) {
        post(std::move(fn));
        return;
    }
    addTimer(delay, std::move(fn), /*repeat=*/false);
}

EventLoop::TimerId EventLoop::addTimer(Duration interval, std::function<void()> callback, bool repeat) {
    if (!callback) return 0;
    std::lock_guard<std::mutex> lock(mutex_);
    const TimerId id = nextTimerId_++;
    timers_.push_back(TimerEntry{id, interval, Clock::now() + interval, std::move(callback), repeat});
    ++version_;
    cv_.notify_all();
    return id;
}

void EventLoop::removeTimer(TimerId id) {
    std::lock_guard<std::mutex> lock(mutex_);
    timers_.erase(std::remove_if(timers_.begin(), timers_.end(),
        [id](const TimerEntry& t) { return t.id == id; }),
        timers_.end());
    ++version_;
    cv_.notify_all();
}

int EventLoop::exec() {
    std::unique_lock<std::mutex> lock(mutex_);
    if (running_) {
        throw std::logic_error("EventLoop::exec() called while already running");
    }
    running_ = true;

    while (!exitRequested_) {
        if (hasWorkLocked()) {
            auto batch = drainLocked();
            lock.unlock();
            for (auto& fn : batch) fn();
            lock.lock();
            continue;
        }

        // No pending work. Wait until a timer is due or anything changes.
        const TimePoint deadline = nextDeadlineLocked();
        const std::uint64_t observed = version_;
        if (deadline == TimePoint::max()) {
            cv_.wait(lock, [&] { return version_ != observed || exitRequested_; });
        } else {
            cv_.wait_until(lock, deadline, [&] { return version_ != observed || exitRequested_; });
        }
    }

    running_ = false;
    exitRequested_ = false;
    return exitCode_;
}

void EventLoop::processEvents(Duration maxWait) {
    std::unique_lock<std::mutex> lock(mutex_);

    if (!hasWorkLocked() && !exitRequested_ && maxWait > Duration::zero()) {
        TimePoint deadline = Clock::now() + maxWait;
        const TimePoint timerDeadline = nextDeadlineLocked();
        if (timerDeadline < deadline) deadline = timerDeadline;
        const std::uint64_t observed = version_;
        cv_.wait_until(lock, deadline,
            [&] { return version_ != observed || exitRequested_ || hasWorkLocked(); });
    }

    if (exitRequested_) return;
    auto batch = drainLocked();
    if (batch.empty()) return;
    lock.unlock();
    for (auto& fn : batch) fn();
}

bool EventLoop::hasWorkLocked() const {
    if (!queue_.empty()) return true;
    const TimePoint now = Clock::now();
    for (const auto& t : timers_) {
        if (t.next <= now) return true;
    }
    return false;
}

std::vector<std::function<void()>> EventLoop::drainLocked() {
    std::vector<std::function<void()>> batch;
    const TimePoint now = Clock::now();

    for (auto& t : timers_) {
        if (t.next <= now) {
            batch.push_back(t.callback); // copy: repeating timers fire again
            t.next = t.repeat ? now + t.interval : TimePoint::max();
        }
    }
    timers_.erase(std::remove_if(timers_.begin(), timers_.end(),
        [](const TimerEntry& t) { return t.next == TimePoint::max(); }),
        timers_.end());

    if (!queue_.empty()) {
        batch.insert(batch.end(),
            std::make_move_iterator(queue_.begin()),
            std::make_move_iterator(queue_.end()));
        queue_.clear();
    }
    return batch;
}

EventLoop::TimePoint EventLoop::nextDeadlineLocked() const {
    TimePoint deadline = TimePoint::max();
    for (const auto& t : timers_) {
        if (t.next < deadline) deadline = t.next;
    }
    return deadline;
}

bool EventLoop::exitRequested() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return exitRequested_;
}

void EventLoop::exit(int code) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        exitCode_ = code;
        exitRequested_ = true;
        ++version_;
    }
    cv_.notify_all();
}

void EventLoop::wakeUp() {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        ++version_;
    }
    cv_.notify_all();
}

} // namespace og
