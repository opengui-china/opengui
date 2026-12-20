#pragma once
#include <og/signal.hpp>
#include <og/widget.hpp>
#include <string>

namespace og {

// A single-line text input. Clicking the field gives it keyboard focus (managed
// by the owning Window); key events are then routed to it by the Window.
class LineEdit : public Widget {
public:
    explicit LineEdit(std::string text = {});

    const std::string& text() const { return text_; }
    void setText(std::string text);
    void clear() { setText({}); }

    Signal<> textChanged;      // emitted whenever the text changes
    Signal<> editingFinished;  // emitted when Enter is pressed

    const char* typeName() const override { return "LineEdit"; }
    Size preferredSizeHint() const override;

protected:
    void onMousePress(MouseEvent& e) override;
    void onKeyPress(KeyEvent& e) override;
    void paint(Painter& painter) override;

private:
    void insertText(std::string_view s);
    void backspace();
    void deleteChar();
    void moveCursor(int delta);
    void setCursor(std::size_t pos);

    std::string text_;
    std::size_t cursor_ = 0;
};

} // namespace og
