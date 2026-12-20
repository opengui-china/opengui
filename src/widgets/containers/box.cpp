#include <og/widgets/containers/box.hpp>
#include <og/render/painter.hpp>

namespace og {

Box::Box() {
    setStyleClass("box");
}

void Box::updateLayout() {
    layout_.apply(*this, Rect{{0, 0}, size()});
}

void Box::onResize(ResizeEvent&) {
    updateLayout();
}

void Box::paint(Painter&) {
    // Keep children arranged before Widget::paintTree() walks them.
    updateLayout();
}

} // namespace og
