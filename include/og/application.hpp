#pragma once
#include <og/event_loop.hpp>
#include <memory>
#include <vector>

namespace og {

class Window;

// Application shell: owns the windows and delegates to the thread-local
// EventLoop. Mirror of QApplication at a much smaller surface area.
class Application {
public:
    Application() = default;
    ~Application();

    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;

    EventLoop& eventLoop() { return EventLoop::current(); }

    void addWindow(std::shared_ptr<Window> window);
    const std::vector<std::shared_ptr<Window>>& windows() const { return windows_; }

    // Run the application. When any native window is attached, drives the
    // platform message pump together with the event loop; otherwise delegates
    // to EventLoop::exec() for headless operation.
    int exec();
    void quit(int code = 0) { eventLoop().exit(code); }

private:
    std::vector<std::shared_ptr<Window>> windows_;
};

} // namespace og
