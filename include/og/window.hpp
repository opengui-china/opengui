#pragma once
#include <og/platform/native_window.hpp>
#include <og/render/image.hpp>
#include <og/signal.hpp>
#include <og/theme/theme.hpp>
#include <og/widget.hpp>
#include <atomic>
#include <memory>
#include <string>

namespace og {

class Painter;

// A top-level window. In headless mode it owns a software backbuffer and
// dispatches injected events (used by tests and headless examples). When a
// native backend is available it can additionally drive a real OS window via
// showNative(), translating native input into the same event dispatch path.
class Window : public Widget, public platform::NativeWindow::Delegate {
public:
    Window();
    explicit Window(std::string title);
    ~Window() override;

    const std::string& title() const { return title_; }
    void setTitle(std::string t);

    // Headless mode: render into the backbuffer. Does not open an OS window.
    virtual void show();

    // Native mode: create and show a real OS window (falls back to headless
    // show() when the platform has no native backend).
    virtual void showNative();

    // True once a native window object has been created.
    bool isNative() const { return native_ != nullptr; }
    // True while a native window exists and is shown.
    bool isNativeShown() const { return native_ != nullptr && shown_; }

    void close();

    // Last rendered frame (for headless operation / screenshots).
    const Image& frame() const;

    // Synchronously render the widget tree into the backbuffer.
    void render();

    // Schedule an asynchronous repaint via the event loop.
    void requestUpdate();

    // Inject an event and bubble it from `target` up to its ancestors.
    bool sendEvent(Widget& target, Event& e);

    // Hit-test `e.position()` and deliver it to the deepest widget.
    bool dispatchMouseEvent(MouseEvent& e);

    std::shared_ptr<Widget> hitTest(Point windowPos);

    // Popup overlay (e.g. an open menu). It is painted above every child widget
    // and closed when the user clicks outside it or calls closePopup(). Only one
    // popup is active at a time.
    void setPopup(std::shared_ptr<Widget> popup);
    std::shared_ptr<Widget> popup() const { return popup_; }
    void closePopup();

    Signal<> closed;

    Size preferredSizeHint() const override;

    const char* typeName() const override { return "Window"; }

    // The window's theme (attached to the window tree, per project rule 3).
    Theme& theme() { return theme_; }
    const Theme& theme() const { return theme_; }
    void setTheme(Theme t);

    // platform::NativeWindow::Delegate
    void onPaint() override;
    void onResize(Size size) override;
    void onClose() override;
    void onMouse(MouseEvent e) override;
    void onKey(KeyEvent e) override;

private:
    void ensureBackbuffer();
    void updateHover(Point windowPos);
    void focusWidget(const std::shared_ptr<Widget>& w);

    std::string title_;
    std::shared_ptr<Image> backbuffer_;
    std::unique_ptr<Painter> painter_;
    std::unique_ptr<platform::NativeWindow> native_;
    Theme theme_;
    std::weak_ptr<Widget> hoveredWidget_;
    std::weak_ptr<Widget> focusedWidget_;
    std::shared_ptr<Widget> popup_;
    bool shown_ = false;
    std::atomic_bool updatePending_{false};
};

} // namespace og
