#pragma once
#include <og/widget.hpp>
#include <optional>
#include <unordered_map>

namespace og {

enum class FlexDirection { Row, Column };
enum class FlexJustify { Start, End, Center, SpaceBetween, SpaceAround, SpaceEvenly };
enum class FlexAlign { Stretch, Start, End, Center };

// Per-child flex settings. `basis < 0` means "use the widget's
// preferredSizeHint()" (CSS auto).
struct FlexItem {
    float grow = 0.0f;
    float shrink = 1.0f;
    float basis = -1.0f;
    std::optional<FlexAlign> alignSelf; // nullopt => inherit the container align
};

// A CSS-Flexbox subset: direction, grow/shrink/basis, gap, justify (main axis)
// and align (cross axis). FlexLayout does not own any widget; apply() reads the
// container's children and writes their geometries.
class FlexLayout {
public:
    FlexDirection direction = FlexDirection::Row;
    FlexJustify justify = FlexJustify::Start;
    FlexAlign align = FlexAlign::Stretch;
    float gap = 0.0f;

    // Per-child settings. The map key is a non-owning observation of the child;
    // entries left behind by removed children are simply ignored by apply().
    FlexItem& item(Widget& child) { return items_[&child]; }
    FlexItem itemFor(const Widget& child) const;
    void clearItem(Widget& child) { items_.erase(&child); }

    // Arrange the container's visible children inside `contentRect`.
    void apply(Widget& container, Rect contentRect) const;

private:
    std::unordered_map<const Widget*, FlexItem> items_;
};

} // namespace og
