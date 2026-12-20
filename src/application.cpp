#include <og/application.hpp>
#include <og/platform/native_window.hpp>
#include <og/window.hpp>
#include <chrono>
#include <utility>

namespace og {

Application::~Application() = default;

void Application::addWindow(std::shared_ptr<Window> window) {
    windows_.push_back(std::move(window));
}

int Application::exec() {
    bool anyNative = false;
    for (const auto& w : windows_) {
        if (w->isNative()) {
            anyNative = true;
            break;
        }
    }
    if (!anyNative) {
        return eventLoop().exec();
    }

    // Native loop: pump OS messages and the event loop together, quitting when
    // the last native window is closed or quit() is called.
    while (!eventLoop().exitRequested()) {
        platform::NativeWindow::pumpAll();
        eventLoop().processEvents(std::chrono::milliseconds(1));

        bool anyShown = false;
        for (const auto& w : windows_) {
            if (w->isNativeShown()) {
                anyShown = true;
                break;
            }
        }
        if (!anyShown) break;
    }
    return eventLoop().exitCode();
}

} // namespace og
