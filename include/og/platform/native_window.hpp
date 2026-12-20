#pragma once
#include <og/event.hpp>
#include <og/render/geometry.hpp>
#include <og/render/image.hpp>
#include <memory>
#include <string>

namespace og::platform {

// OS window abstraction. Implementations live under src/platform/<os>/ so that
// this header stays free of platform macros (project rule: headers must not
// contain #ifdef _WIN32 / __APPLE__).
//
// A NativeWindow owns the OS window handle, translates native input into og
// events, and presents a rendered Image to the screen. It never owns og widgets;
// the top-level og::Window drives it through the Delegate callbacks.
class NativeWindow {
public:
    // Receives platform events that have already been translated into og types.
    class Delegate {
    public:
        virtual ~Delegate() = default;
        virtual void onPaint() = 0;              // repaint requested
        virtual void onResize(Size size) = 0;    // client area changed
        virtual void onClose() = 0;              // user asked to close
        virtual void onMouse(MouseEvent e) = 0;  // press / move / release
        virtual void onKey(KeyEvent e) = 0;      // key press / release
    };

    virtual ~NativeWindow() = default;

    virtual void create(const std::string& title, Size size) = 0;
    virtual void show() = 0;
    virtual void hide() = 0;
    virtual void destroy() = 0;
    virtual void setTitle(const std::string& title) = 0;

    // Blit a rendered frame to the screen.
    virtual void present(const Image& frame) = 0;

    void setDelegate(Delegate* d) { delegate_ = d; }

    // Factory: returns a platform implementation, or nullptr when unsupported.
    static std::unique_ptr<NativeWindow> create();

    // True when native windows are available on this platform.
    static bool supported();

    // Process all pending native events for the calling thread (non-blocking).
    static void pumpAll();

protected:
    Delegate* delegate_ = nullptr;
};

} // namespace og::platform
