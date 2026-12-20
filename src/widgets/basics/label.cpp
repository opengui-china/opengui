#include <og/widgets/basics/label.hpp>
#include <og/render/painter.hpp>
#include <og/theme/theme.hpp>
#include <og/window.hpp>
#include <utility>

namespace og {

Label::Label(std::string text) : text_(std::move(text)) {
    setStyleClass("label");
}

void Label::setText(std::string text) {
    text_ = std::move(text);
    update();
}

Size Label::preferredSizeHint() const {
    return {static_cast<float>(text_.size()) * 8.0f, 16.0f};
}

void Label::paint(Painter& p) {
    Style style;
    style.textColor = textColor_; // fallback when no theme is attached
    style.fontSize = 12.0f;
    if (auto w = window()) {
        style.merge(w->theme().stylesheet.resolve(*this));
    }

    p.setFontSize(style.fontSize.value());
    p.setFillColor(style.textColor.value());
    p.drawText({0, 0}, text_);
}

} // namespace og
