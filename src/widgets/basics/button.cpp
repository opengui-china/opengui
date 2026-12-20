#include <og/widgets/basics/button.hpp>
#include <og/render/painter.hpp>
#include <og/theme/theme.hpp>
#include <og/window.hpp>
#include <utility>

namespace og {

Button::Button(std::string text) : text_(std::move(text)) {
    setStyleClass("button");
}

void Button::setText(std::string text) {
    text_ = std::move(text);
    update();
}

WidgetStates Button::state() const {
    WidgetStates s = Widget::state();
    if (pressed_) s |= WidgetStatePressed;
    return s;
}

Size Button::preferredSizeHint() const {
    return {static_cast<float>(text_.size()) * 8.0f + 24.0f, 28.0f};
}

void Button::onMousePress(MouseEvent& e) {
    if (!isEnabled() || e.button() != MouseButton::Left) return;
    pressed_ = true;
    pressedInside_ = true;
    e.accept();
    update();
}

void Button::onMouseRelease(MouseEvent& e) {
    if (e.button() != MouseButton::Left) return;
    const bool wasPressed = pressed_;
    pressed_ = false;
    update();
    if (wasPressed && pressedInside_) {
        clicked.emit();
    }
    pressedInside_ = false;
    e.accept();
}

void Button::paint(Painter& p) {
    const Rect r{{0, 0}, size()};

    Style style;
    style.backgroundColor = Color{0xE0, 0xE0, 0xE0};
    style.textColor = Color::black();
    style.borderColor = Color{0x70, 0x70, 0x70};
    style.borderWidth = 1.0f;
    style.fontSize = 12.0f;
    if (auto w = window()) {
        style.merge(w->theme().stylesheet.resolve(*this));
    }

    // Background.
    p.setFillColor(style.backgroundColor.value());
    p.fillRect(r);

    // Border.
    p.setStrokeColor(style.borderColor.value());
    p.setStrokeWidth(style.borderWidth.value());
    p.drawRect(r);

    // Centered label.
    p.setFontSize(style.fontSize.value());
    p.setFillColor(style.textColor.value());
    const float tw = p.textWidth(text_);
    const float th = p.textHeight();
    const float x = r.x + (r.width - tw) / 2.0f;
    const float y = r.y + (r.height - th) / 2.0f;
    p.drawText({x, y}, text_);
}

} // namespace og
