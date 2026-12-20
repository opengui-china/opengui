#include <og/layout/flex.hpp>
#include <algorithm>
#include <memory>
#include <vector>

namespace og {

FlexItem FlexLayout::itemFor(const Widget& child) const {
    const auto it = items_.find(&child);
    return it != items_.end() ? it->second : FlexItem{};
}

void FlexLayout::apply(Widget& container, Rect content) const {
    std::vector<std::shared_ptr<Widget>> kids;
    for (const auto& obj : container.children()) {
        if (auto w = std::dynamic_pointer_cast<Widget>(obj)) {
            if (w->isVisible()) kids.push_back(std::move(w));
        }
    }
    if (kids.empty()) return;

    const bool row = (direction == FlexDirection::Row);
    const float contentMain = row ? content.width : content.height;
    const float contentCross = row ? content.height : content.width;

    struct Measured {
        std::shared_ptr<Widget> widget;
        FlexItem item;
        float basis = 0.0f;
        float minMain = 0.0f;
        float maxMain = 0.0f;
        float main = 0.0f;   // final main-axis size
        float cross = 0.0f;  // final cross-axis size
    };

    std::vector<Measured> m;
    m.reserve(kids.size());

    float totalBasis = 0.0f;
    for (const auto& w : kids) {
        const FlexItem item = itemFor(*w);
        const Size pref = w->preferredSizeHint();
        const Size minS = w->minimumSizeHint();
        const Size maxS = w->maximumSizeHint();
        const float minMain = row ? minS.width : minS.height;
        const float maxMain = row ? maxS.width : maxS.height;

        float basis = item.basis >= 0.0f ? item.basis : (row ? pref.width : pref.height);
        basis = std::clamp(basis, minMain, maxMain);

        Measured e;
        e.widget = w;
        e.item = item;
        e.basis = basis;
        e.minMain = minMain;
        e.maxMain = maxMain;
        e.main = basis;
        m.push_back(std::move(e));
        totalBasis += basis;
    }

    const float totalGap = gap * static_cast<float>(kids.size() - 1);
    const float free = contentMain - totalBasis - totalGap;

    // Grow into positive free space, shrink to absorb negative free space.
    if (free > 0.0f) {
        float totalGrow = 0.0f;
        for (const auto& e : m) totalGrow += e.item.grow;
        if (totalGrow > 0.0f) {
            for (auto& e : m) e.main += free * (e.item.grow / totalGrow);
        }
    } else if (free < 0.0f) {
        float totalShrink = 0.0f;
        for (const auto& e : m) totalShrink += e.item.shrink * e.basis;
        if (totalShrink > 0.0f) {
            for (auto& e : m) e.main += free * (e.item.shrink * e.basis / totalShrink);
        }
    }

    for (auto& e : m) e.main = std::clamp(e.main, e.minMain, e.maxMain);

    // Cross-axis sizes.
    for (auto& e : m) {
        const FlexAlign a = e.item.alignSelf.value_or(align);
        const Size pref = e.widget->preferredSizeHint();
        const Size minS = e.widget->minimumSizeHint();
        const Size maxS = e.widget->maximumSizeHint();
        const float prefCross = row ? pref.height : pref.width;
        const float minCross = row ? minS.height : minS.width;
        const float maxCross = row ? maxS.height : maxS.width;
        float cross = (a == FlexAlign::Stretch) ? contentCross : prefCross;
        cross = std::clamp(cross, minCross, maxCross);
        e.cross = cross;
    }

    // Distribute any space left over after sizing along the main axis.
    float usedMain = totalGap;
    for (const auto& e : m) usedMain += e.main;
    const float remaining = std::max(0.0f, contentMain - usedMain);

    float lead = 0.0f;
    float between = gap;
    switch (justify) {
        case FlexJustify::Start:
            break;
        case FlexJustify::End:
            lead = remaining;
            break;
        case FlexJustify::Center:
            lead = remaining / 2.0f;
            break;
        case FlexJustify::SpaceBetween:
            if (kids.size() > 1) {
                between = gap + remaining / static_cast<float>(kids.size() - 1);
            }
            break;
        case FlexJustify::SpaceAround: {
            const float pad = remaining / static_cast<float>(kids.size());
            lead = pad / 2.0f;
            between = gap + pad;
            break;
        }
        case FlexJustify::SpaceEvenly: {
            const float pad = remaining / static_cast<float>(kids.size() + 1);
            lead = pad;
            between = gap + pad;
            break;
        }
    }

    float mainPos = (row ? content.x : content.y) + lead;
    for (auto& e : m) {
        const FlexAlign a = e.item.alignSelf.value_or(align);
        const float crossFree = contentCross - e.cross;
        float crossPos = (row ? content.y : content.x);
        if (a == FlexAlign::End) crossPos += crossFree;
        else if (a == FlexAlign::Center) crossPos += crossFree / 2.0f;
        // Start and Stretch both sit at the content origin on the cross axis.

        Rect r;
        if (row) r = {mainPos, crossPos, e.main, e.cross};
        else r = {crossPos, mainPos, e.cross, e.main};
        e.widget->setGeometry(r);
        mainPos += e.main + between;
    }
}

} // namespace og
