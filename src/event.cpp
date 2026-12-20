#include <og/event.hpp>
#include <chrono>
#include <utility>

namespace og {

Event::Event(Type type) : type_(type) {
    timestampMs_ = static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch())
            .count());
}

MouseEvent::MouseEvent(Type type, Point position, MouseButton button)
    : Event(type), position_(position), button_(button) {}

KeyEvent::KeyEvent(Type type, Key key) : Event(type), key_(key) {}

KeyEvent::KeyEvent(Type type, Key key, std::string text)
    : Event(type), key_(key), text_(std::move(text)) {}

ResizeEvent::ResizeEvent(Size oldSize, Size newSize)
    : Event(Event::Type::Resize), oldSize_(oldSize), newSize_(newSize) {}

PaintEvent::PaintEvent(Rect rect) : Event(Event::Type::Paint), rect_(rect) {}

CloseEvent::CloseEvent() : Event(Event::Type::Close) {}

} // namespace og
