#pragma once
#include <og/layout/flex.hpp>
#include <og/widget.hpp>

namespace og {

// A container widget that arranges its children with a FlexLayout. The layout
// runs on resize and again before every paint, so children stay arranged even
// when they are added or resized without an explicit relayout call.
class Box : public Widget {
public:
    Box();

    FlexLayout& layout() { return layout_; }
    const FlexLayout& layout() const { return layout_; }

    // Recompute child geometry now.
    void updateLayout();

    const char* typeName() const override { return "Box"; }

    void onResize(ResizeEvent& e) override;
    void paint(Painter& painter) override;

private:
    FlexLayout layout_;
};

} // namespace og
