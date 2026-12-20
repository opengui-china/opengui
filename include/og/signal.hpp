#pragma once
#include <algorithm>
#include <atomic>
#include <functional>
#include <memory>
#include <mutex>
#include <utility>
#include <vector>

namespace og {

// A non-owning handle to a signal-slot connection. Copies share the same
// underlying connection; calling disconnect() on any copy severs the link.
class Connection {
public:
    Connection() = default;
    explicit Connection(std::shared_ptr<std::atomic_bool> flag) : flag_(std::move(flag)) {}

    void disconnect() {
        if (flag_) flag_->store(false, std::memory_order_relaxed);
    }
    bool connected() const {
        return flag_ && flag_->load(std::memory_order_relaxed);
    }
    explicit operator bool() const { return connected(); }
    void reset() { flag_.reset(); }

private:
    std::shared_ptr<std::atomic_bool> flag_;
};

// RAII connection that disconnects on destruction (non-copyable, movable).
class ScopedConnection {
public:
    ScopedConnection() = default;
    ScopedConnection(Connection c) : c_(std::move(c)) {}
    ~ScopedConnection() { c_.disconnect(); }

    ScopedConnection(const ScopedConnection&) = delete;
    ScopedConnection& operator=(const ScopedConnection&) = delete;
    ScopedConnection(ScopedConnection&& o) noexcept : c_(std::move(o.c_)) { o.c_.reset(); }
    ScopedConnection& operator=(ScopedConnection&& o) noexcept {
        if (this != &o) {
            c_.disconnect();
            c_ = std::move(o.c_);
            o.c_.reset();
        }
        return *this;
    }

    void disconnect() { c_.disconnect(); }
    bool connected() const { return c_.connected(); }

private:
    Connection c_;
};

// A type-safe signal/slot mechanism with no code generator.
//
// * emit() snapshots the slot list first, so connections made or broken during
//   an emit do not affect the in-flight emission.
// * member-function connections hold a weak reference to the receiver; a slot
//   whose receiver died is silently skipped (guard filtering).
// * Signal is intentionally non-copyable/non-movable; keep it as a member.
template <typename... Args>
class Signal {
public:
    using Slot = std::function<void(Args...)>;

    Signal() = default;
    Signal(const Signal&) = delete;
    Signal& operator=(const Signal&) = delete;
    Signal(Signal&&) = delete;
    Signal& operator=(Signal&&) = delete;

    // Connect a free function, lambda, or functor.
    Connection connect(Slot slot) {
        return connectImpl(std::move(slot), nullptr);
    }

    // Connect a non-const member function with a weak receiver guard.
    template <typename Receiver, typename Class>
    Connection connect(const std::shared_ptr<Receiver>& receiver, void (Class::*fn)(Args...)) {
        return connectMember(receiver, fn);
    }

    // Connect a const member function with a weak receiver guard.
    template <typename Receiver, typename Class>
    Connection connect(const std::shared_ptr<Receiver>& receiver, void (Class::*fn)(Args...) const) {
        return connectMember(receiver, fn);
    }

    void emit(Args... args) const {
        std::vector<Entry> snapshot;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            snapshot = slots_;
        }
        for (const auto& entry : snapshot) {
            if (!entry.connected->load(std::memory_order_relaxed)) continue;
            if (entry.guard && !entry.guard()) continue;
            entry.slot(std::forward<Args>(args)...);
        }
    }

    void operator()(Args... args) const { emit(std::forward<Args>(args)...); }

    std::size_t slotCount() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return slots_.size();
    }

    void disconnectAll() {
        std::lock_guard<std::mutex> lock(mutex_);
        slots_.clear();
    }

    // Drop disconnected / dead-receiver slots.
    void prune() {
        std::lock_guard<std::mutex> lock(mutex_);
        eraseDeadLocked();
    }

private:
    struct Entry {
        Slot slot;
        std::function<bool()> guard;
        std::shared_ptr<std::atomic_bool> connected;
    };

    Connection connectImpl(Slot slot, std::function<bool()> guard) {
        auto flag = std::make_shared<std::atomic_bool>(true);
        {
            std::lock_guard<std::mutex> lock(mutex_);
            eraseDeadLocked();
            slots_.push_back(Entry{std::move(slot), std::move(guard), flag});
        }
        return Connection(std::move(flag));
    }

    template <typename Receiver, typename Fn>
    Connection connectMember(const std::shared_ptr<Receiver>& receiver, Fn fn) {
        std::weak_ptr<Receiver> weak = receiver;
        std::function<bool()> guard = [weak] { return !weak.expired(); };
        Slot slot = [weak, fn](Args... args) {
            if (auto strong = weak.lock()) {
                (strong.get()->*fn)(std::forward<Args>(args)...);
            }
        };
        return connectImpl(std::move(slot), std::move(guard));
    }

    void eraseDeadLocked() {
        slots_.erase(std::remove_if(slots_.begin(), slots_.end(),
            [](const Entry& e) {
                return !e.connected->load(std::memory_order_relaxed) ||
                       (e.guard && !e.guard());
            }),
            slots_.end());
    }

    mutable std::mutex mutex_;
    std::vector<Entry> slots_;
};

} // namespace og
