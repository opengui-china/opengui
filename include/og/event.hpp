#pragma once
#include <og/render/geometry.hpp>
#include <cstdint>
#include <string>

namespace og {

// Base class for all events. Supports two orthogonal flags:
//   * accepted  — whether the event was handled
//   * propagationStopped — whether it should stop bubbling to ancestors
class Event {
public:
    enum class Type {
        None,
        MousePress,
        MouseRelease,
        MouseMove,
        MouseWheel,
        KeyPress,
        KeyRelease,
        Resize,
        Paint,
        Close,
        FocusIn,
        FocusOut,
        Enter,
        Leave,
    };

    explicit Event(Type type);
    virtual ~Event() = default;

    Type type() const { return type_; }

    void accept() { accepted_ = true; }
    void ignore() { accepted_ = false; }
    bool isAccepted() const { return accepted_; }

    void stopPropagation() { propagationStopped_ = true; }
    bool isPropagationStopped() const { return propagationStopped_; }

    // Milliseconds since the steady clock epoch when the event was created.
    std::uint64_t timestampMs() const { return timestampMs_; }

private:
    Type type_;
    bool accepted_ = false;   // false = unhandled, will bubble to ancestors
    bool propagationStopped_ = false;
    std::uint64_t timestampMs_ = 0;
};

enum class MouseButton { None = 0, Left, Right, Middle };

class MouseEvent : public Event {
public:
    MouseEvent(Type type, Point position, MouseButton button = MouseButton::None);

    Point position() const { return position_; }
    MouseButton button() const { return button_; }

private:
    Point position_;
    MouseButton button_;
};

// Platform-neutral key codes for the keys the framework currently handles.
// Implementations map their native key codes onto these.
enum class Key : int {
    None = 0,
    Backspace,
    Tab,
    Enter,
    Escape,
    Home,
    End,
    Left,
    Up,
    Right,
    Down,
    Delete,
};

class KeyEvent : public Event {
public:
    KeyEvent(Type type, Key key);
    // A text-input key event (e.g. produced by a WM_CHAR-style native event):
    // key() is None and text() carries the inserted characters.
    KeyEvent(Type type, Key key, std::string text);

    Key key() const { return key_; }
    const std::string& text() const { return text_; }

private:
    Key key_;
    std::string text_;
};

class ResizeEvent : public Event {
public:
    ResizeEvent(Size oldSize, Size newSize);

    Size oldSize() const { return oldSize_; }
    Size newSize() const { return newSize_; }

private:
    Size oldSize_;
    Size newSize_;
};

class PaintEvent : public Event {
public:
    explicit PaintEvent(Rect rect);

    Rect rect() const { return rect_; }

private:
    Rect rect_;
};

class CloseEvent : public Event {
public:
    CloseEvent();
};

} // namespace og
