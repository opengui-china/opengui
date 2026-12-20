#pragma once
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <functional>
#include <mutex>
#include <vector>

namespace og {

// A thread-local event loop. All operations are thread-safe, so work can be
// posted from any thread and will run on the thread that calls exec().
//
// Per project rule 3, the loop is provided through a thread_local instance
// (see EventLoop::current()); there is no process-global mutable state.
class EventLoop {
public:
    using Clock = std::chrono::steady_clock;
    using TimePoint = Clock::time_point;
    using Duration = Clock::duration;
    using TimerId = std::uint64_t;

    EventLoop() = default;
    ~EventLoop();

    EventLoop(const EventLoop&) = delete;
    EventLoop& operator=(const EventLoop&) = delete;

    // The loop for the calling thread (created on first use).
    static EventLoop& current();

    // Schedule a callable to run on this loop (safe from any thread).
    void post(std::function<void()> fn);

    // Schedule a callable to run after `delay`.
    void postDelayed(std::function<void()> fn, Duration delay);

    // Register a timer. Returns a TimerId usable with removeTimer().
    TimerId addTimer(Duration interval, std::function<void()> callback, bool repeat = true);
    void removeTimer(TimerId id);

    // Run the loop until exit() is called. Returns the exit code.
    int exec();

    // Process at most one batch of pending work, optionally waiting up to
    // `maxWait` for work to arrive. Returns immediately when there is nothing
    // to do and maxWait is zero. Used by the native-window integration to pump
    // this loop without blocking on exec().
    void processEvents(Duration maxWait = Duration::zero());

    void exit(int code = 0);
    void quit() { exit(0); }

    // Interrupt a blocked exec() from another thread.
    void wakeUp();

    bool isRunning() const { return running_; }
    int exitCode() const { return exitCode_; }
    bool exitRequested() const;

private:
    struct TimerEntry {
        TimerId id;
        Duration interval;
        TimePoint next;
        std::function<void()> callback;
        bool repeat;
    };

    // Whether there is queued work or a timer due right now (mutex held).
    bool hasWorkLocked() const;
    // Move queued callbacks and due timers into a batch (mutex held).
    std::vector<std::function<void()>> drainLocked();
    // Earliest timer deadline, or TimePoint::max() when no timers exist.
    TimePoint nextDeadlineLocked() const;

    mutable std::mutex mutex_;
    std::condition_variable cv_;
    std::vector<std::function<void()>> queue_;
    std::vector<TimerEntry> timers_;
    TimerId nextTimerId_ = 1;
    std::uint64_t version_ = 0;
    bool exitRequested_ = false;
    int exitCode_ = 0;
    bool running_ = false;
};

} // namespace og
