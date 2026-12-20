#pragma once
#include <og/signal.hpp>
#include <og/widget.hpp>
#include <string>
#include <vector>

namespace og {

// A two-dimensional table with an optional header row and a single selected
// cell. Arrow keys move the selection, Enter activates the current cell.
class TableView : public Widget {
public:
    TableView();

    void setColumnCount(std::size_t n);
    void setRowCount(std::size_t n);
    std::size_t columnCount() const { return columns_; }
    std::size_t rowCount() const { return rows_; }

    void setColumnHeader(std::size_t col, std::string text);
    std::string columnHeader(std::size_t col) const;

    void setItem(std::size_t row, std::size_t col, std::string text);
    std::string itemAt(std::size_t row, std::size_t col) const;

    // Move the current cell; (-1, -1) clears the selection.
    void setCurrentCell(int row, int col);
    int currentRow() const { return currentRow_; }
    int currentColumn() const { return currentCol_; }

    Signal<> currentCellChanged;  // selected cell changed
    Signal<> cellActivated;       // Enter pressed on a cell

    const char* typeName() const override { return "TableView"; }
    Size preferredSizeHint() const override;

protected:
    void onMousePress(MouseEvent& e) override;
    void onKeyPress(KeyEvent& e) override;
    void paint(Painter& painter) override;

private:
    void setCurrentCellInternal(int row, int col, bool emit);
    void cellAt(Point local, int& row, int& col) const;
    float columnWidth() const;

    static constexpr float kHeaderHeight = 22.0f;
    static constexpr float kRowHeight = 20.0f;
    static constexpr float kPadding = 2.0f;

    std::size_t rows_ = 0;
    std::size_t columns_ = 0;
    std::vector<std::string> headers_;
    std::vector<std::vector<std::string>> cells_;
    int currentRow_ = -1;
    int currentCol_ = -1;
};

} // namespace og
