#include <og/widgets/views/table.hpp>
#include <og/render/painter.hpp>
#include <og/style/stylesheet.hpp>
#include <og/theme/theme.hpp>
#include <og/window.hpp>
#include <algorithm>
#include <utility>

namespace og {
namespace {

constexpr Color kSelection{0x3B, 0x82, 0xF6};
constexpr Color kHeaderBackground{0xD8, 0xD8, 0xD8};

} // namespace

TableView::TableView() {
    setStyleClass("tableview");
    setFocusable(true);
}

void TableView::setColumnCount(std::size_t n) {
    columns_ = n;
    headers_.resize(n);
    for (auto& row : cells_) row.resize(n);
    if (currentCol_ >= static_cast<int>(n)) currentCol_ = n ? static_cast<int>(n) - 1 : -1;
    update();
}

void TableView::setRowCount(std::size_t n) {
    rows_ = n;
    cells_.resize(n);
    for (auto& row : cells_) row.resize(columns_);
    if (currentRow_ >= static_cast<int>(n)) currentRow_ = n ? static_cast<int>(n) - 1 : -1;
    update();
}

void TableView::setColumnHeader(std::size_t col, std::string text) {
    if (col >= columns_) return;
    headers_[col] = std::move(text);
    update();
}

std::string TableView::columnHeader(std::size_t col) const {
    return col < headers_.size() ? headers_[col] : std::string{};
}

void TableView::setItem(std::size_t row, std::size_t col, std::string text) {
    if (row >= rows_ || col >= columns_) return;
    cells_[row][col] = std::move(text);
    update();
}

std::string TableView::itemAt(std::size_t row, std::size_t col) const {
    return (row < rows_ && col < columns_) ? cells_[row][col] : std::string{};
}

void TableView::setCurrentCell(int row, int col) {
    setCurrentCellInternal(row, col, /*emit=*/true);
}

void TableView::setCurrentCellInternal(int row, int col, bool emit) {
    if (row >= static_cast<int>(rows_)) row = -1;
    if (col >= static_cast<int>(columns_)) col = -1;
    if (row < -1) row = -1;
    if (col < -1) col = -1;
    if (currentRow_ == row && currentCol_ == col) return;
    currentRow_ = row;
    currentCol_ = col;
    update();
    if (emit) currentCellChanged.emit();
}

Size TableView::preferredSizeHint() const {
    std::size_t cols = std::max<std::size_t>(1, columns_);
    const float w = static_cast<float>(cols) * 96.0f + kPadding * 2.0f;
    const float h = kHeaderHeight + static_cast<float>(std::max<std::size_t>(1, rows_)) * kRowHeight + kPadding * 2.0f;
    return {w, h};
}

float TableView::columnWidth() const {
    if (columns_ == 0) return 0.0f;
    return std::max(0.0f, size().width - 2.0f * kPadding) / static_cast<float>(columns_);
}

void TableView::cellAt(Point local, int& row, int& col) const {
    row = -1;
    col = -1;
    const float x = local.x - kPadding;
    const float y = local.y - kPadding;
    if (x < 0.0f || y < 0.0f) return;

    col = columns_ ? static_cast<int>(x / columnWidth()) : -1;
    if (col < 0 || col >= static_cast<int>(columns_)) {
        col = -1;
        return;
    }

    const float dataY = y - kHeaderHeight;
    if (dataY < 0.0f) {
        row = -1; // header row
        return;
    }
    row = static_cast<int>(dataY / kRowHeight);
    if (row >= static_cast<int>(rows_)) row = -1;
}

void TableView::onMousePress(MouseEvent& e) {
    if (!isEnabled() || e.button() != MouseButton::Left) return;
    int row = -1;
    int col = -1;
    cellAt(e.position(), row, col);
    if (row >= 0 && col >= 0) {
        setCurrentCellInternal(row, col, true);
    }
    e.accept();
}

void TableView::onKeyPress(KeyEvent& e) {
    if (rows_ == 0 || columns_ == 0) return;
    int r = currentRow_;
    int c = currentCol_;
    switch (e.key()) {
        case Key::Up:
            r = r < 0 ? static_cast<int>(rows_) - 1 : std::max(0, r - 1);
            e.accept();
            break;
        case Key::Down:
            r = r < 0 ? 0 : std::min(static_cast<int>(rows_) - 1, r + 1);
            e.accept();
            break;
        case Key::Left:
            c = c < 0 ? static_cast<int>(columns_) - 1 : std::max(0, c - 1);
            e.accept();
            break;
        case Key::Right:
            c = c < 0 ? 0 : std::min(static_cast<int>(columns_) - 1, c + 1);
            e.accept();
            break;
        case Key::Home:
            c = 0;
            e.accept();
            break;
        case Key::End:
            c = static_cast<int>(columns_) - 1;
            e.accept();
            break;
        case Key::Enter:
            if (currentRow_ >= 0 && currentCol_ >= 0) cellActivated.emit();
            e.accept();
            break;
        default:
            break;
    }
    if (e.isAccepted()) {
        setCurrentCellInternal(r, c, true);
    }
}

void TableView::paint(Painter& p) {
    const Rect r{{0, 0}, size()};

    Style style;
    style.backgroundColor = Color::white();
    style.textColor = Color::black();
    style.borderColor = Color{0x90, 0x90, 0x90};
    style.borderWidth = 1.0f;
    style.fontSize = 12.0f;
    if (auto w = window()) {
        style.merge(w->theme().stylesheet.resolve(*this));
    }

    p.setFillColor(style.backgroundColor.value());
    p.fillRect(r);
    p.setStrokeColor(style.borderColor.value());
    p.setStrokeWidth(style.borderWidth.value());
    p.drawRect(r);
    p.setFontSize(style.fontSize.value());

    const float innerW = std::max(0.0f, r.width - 2.0f * kPadding);
    const float innerH = std::max(0.0f, r.height - 2.0f * kPadding);
    p.setClip({r.x + kPadding, r.y + kPadding, innerW, innerH});
    const float th = p.textHeight();

    // Header row.
    if (columns_ > 0) {
        p.setFillColor(kHeaderBackground);
        p.fillRect({r.x + kPadding, r.y + kPadding, innerW, kHeaderHeight});
        for (std::size_t c = 0; c < columns_; ++c) {
            const float x = r.x + kPadding + static_cast<float>(c) * columnWidth();
            p.setFillColor(style.textColor.value());
            p.drawText({x + kPadding, r.y + kPadding + (kHeaderHeight - th) / 2.0f},
                       headers_[c]);
        }
    }

    // Data cells and selection.
    for (std::size_t row = 0; row < rows_; ++row) {
        for (std::size_t col = 0; col < columns_; ++col) {
            const float x = r.x + kPadding + static_cast<float>(col) * columnWidth();
            const float y = r.y + kPadding + kHeaderHeight + static_cast<float>(row) * kRowHeight;
            const Rect cell{x, y, columnWidth(), kRowHeight};

            if (static_cast<int>(row) == currentRow_ && static_cast<int>(col) == currentCol_) {
                p.setFillColor(kSelection);
                p.fillRect(cell);
                p.setFillColor(Color::white());
            } else {
                p.setFillColor(style.textColor.value());
            }
            p.drawText({cell.x + kPadding, cell.y + (kRowHeight - th) / 2.0f}, cells_[row][col]);
        }
    }

    // Grid lines.
    p.setStrokeColor(style.borderColor.value());
    p.setStrokeWidth(1.0f);
    for (std::size_t col = 1; col < columns_; ++col) {
        const float x = r.x + kPadding + static_cast<float>(col) * columnWidth();
        p.drawLine({x, r.y + kPadding}, {x, r.y + kPadding + innerH});
    }
    for (std::size_t row = 1; row <= rows_; ++row) {
        const float y = r.y + kPadding + kHeaderHeight + static_cast<float>(row) * kRowHeight;
        p.drawLine({r.x + kPadding, y}, {r.x + kPadding + innerW, y});
    }

    p.clearClip();
}

} // namespace og
