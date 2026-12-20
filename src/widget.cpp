#include <og/widget.hpp>
#include <og/render/painter.hpp>
#include <og/window.hpp>

namespace og {

Widget::Widget() = default;
Widget::~Widget() = default;

void Widget::setGeometry(const Rect& r) {
    const Size oldSize = geometry_.size();
    geometry_ = r;
    if (oldSize != r.size()) {
        ResizeEvent e(oldSize, r.size());
        event(e);
    }
}

void Widget::setSize(const Size& s) {
    setGeometry({position(), s});
}

void Widget::setPosition(const Point& p) {
    setGeometry({p, size()});
}

void Widget::resize(const Size& s) {
    setSize(s);
}

void Widget::move(const Point& p) {
    setPosition(p);
}

Size Widget::minimumSizeHint() const { return {0, 0}; }
Size Widget::preferredSizeHint() const { return {0, 0}; }
Size Widget::maximumSizeHint() const {
    return {1e9f, 1e9f};
}

WidgetStates Widget::state() const {
    WidgetStates s = WidgetStateNone;
    if (hovered_) s |= WidgetStateHover;
    if (!enabled_) s |= WidgetStateDisabled;
    if (focused_) s |= WidgetStateFocus;
    return s;
}

void Widget::setHovered(bool hovered) {
    if (hovered_ == hovered) return;
    hovered_ = hovered;
    update();
}

void Widget::setFocus(bool focus) {
    if (focused_ == focus) return;
    focused_ = focus;
    update();
}

void Widget::paint(Painter&) {
    // Default: draw nothing (transparent).
}

void Widget::paintTree(Painter& painter) {
    if (!visible_) return;
    paint(painter);
    for (const auto& childObj : children()) {
        auto child = std::dynamic_pointer_cast<Widget>(childObj);
        if (!child || !child->isVisible()) continue;
        painter.save();
        painter.translate(child->position());
        painter.setClip(Rect{{0, 0}, child->size()});
        child->paintTree(painter);
        painter.restore();
    }
}

void Widget::update() {
    if (auto w = window()) w->requestUpdate();
}

bool Widget::event(Event& e) {
    switch (e.type()) {
        case Event::Type::MousePress:
            onMousePress(static_cast<MouseEvent&>(e));
            return e.isAccepted();
        case Event::Type::MouseRelease:
            onMouseRelease(static_cast<MouseEvent&>(e));
            return e.isAccepted();
        case Event::Type::MouseMove:
            onMouseMove(static_cast<MouseEvent&>(e));
            return e.isAccepted();
        case Event::Type::Resize:
            onResize(static_cast<ResizeEvent&>(e));
            return true;
        case Event::Type::KeyPress:
            onKeyPress(static_cast<KeyEvent&>(e));
            return e.isAccepted();
        case Event::Type::KeyRelease:
            onKeyRelease(static_cast<KeyEvent&>(e));
            return e.isAccepted();
        default:
            break;
    }
    return false;
}

std::shared_ptr<Window> Widget::window() const {
    for (auto p = parent().lock(); p; p = p->parent().lock()) {
        if (auto w = std::dynamic_pointer_cast<Window>(p)) return w;
    }
    return nullptr;
}

Point Widget::mapToWindow(Point local) const {
    Point p = local + position();
    if (auto parentWidget = std::dynamic_pointer_cast<Widget>(parent().lock())) {
        return parentWidget->mapToWindow(p);
    }
    return p;
}

void Widget::onMousePress(MouseEvent&) {}
void Widget::onMouseRelease(MouseEvent&) {}
void Widget::onMouseMove(MouseEvent&) {}
void Widget::onResize(ResizeEvent&) {}
void Widget::onKeyPress(KeyEvent&) {}
void Widget::onKeyRelease(KeyEvent&) {}

} // namespace og
