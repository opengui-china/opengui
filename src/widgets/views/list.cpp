#include <og/widgets/views/list.hpp>
#include <og/render/painter.hpp>
#include <og/style/stylesheet.hpp>
#include <og/theme/theme.hpp>
#include <og/window.hpp>
#include <algorithm>
#include <utility>

namespace og {
namespace {

constexpr Color kSelection{0x3B, 0x82, 0xF6};

} // namespace

ListView::ListView() {
    setStyleClass("listview");
    setFocusable(true);
}

void ListView::addItem(std::string text) {
    items_.push_back(std::move(text));
    update();
}

void ListView::removeItem(std::size_t index) {
    if (index >= items_.size()) return;
    items_.erase(items_.begin() + static_cast<std::ptrdiff_t>(index));
    if (current_ >= static_cast<int>(items_.size())) {
        current_ = items_.empty() ? -1 : static_cast<int>(items_.size()) - 1;
    } else if (static_cast<int>(index) < current_) {
        --current_;
    }
    ensureVisible(current_);
    update();
}

void ListView::clear() {
    items_.clear();
    current_ = -1;
    scroll_ = 0;
    update();
}

std::string ListView::itemAt(std::size_t index) const {
    return index < items_.size() ? items_[index] : std::string{};
}

void ListView::setCurrent(int index) {
    setCurrentInternal(index, /*emit=*/true);
}

void ListView::setCurrentInternal(int index, bool emit) {
    if (index >= static_cast<int>(items_.size())) index = -1;
    if (index < -1) index = -1;
    if (current_ == index) return;
    current_ = index;
    ensureVisible(current_);
    update();
    if (emit) selectionChanged.emit();
}

std::string ListView::currentText() const {
    return current_ >= 0 ? itemAt(static_cast<std::size_t>(current_)) : std::string{};
}

Size ListView::preferredSizeHint() const {
    std::size_t longest = 0;
    for (const auto& s : items_) longest = std::max(longest, s.size());
    const float w = static_cast<float>(longest) * 8.0f + kPadding * 2.0f + 16.0f;
    const float h = static_cast<float>(std::max<std::size_t>(1, items_.size())) * kRowHeight + kPadding * 2.0f;
    return {std::max(120.0f, w), std::max(40.0f, h)};
}

int ListView::rowAt(float y) const {
    const float inner = y - kPadding;
    if (inner < 0.0f) return -1;
    const int row = static_cast<int>(inner / kRowHeight);
    if (row < 0) return -1;
    const int index = scroll_ + row;
    return index < static_cast<int>(items_.size()) ? index : -1;
}

void ListView::ensureVisible(int index) {
    if (index < 0) {
        scroll_ = 0;
        return;
    }
    const float innerH = std::max(0.0f, size().height - 2.0f * kPadding);
    const int visible = std::max(1, static_cast<int>(innerH / kRowHeight));
    if (index < scroll_) scroll_ = index;
    else if (index >= scroll_ + visible) scroll_ = index - visible + 1;
}

void ListView::onMousePress(MouseEvent& e) {
    if (!isEnabled() || e.button() != MouseButton::Left) return;
    const int row = rowAt(e.position().y);
    if (row >= 0) {
        setCurrentInternal(row, true);
    }
    e.accept();
}

void ListView::onKeyPress(KeyEvent& e) {
    const int n = static_cast<int>(items_.size());
    if (n == 0) return;
    switch (e.key()) {
        case Key::Up:
            setCurrentInternal(current_ < 0 ? n - 1 : std::max(0, current_ - 1), true);
            e.accept();
            break;
        case Key::Down:
            setCurrentInternal(current_ < 0 ? 0 : std::min(n - 1, current_ + 1), true);
            e.accept();
            break;
        case Key::Home:
            setCurrentInternal(0, true);
            e.accept();
            break;
        case Key::End:
            setCurrentInternal(n - 1, true);
            e.accept();
            break;
        case Key::Enter:
            if (current_ >= 0) itemActivated.emit();
            e.accept();
            break;
        default:
            break;
    }
}

void ListView::paint(Painter& p) {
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
    const float innerW = std::max(0.0f, r.width - 2.0f * kPadding);
    const float innerH = std::max(0.0f, r.height - 2.0f * kPadding);
    p.setClip({r.x + kPadding, r.y + kPadding, innerW, innerH});

    const int visible = static_cast<int>(innerH / kRowHeight);
    const float th = p.textHeight();
    for (int i = 0; i < visible && scroll_ + i < static_cast<int>(items_.size()); ++i) {
        const int index = scroll_ + i;
        const float y = r.y + kPadding + static_cast<float>(i) * kRowHeight;
        const Rect rowRect{r.x + kPadding, y, innerW, kRowHeight};

        if (index == current_) {
            p.setFillColor(kSelection);
            p.fillRect(rowRect);
            p.setFillColor(Color::white());
        } else {
            p.setFillColor(style.textColor.value());
        }
        p.drawText({rowRect.x + kPadding, y + (kRowHeight - th) / 2.0f}, items_[index]);
    }
    p.clearClip();
}

} // namespace og
