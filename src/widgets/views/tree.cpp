#include <og/widgets/views/tree.hpp>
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

TreeItem::TreeItem(std::string text) : text_(std::move(text)) {}

std::shared_ptr<TreeItem> TreeItem::childAt(std::size_t i) const {
    return i < children_.size() ? children_[i] : nullptr;
}

std::shared_ptr<TreeItem> TreeItem::addChild(std::string text) {
    auto child = std::make_shared<TreeItem>(std::move(text));
    child->parent_ = shared_from_this();
    children_.push_back(child);
    return child;
}

TreeView::TreeView() {
    setStyleClass("treeview");
    setFocusable(true);
}

std::shared_ptr<TreeItem> TreeView::addRootItem(std::string text) {
    auto item = std::make_shared<TreeItem>(std::move(text));
    roots_.push_back(item);
    update();
    return item;
}

void TreeView::clear() {
    roots_.clear();
    current_.reset();
    scroll_ = 0;
    update();
}

void TreeView::setCurrentItem(std::shared_ptr<TreeItem> item) {
    setCurrentInternal(std::move(item), /*emit=*/true);
}

void TreeView::expand(const std::shared_ptr<TreeItem>& item) {
    if (!item || item->isExpanded()) return;
    item->setExpanded(true);
    itemToggled.emit();
    update();
}

void TreeView::collapse(const std::shared_ptr<TreeItem>& item) {
    if (!item || !item->isExpanded()) return;
    item->setExpanded(false);
    itemToggled.emit();
    update();
}

bool TreeView::isExpanded(const std::shared_ptr<TreeItem>& item) const {
    return item && item->isExpanded();
}

std::vector<std::shared_ptr<TreeItem>> TreeView::visibleItems() const {
    std::vector<std::shared_ptr<TreeItem>> out;
    const auto visit = [&out](auto&& self, const std::shared_ptr<TreeItem>& item) -> void {
        out.push_back(item);
        if (item->isExpanded()) {
            for (const auto& child : item->children()) self(self, child);
        }
    };
    for (const auto& root : roots_) visit(visit, root);
    return out;
}

std::shared_ptr<TreeItem> TreeView::itemAtRow(int row) const {
    const auto visible = visibleItems();
    if (row < 0 || row >= static_cast<int>(visible.size())) return nullptr;
    return visible[static_cast<std::size_t>(row)];
}

int TreeView::rowOf(const std::shared_ptr<TreeItem>& item) const {
    const auto visible = visibleItems();
    for (std::size_t i = 0; i < visible.size(); ++i) {
        if (visible[i] == item) return static_cast<int>(i);
    }
    return -1;
}

int TreeView::depthOf(const std::shared_ptr<TreeItem>& item) const {
    int depth = 0;
    for (auto p = item ? item->parent() : nullptr; p; p = p->parent()) ++depth;
    return depth;
}

void TreeView::setCurrentInternal(const std::shared_ptr<TreeItem>& item, bool emit) {
    if (current_.lock() == item) return;
    current_ = item;
    ensureCurrentVisible();
    update();
    if (emit) selectionChanged.emit();
}

void TreeView::ensureCurrentVisible() {
    const int row = rowOf(current_.lock());
    if (row < 0) {
        scroll_ = 0;
        return;
    }
    const float innerH = std::max(0.0f, size().height - 2.0f * kPadding);
    const int visibleCount = std::max(1, static_cast<int>(innerH / kRowHeight));
    if (row < scroll_) scroll_ = row;
    else if (row >= scroll_ + visibleCount) scroll_ = row - visibleCount + 1;
}

Size TreeView::preferredSizeHint() const {
    return {200.0f, 160.0f};
}

void TreeView::onMousePress(MouseEvent& e) {
    if (!isEnabled() || e.button() != MouseButton::Left) return;
    const float innerY = e.position().y - kPadding;
    if (innerY < 0.0f) return;
    const int row = scroll_ + static_cast<int>(innerY / kRowHeight);
    auto item = itemAtRow(row);
    if (!item) return;

    // A click on the expander toggles the branch; anywhere else selects it.
    const float indent = static_cast<float>(depthOf(item)) * kIndent;
    if (e.position().x >= indent && e.position().x < indent + kIndent && item->childCount() > 0) {
        if (item->isExpanded()) collapse(item);
        else expand(item);
    }
    setCurrentInternal(item, true);
    e.accept();
}

void TreeView::onKeyPress(KeyEvent& e) {
    const auto visible = visibleItems();
    if (visible.empty()) return;
    auto current = current_.lock();
    int row = current ? rowOf(current) : -1;

    switch (e.key()) {
        case Key::Up:
            if (row <= 0) setCurrentInternal(visible.back(), true);
            else setCurrentInternal(visible[static_cast<std::size_t>(row - 1)], true);
            e.accept();
            break;
        case Key::Down:
            if (row < 0) setCurrentInternal(visible.front(), true);
            else if (row + 1 < static_cast<int>(visible.size()))
                setCurrentInternal(visible[static_cast<std::size_t>(row + 1)], true);
            e.accept();
            break;
        case Key::Home:
            setCurrentInternal(visible.front(), true);
            e.accept();
            break;
        case Key::End:
            setCurrentInternal(visible.back(), true);
            e.accept();
            break;
        case Key::Right:
            if (current && current->childCount() > 0) {
                if (!current->isExpanded()) expand(current);
                else if (row + 1 < static_cast<int>(visible.size()) &&
                         visible[static_cast<std::size_t>(row + 1)]->parent() == current)
                    setCurrentInternal(visible[static_cast<std::size_t>(row + 1)], true);
            }
            e.accept();
            break;
        case Key::Left:
            if (current) {
                if (current->isExpanded()) collapse(current);
                else if (auto parent = current->parent()) setCurrentInternal(parent, true);
            }
            e.accept();
            break;
        case Key::Enter:
            if (current && current->childCount() > 0) {
                if (current->isExpanded()) collapse(current);
                else expand(current);
            } else if (current) {
                itemActivated.emit();
            }
            e.accept();
            break;
        default:
            break;
    }
}

void TreeView::paint(Painter& p) {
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
    const float th = p.textHeight();

    const auto visible = visibleItems();
    const int visibleCount = static_cast<int>(innerH / kRowHeight);
    const auto current = current_.lock();

    for (int i = 0; i < visibleCount && scroll_ + i < static_cast<int>(visible.size()); ++i) {
        const auto& item = visible[static_cast<std::size_t>(scroll_ + i)];
        const int depth = depthOf(item);
        const float indent = static_cast<float>(depth) * kIndent;
        const float y = r.y + kPadding + static_cast<float>(i) * kRowHeight;

        if (item == current) {
            p.setFillColor(kSelection);
            p.fillRect({r.x + kPadding, y, innerW, kRowHeight});
            p.setFillColor(Color::white());
        } else {
            p.setFillColor(style.textColor.value());
        }

        // Expander (rendered with the embedded glyph font as "+"/"-").
        if (item->childCount() > 0) {
            p.drawText({r.x + kPadding + indent + 2.0f, y + (kRowHeight - th) / 2.0f},
                       item->isExpanded() ? "-" : "+");
        }
        p.drawText({r.x + kPadding + indent + kIndent, y + (kRowHeight - th) / 2.0f},
                   item->text());
    }
    p.clearClip();
}

} // namespace og
