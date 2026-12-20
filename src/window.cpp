#include <og/window.hpp>
#include <og/event_loop.hpp>
#include <og/render/backends/software_painter.hpp>
#include <og/render/painter.hpp>

namespace og {
namespace {

// Recursively find the deepest widget whose bounds contain `windowPos`.
std::shared_ptr<Widget> hitTestRecursive(Widget& root, Point windowPos) {
    // Children are painted last-on-top, so search in reverse order.
    const auto& children = root.children();
    for (auto it = children.rbegin(); it != children.rend(); ++it) {
        auto child = std::dynamic_pointer_cast<Widget>(*it);
        if (!child || !child->isVisible() || !child->isEnabled()) continue;
        const Point origin = child->mapToWindow({0, 0});
        const Point local = windowPos - origin;
        if (Rect{{0, 0}, child->size()}.contains(local)) {
            if (auto deeper = hitTestRecursive(*child, windowPos)) return deeper;
            return child;
        }
    }
    return nullptr;
}

} // namespace

Window::Window() : Window(std::string{}) {}

Window::Window(std::string title) : title_(std::move(title)) {
    setObjectName("window");
    setSize({640, 480});
    theme_ = Theme::light();
}

Window::~Window() = default;

void Window::setTitle(std::string t) {
    title_ = std::move(t);
    if (native_) native_->setTitle(title_);
}

void Window::setTheme(Theme t) {
    theme_ = std::move(t);
    requestUpdate();
}

void Window::show() {
    shown_ = true;
    render();
}

void Window::showNative() {
    if (native_) {
        shown_ = true;
        native_->show();
        return;
    }
    native_ = platform::NativeWindow::create();
    if (!native_) {
        show(); // no native backend: degrade to headless
        return;
    }
    native_->setDelegate(this);
    native_->create(title_, size());
    shown_ = true;
    native_->show();
}

void Window::close() {
    shown_ = false;
    if (native_) native_->destroy();
    closed.emit();
}

void Window::onPaint() {
    render();
}

void Window::onResize(Size s) {
    setSize(s);
    render();
}

void Window::onClose() {
    close();
}

void Window::onMouse(MouseEvent e) {
    dispatchMouseEvent(e);
}

void Window::onKey(KeyEvent e) {
    if (auto f = focusedWidget_.lock()) {
        f->event(e); // deliver to the focused widget
    } else {
        sendEvent(*this, e);
    }
}

const Image& Window::frame() const {
    return *backbuffer_;
}

void Window::ensureBackbuffer() {
    const Size s = size();
    const int w = std::max(1, static_cast<int>(s.width));
    const int h = std::max(1, static_cast<int>(s.height));
    if (!backbuffer_ || backbuffer_->width() != w || backbuffer_->height() != h) {
        backbuffer_ = std::make_shared<Image>(w, h);
        painter_ = std::make_unique<SoftwarePainter>(*backbuffer_);
    }
}

void Window::render() {
    ensureBackbuffer();
    backbuffer_->fill(theme_.background);
    painter_->save();
    paintTree(*painter_);
    painter_->restore();

    if (native_) native_->present(frame());
}

void Window::requestUpdate() {
    if (updatePending_.exchange(true)) return;
    std::weak_ptr<Window> weak = std::static_pointer_cast<Window>(shared_from_this());
    EventLoop::current().post([weak] {
        if (auto w = weak.lock()) {
            w->updatePending_.store(false);
            if (w->shown_) w->render();
        }
    });
}

bool Window::sendEvent(Widget& target, Event& e) {
    Widget* w = &target;
    while (w != nullptr) {
        w->event(e);
        if (e.isPropagationStopped()) break;
        if (e.isAccepted()) break; // handled, stop bubbling
        auto parentObj = w->parent().lock();
        w = parentObj ? dynamic_cast<Widget*>(parentObj.get()) : nullptr;
    }
    return e.isAccepted();
}

void Window::setPopup(std::shared_ptr<Widget> popup) {
    closePopup();
    popup_ = std::move(popup);
    if (!popup_) return;
    // Attach to the window tree so window() resolution and painting work; being
    // the last child keeps the popup on top (paint order + reverse hit-test).
    addChild(popup_);
    if (popup_->isFocusable()) {
        focusWidget(popup_);
    }
    requestUpdate();
}

void Window::closePopup() {
    if (!popup_) return;
    auto popup = popup_;
    if (auto f = focusedWidget_.lock(); f && f.get() == popup.get()) {
        focusWidget(nullptr);
    }
    popup_.reset();
    removeChild(popup);
    requestUpdate();
}

bool Window::dispatchMouseEvent(MouseEvent& e) {
    if (popup_) {
        const bool inside = popup_->geometry().contains(e.position());
        if (!inside) {
            // A press outside the popup closes it and consumes the click.
            if (e.type() == Event::Type::MousePress) {
                closePopup();
                return true;
            }
            return false;
        }
        auto target = hitTestRecursive(*popup_, e.position());
        if (!target) target = popup_;
        if (e.type() == Event::Type::MousePress && e.button() == MouseButton::Left) {
            focusWidget(target.get() == popup_.get() ? popup_ : target);
        }
        return sendEvent(*target, e);
    }

    if (e.type() == Event::Type::MouseMove) {
        updateHover(e.position());
    }
    auto target = hitTest(e.position());
    if (!target) return false;
    if (e.type() == Event::Type::MousePress && e.button() == MouseButton::Left) {
        focusWidget(target.get() == this ? nullptr : target);
    }
    return sendEvent(*target, e);
}

void Window::focusWidget(const std::shared_ptr<Widget>& w) {
    auto old = focusedWidget_.lock();
    if (old.get() == w.get()) return;
    if (old) old->setFocus(false);
    if (w && w->isFocusable()) {
        w->setFocus(true);
        focusedWidget_ = w;
    } else {
        focusedWidget_.reset();
    }
}

void Window::updateHover(Point windowPos) {
    auto hit = hitTest(windowPos);
    std::shared_ptr<Widget> target;
    if (hit && hit.get() != this) target = hit; // the window itself is not a hover target

    auto old = hoveredWidget_.lock();
    if (old.get() == target.get()) return;
    if (old) old->setHovered(false);
    if (target) target->setHovered(true);
    hoveredWidget_ = target;
}

std::shared_ptr<Widget> Window::hitTest(Point windowPos) {
    if (auto hit = hitTestRecursive(*this, windowPos)) return hit;
    if (Rect{{0, 0}, size()}.contains(windowPos)) {
        return std::static_pointer_cast<Widget>(shared_from_this());
    }
    return nullptr;
}

Size Window::preferredSizeHint() const {
    return size();
}

} // namespace og
