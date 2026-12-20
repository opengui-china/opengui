#include <og/widgets/views/menu.hpp>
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

MenuItem::MenuItem(std::string text) : text_(std::move(text)) {}

Menu::Menu() {
    setStyleClass("menu");
    setFocusable(true);
}

std::shared_ptr<MenuItem> Menu::addItem(std::string text) {
    auto item = std::make_shared<MenuItem>(std::move(text));
    items_.push_back(item);
    update();
    return item;
}

std::shared_ptr<MenuItem> Menu::addSeparator() {
    auto item = std::make_shared<MenuItem>(std::string{});
    item->separator_ = true;
    item->enabled_ = false;
    items_.push_back(item);
    update();
    return item;
}

void Menu::clear() {
    items_.clear();
    current_ = -1;
    hovered_ = -1;
    update();
}

void Menu::setCurrent(int index) {
    if (index < -1 || index >= static_cast<int>(items_.size())) return;
    current_ = index;
    update();
}

std::shared_ptr<MenuItem> Menu::currentItem() const {
    return (current_ >= 0 && current_ < static_cast<int>(items_.size()))
        ? items_[static_cast<std::size_t>(current_)] : nullptr;
}

Size Menu::preferredSizeHint() const {
    std::size_t longest = 0;
    for (const auto& item : items_) longest = std::max(longest, item->text().size());
    const float w = static_cast<float>(longest) * 8.0f + kPadding * 2.0f + 24.0f;
    float h = kPadding * 2.0f;
    for (std::size_t i = 0; i < items_.size(); ++i) h += rowHeight(i);
    return {std::max(96.0f, w), h};
}

float Menu::rowHeight(std::size_t index) const {
    return items_[index]->isSeparator() ? kSeparatorHeight : kItemHeight;
}

int Menu::rowAt(float y) const {
    float top = kPadding;
    for (std::size_t i = 0; i < items_.size(); ++i) {
        const float h = rowHeight(i);
        if (y >= top && y < top + h) return static_cast<int>(i);
        top += h;
    }
    return -1;
}

int Menu::firstEnabled(int from, int delta) const {
    int i = from;
    for (;;) {
        i += delta;
        if (i < 0 || i >= static_cast<int>(items_.size())) return -1;
        if (!items_[static_cast<std::size_t>(i)]->isSeparator()) return i;
    }
}

int Menu::firstEnabledIndex() const {
    for (std::size_t i = 0; i < items_.size(); ++i) {
        if (!items_[i]->isSeparator()) return static_cast<int>(i);
    }
    return -1;
}

int Menu::lastEnabledIndex() const {
    for (int i = static_cast<int>(items_.size()) - 1; i >= 0; --i) {
        if (!items_[static_cast<std::size_t>(i)]->isSeparator()) return i;
    }
    return -1;
}

void Menu::triggerCurrent() {
    auto item = currentItem();
    if (!item || !item->isEnabled() || item->isSeparator()) return;
    item->triggered.emit();
    closeIfPopup();
}

void Menu::closeIfPopup() {
    if (auto w = window()) {
        if (w->popup().get() == this) {
            aboutToClose.emit();
            w->closePopup();
        }
    }
}

void Menu::onMousePress(MouseEvent& e) {
    if (!isEnabled() || e.button() != MouseButton::Left) return;
    const int row = rowAt(e.position().y);
    if (row >= 0) {
        auto item = items_[static_cast<std::size_t>(row)];
        if (!item->isSeparator() && item->isEnabled()) {
            current_ = row;
            update();
            triggerCurrent();
        }
    }
    e.accept();
}

void Menu::onMouseMove(MouseEvent& e) {
    const int row = rowAt(e.position().y);
    if (row != hovered_) {
        hovered_ = row;
        update();
    }
}

void Menu::onKeyPress(KeyEvent& e) {
    switch (e.key()) {
        case Key::Up:
            current_ = current_ < 0 ? lastEnabledIndex() : firstEnabled(current_, -1);
            if (current_ < 0) current_ = lastEnabledIndex();
            update();
            e.accept();
            break;
        case Key::Down:
            current_ = current_ < 0 ? firstEnabledIndex() : firstEnabled(current_, 1);
            if (current_ < 0) current_ = firstEnabledIndex();
            update();
            e.accept();
            break;
        case Key::Home:
            current_ = firstEnabledIndex();
            update();
            e.accept();
            break;
        case Key::End:
            current_ = lastEnabledIndex();
            update();
            e.accept();
            break;
        case Key::Enter:
            triggerCurrent();
            e.accept();
            break;
        case Key::Escape:
            closeIfPopup();
            e.accept();
            break;
        default:
            break;
    }
}

void Menu::paint(Painter& p) {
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

    const float th = p.textHeight();
    float y = kPadding;
    for (std::size_t i = 0; i < items_.size(); ++i) {
        const auto& item = items_[i];
        const float h = rowHeight(i);
        const Rect rowRect{0, y, r.width, h};

        if (item->isSeparator()) {
            p.setStrokeColor(style.borderColor.value());
            p.setStrokeWidth(1.0f);
            p.drawLine({kPadding, y + h / 2.0f}, {r.width - kPadding, y + h / 2.0f});
        } else {
            if (static_cast<int>(i) == current_ || static_cast<int>(i) == hovered_) {
                p.setFillColor(kSelection);
                p.fillRect(rowRect);
                p.setFillColor(Color::white());
            } else {
                p.setFillColor(item->isEnabled() ? style.textColor.value()
                                                 : Color{0xA0, 0xA0, 0xA0});
            }
            p.drawText({kPadding + 8.0f, y + (h - th) / 2.0f}, item->text());
        }
        y += h;
    }
}

MenuBar::MenuBar() {
    setStyleClass("menubar");
}

std::shared_ptr<Menu> MenuBar::addMenu(std::string title) {
    Entry entry;
    entry.title = std::move(title);
    entry.menu = std::make_shared<Menu>();
    entries_.push_back(std::move(entry));
    update();
    return entries_.back().menu;
}

std::vector<std::shared_ptr<Menu>> MenuBar::menus() const {
    std::vector<std::shared_ptr<Menu>> out;
    out.reserve(entries_.size());
    for (const auto& e : entries_) out.push_back(e.menu);
    return out;
}

Size MenuBar::preferredSizeHint() const {
    float w = kPadding * 2.0f;
    for (const auto& e : entries_) {
        w += static_cast<float>(e.title.size()) * 8.0f + 16.0f;
        if (&e != &entries_.back()) w += 4.0f;
    }
    return {w, kBarHeight};
}

void MenuBar::layoutEntries() {
    entryRects_.clear();
    float x = kPadding;
    for (const auto& e : entries_) {
        const float w = static_cast<float>(e.title.size()) * 8.0f + 16.0f;
        entryRects_.push_back({x, 0, w, size().height});
        x += w + 4.0f;
    }
}

int MenuBar::entryAt(float x) const {
    for (std::size_t i = 0; i < entryRects_.size(); ++i) {
        if (entryRects_[i].contains({x, size().height / 2.0f})) return static_cast<int>(i);
    }
    return -1;
}

void MenuBar::openMenu(int index) {
    auto w = window();
    if (!w || index < 0 || index >= static_cast<int>(entries_.size())) return;
    layoutEntries();

    const Rect& er = entryRects_[static_cast<std::size_t>(index)];
    auto menu = entries_[static_cast<std::size_t>(index)].menu;
    Size s = menu->preferredSizeHint();
    s.width = std::max(s.width, er.width);

    const Point pos = mapToWindow({er.x, er.y + er.height});
    menu->setGeometry({pos, s});
    w->setPopup(menu);
    openIndex_ = index;
    update();
}

void MenuBar::onMousePress(MouseEvent& e) {
    if (!isEnabled() || e.button() != MouseButton::Left) return;
    auto w = window();
    if (w && !w->popup()) openIndex_ = -1;
    layoutEntries();

    const int index = entryAt(e.position().x);
    if (index < 0) return;
    if (openIndex_ == index && w && w->popup()) {
        w->closePopup();
        openIndex_ = -1;
    } else {
        openMenu(index);
    }
    e.accept();
}

void MenuBar::paint(Painter& p) {
    const Rect r{{0, 0}, size()};

    Style style;
    style.backgroundColor = Color{0xF0, 0xF0, 0xF0};
    style.textColor = Color::black();
    style.borderColor = Color{0xA0, 0xA0, 0xA0};
    style.borderWidth = 1.0f;
    style.fontSize = 12.0f;
    if (auto w = window()) {
        style.merge(w->theme().stylesheet.resolve(*this));
    }

    p.setFillColor(style.backgroundColor.value());
    p.fillRect(r);
    p.setStrokeColor(style.borderColor.value());
    p.setStrokeWidth(style.borderWidth.value());
    p.drawLine({0, r.height - 1.0f}, {r.width, r.height - 1.0f});

    p.setFontSize(style.fontSize.value());
    const float th = p.textHeight();
    if (auto w = window()) {
        if (!w->popup()) openIndex_ = -1;
    }
    layoutEntries();

    for (std::size_t i = 0; i < entries_.size(); ++i) {
        const Rect& er = entryRects_[i];
        if (static_cast<int>(i) == openIndex_) {
            p.setFillColor(kSelection);
            p.fillRect(er);
            p.setFillColor(Color::white());
        } else {
            p.setFillColor(style.textColor.value());
        }
        p.drawText({er.x + 8.0f, er.y + (er.height - th) / 2.0f}, entries_[i].title);
    }
}

} // namespace og
