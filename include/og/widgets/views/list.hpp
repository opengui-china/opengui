#pragma once
#include <og/signal.hpp>
#include <og/widget.hpp>
#include <string>
#include <vector>

namespace og {

// A single-column, keyboard-navigable list of string items. The current row is
// highlighted; Up/Down/Home/End move the cursor and Enter activates the row.
class ListView : public Widget {
public:
    ListView();

    void addItem(std::string text);
    void removeItem(std::size_t index);
    void clear();

    std::size_t count() const { return items_.size(); }
    const std::vector<std::string>& items() const { return items_; }
    std::string itemAt(std::size_t index) const;

    // Set the current row; an index of -1 clears the selection.
    void setCurrent(int index);
    int currentIndex() const { return current_; }
    std::string currentText() const;

    Signal<> selectionChanged;  // current row changed
    Signal<> itemActivated;     // Enter pressed on a row

    const char* typeName() const override { return "ListView"; }
    Size preferredSizeHint() const override;

protected:
    void onMousePress(MouseEvent& e) override;
    void onKeyPress(KeyEvent& e) override;
    void paint(Painter& painter) override;

private:
    void setCurrentInternal(int index, bool emit);
    int rowAt(float y) const;
    void ensureVisible(int index);

    static constexpr float kRowHeight = 20.0f;
    static constexpr float kPadding = 4.0f;

    std::vector<std::string> items_;
    int current_ = -1;
    int scroll_ = 0; // index of the first visible row
};

} // namespace og
