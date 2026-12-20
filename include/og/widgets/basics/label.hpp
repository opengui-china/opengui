#pragma once
#include <og/render/color.hpp>
#include <og/widget.hpp>
#include <string>

namespace og {

// A simple text label.
class Label : public Widget {
public:
    explicit Label(std::string text = {});

    const std::string& text() const { return text_; }
    void setText(std::string text);

    const Color& textColor() const { return textColor_; }
    void setTextColor(Color c) { textColor_ = c; }

    Size preferredSizeHint() const override;

    const char* typeName() const override { return "Label"; }

protected:
    void paint(Painter& painter) override;

private:
    std::string text_;
    Color textColor_{Color::black()};
};

} // namespace og
