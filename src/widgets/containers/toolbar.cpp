#include <og/widgets/containers/toolbar.hpp>
#include <utility>

namespace og {

ToolBar::ToolBar() {
    setStyleClass("toolbar");
    layout().direction = FlexDirection::Row;
    layout().align = FlexAlign::Center;
    layout().gap = 4.0f;
}

std::shared_ptr<Button> ToolBar::addAction(std::string text) {
    auto button = std::make_shared<Button>(std::move(text));
    addChild(button);
    return button;
}

Size ToolBar::preferredSizeHint() const {
    return {200.0f, 28.0f};
}

} // namespace og
