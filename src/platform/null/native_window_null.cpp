#include <og/platform/native_window.hpp>

namespace og::platform {

// Fallback for platforms without a native backend yet. The factory returns
// nullptr so callers (og::Window::showNative) can degrade to headless mode.

std::unique_ptr<NativeWindow> NativeWindow::create() {
    return nullptr;
}

bool NativeWindow::supported() {
    return false;
}

void NativeWindow::pumpAll() {
    // No native windows to pump.
}

} // namespace og::platform
