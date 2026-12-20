#pragma once
#include <og/widgets/basics/button.hpp>
#include <og/widgets/containers/box.hpp>
#include <memory>
#include <string>

namespace og {

// A horizontal strip of action buttons. addAction() creates a Button, adds it
// as a child, and returns it so callers can connect to its clicked() signal.
class ToolBar : public Box {
public:
    ToolBar();

    std::shared_ptr<Button> addAction(std::string text);

    Size preferredSizeHint() const override;

    const char* typeName() const override { return "ToolBar"; }
};

} // namespace og
