#include <og/widgets/inputs/line_edit.hpp>
#include <og/render/painter.hpp>
#include <og/style/stylesheet.hpp>
#include <og/theme/theme.hpp>
#include <og/window.hpp>
#include <algorithm>
#include <string_view>
#include <utility>

namespace og {

LineEdit::LineEdit(std::string text) : text_(std::move(text)), cursor_(text_.size()) {
    setStyleClass("lineedit");
    setFocusable(true);
}

void LineEdit::setText(std::string text) {
    if (text_ == text) return;
    text_ = std::move(text);
    setCursor(text_.size());
    textChanged.emit();
    update();
}

Size LineEdit::preferredSizeHint() const {
    return {static_cast<float>(text_.size()) * 8.0f + 16.0f, 28.0f};
}

void LineEdit::onMousePress(MouseEvent& e) {
    if (!isEnabled()) return;
    e.accept(); // the Window assigns focus on press; this consumes the event
}

void LineEdit::onKeyPress(KeyEvent& e) {
    if (e.key() == Key::Enter) {
        editingFinished.emit();
        e.accept();
        return;
    }
    if (!e.text().empty()) {
        insertText(e.text());
        e.accept();
        return;
    }
    switch (e.key()) {
        case Key::Backspace:
            backspace();
            e.accept();
            break;
        case Key::Delete:
            deleteChar();
            e.accept();
            break;
        case Key::Left:
            moveCursor(-1);
            e.accept();
            break;
        case Key::Right:
            moveCursor(1);
            e.accept();
            break;
        case Key::Home:
            setCursor(0);
            e.accept();
            break;
        case Key::End:
            setCursor(text_.size());
            e.accept();
            break;
        default:
            break;
    }
}

void LineEdit::paint(Painter& p) {
    const Rect r{{0, 0}, size()};

    Style style;
    style.backgroundColor = Color::white();
    style.textColor = Color::black();
    style.borderColor = Color{0x90, 0x90, 0x90};
    style.borderWidth = 1.0f;
    style.fontSize = 12.0f;
    if (auto w = window()) {
        style.merge(w->theme().stylesheet.resolve(*this));
    }

    p.setFillColor(style.backgroundColor.value());
    p.fillRect(r);
    p.setStrokeColor(style.borderColor.value());
    p.setStrokeWidth(style.borderWidth.value());
    p.drawRect(r);

    p.setFontSize(style.fontSize.value());
    p.setFillColor(style.textColor.value());

    const float pad = 4.0f;
    const float innerW = std::max(0.0f, r.width - 2.0f * pad);
    const float innerH = std::max(0.0f, r.height - 2.0f * pad);
    p.setClip({r.x + pad, r.y + pad, innerW, innerH});
    const float th = p.textHeight();
    const float ty = r.y + (r.height - th) / 2.0f;
    p.drawText({r.x + pad, ty}, text_);

    if (hasFocus()) {
        const float cx = r.x + pad +
            p.textWidth(std::string_view(text_).substr(0, cursor_));
        p.setStrokeColor(style.textColor.value());
        p.drawLine({cx, ty}, {cx, ty + th});
    }
    p.clearClip();
}

void LineEdit::insertText(std::string_view s) {
    if (s.empty()) return;
    text_.insert(cursor_, s);
    cursor_ += s.size();
    textChanged.emit();
    update();
}

void LineEdit::backspace() {
    if (cursor_ == 0) return;
    text_.erase(cursor_ - 1, 1);
    --cursor_;
    textChanged.emit();
    update();
}

void LineEdit::deleteChar() {
    if (cursor_ >= text_.size()) return;
    text_.erase(cursor_, 1);
    textChanged.emit();
    update();
}

void LineEdit::moveCursor(int delta) {
    if (delta < 0) {
        const auto steps = static_cast<std::size_t>(-delta);
        setCursor(cursor_ > steps ? cursor_ - steps : 0);
    } else {
        setCursor(cursor_ + static_cast<std::size_t>(delta));
    }
}

void LineEdit::setCursor(std::size_t pos) {
    pos = std::min(pos, text_.size());
    if (cursor_ == pos) return;
    cursor_ = pos;
    update();
}

} // namespace og
