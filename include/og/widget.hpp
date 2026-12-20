#pragma once
#include <og/event.hpp>
#include <og/object.hpp>
#include <og/render/geometry.hpp>
#include <cstdint>
#include <memory>
#include <string>

namespace og {

class Painter;
class Window;

// Widget state bits, used by style pseudo-classes (:hover / :pressed / :disabled / :focus).
enum WidgetState : std::uint8_t {
    WidgetStateNone = 0,
    WidgetStateHover = 1u << 0,
    WidgetStatePressed = 1u << 1,
    WidgetStateDisabled = 1u << 2,
    WidgetStateFocus = 1u << 3,
};
using WidgetStates = std::uint8_t;

// Base UI element. Inherits Object (tree + lifetime), and adds geometry,
// visibility/enabled state, painting, and event dispatch.
class Widget : public Object {
public:
    Widget();
    ~Widget() override;

    // Geometry (relative to the parent widget).
    Rect geometry() const { return geometry_; }
    void setGeometry(const Rect& r);
    Size size() const { return geometry_.size(); }
    void setSize(const Size& s);
    Point position() const { return geometry_.topLeft(); }
    void setPosition(const Point& p);
    void resize(const Size& s);
    void move(const Point& p);

    bool isVisible() const { return visible_; }
    void setVisible(bool v) { visible_ = v; }

    bool isEnabled() const { return enabled_; }
    void setEnabled(bool e) { enabled_ = e; }

    // State bitmask used by style pseudo-classes.
    virtual WidgetStates state() const;

    // Widget type name used by style type selectors (e.g. "Button").
    virtual const char* typeName() const { return "Widget"; }

    bool isHovered() const { return hovered_; }
    void setHovered(bool hovered);

    // Keyboard focus (managed by the owning Window).
    bool isFocusable() const { return focusable_; }
    void setFocusable(bool focusable) { focusable_ = focusable; }
    bool hasFocus() const { return focused_; }
    void setFocus(bool focus);

    // Layout hints (used by the layout engine in P2).
    virtual Size minimumSizeHint() const;
    virtual Size preferredSizeHint() const;
    virtual Size maximumSizeHint() const;

    // Draw this widget in its local coordinate space (origin = top-left).
    virtual void paint(Painter& painter);

    // Paint this widget and all visible descendants (translating + clipping).
    void paintTree(Painter& painter);

    // Request a repaint of the owning window.
    void update();

    // Dispatch an event to this widget. Returns true if it was accepted.
    virtual bool event(Event& e);

    const std::string& styleClass() const { return styleClass_; }
    void setStyleClass(std::string c) { styleClass_ = std::move(c); }

    // The top-level Window that owns this widget, if any.
    std::shared_ptr<Window> window() const;

    // Map a point from this widget's local space to window coordinates.
    Point mapToWindow(Point local) const;

protected:
    virtual void onMousePress(MouseEvent& e);
    virtual void onMouseRelease(MouseEvent& e);
    virtual void onMouseMove(MouseEvent& e);
    virtual void onResize(ResizeEvent& e);
    virtual void onKeyPress(KeyEvent& e);
    virtual void onKeyRelease(KeyEvent& e);

private:
    Rect geometry_{0, 0, 0, 0};
    bool visible_ = true;
    bool enabled_ = true;
    bool hovered_ = false;
    bool focusable_ = false;
    bool focused_ = false;
    std::string styleClass_;
};

} // namespace og
