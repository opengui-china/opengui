#pragma once
#include <og/signal.hpp>
#include <og/widget.hpp>
#include <string>

namespace og {

// A push button. Emits clicked() when a left press is released inside it.
class Button : public Widget {
public:
    explicit Button(std::string text = {});

    const std::string& text() const { return text_; }
    void setText(std::string text);

    bool isPressed() const { return pressed_; }

    Signal<> clicked;

    Size preferredSizeHint() const override;

    const char* typeName() const override { return "Button"; }
    WidgetStates state() const override;

protected:
    void onMousePress(MouseEvent& e) override;
    void onMouseRelease(MouseEvent& e) override;
    void paint(Painter& painter) override;

private:
    std::string text_;
    bool pressed_ = false;
    bool pressedInside_ = false;
};

} // namespace og
