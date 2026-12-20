#pragma once
#include <og/signal.hpp>
#include <og/widget.hpp>
#include <memory>
#include <string>
#include <vector>

namespace og {

class Menu;

// A single entry in a Menu. Separator entries are disabled and drawn as a line.
class MenuItem {
public:
    explicit MenuItem(std::string text);

    const std::string& text() const { return text_; }
    void setText(std::string text) { text_ = std::move(text); }

    bool isEnabled() const { return enabled_; }
    void setEnabled(bool e) { enabled_ = e; }

    bool isSeparator() const { return separator_; }

    Signal<> triggered;

private:
    friend class Menu;
    std::string text_;
    bool enabled_ = true;
    bool separator_ = false;
};

// A vertical menu. It can be embedded in a layout, or shown as a popup by a
// MenuBar. When shown as the window popup, activating an item (or pressing
// Escape) closes the popup automatically.
class Menu : public Widget {
public:
    Menu();

    std::shared_ptr<MenuItem> addItem(std::string text);
    std::shared_ptr<MenuItem> addSeparator();
    const std::vector<std::shared_ptr<MenuItem>>& items() const { return items_; }
    void clear();

    void setCurrent(int index);
    int currentIndex() const { return current_; }
    std::shared_ptr<MenuItem> currentItem() const;

    Signal<> aboutToClose;  // emitted just before the popup closes

    const char* typeName() const override { return "Menu"; }
    Size preferredSizeHint() const override;

protected:
    void onMousePress(MouseEvent& e) override;
    void onMouseMove(MouseEvent& e) override;
    void onKeyPress(KeyEvent& e) override;
    void paint(Painter& painter) override;

private:
    int rowAt(float y) const;
    float rowHeight(std::size_t index) const;
    int firstEnabled(int from, int delta) const;
    int firstEnabledIndex() const;
    int lastEnabledIndex() const;
    void triggerCurrent();
    void closeIfPopup();

    static constexpr float kItemHeight = 22.0f;
    static constexpr float kSeparatorHeight = 8.0f;
    static constexpr float kPadding = 4.0f;

    std::vector<std::shared_ptr<MenuItem>> items_;
    int current_ = -1;
    int hovered_ = -1;
};

// A horizontal bar of top-level menus. Clicking a title opens the associated
// Menu as a window popup positioned below the title.
class MenuBar : public Widget {
public:
    MenuBar();

    std::shared_ptr<Menu> addMenu(std::string title);
    std::vector<std::shared_ptr<Menu>> menus() const;

    const char* typeName() const override { return "MenuBar"; }
    Size preferredSizeHint() const override;

protected:
    void onMousePress(MouseEvent& e) override;
    void paint(Painter& painter) override;

private:
    struct Entry {
        std::string title;
        std::shared_ptr<Menu> menu;
    };

    void layoutEntries();
    int entryAt(float x) const;
    void openMenu(int index);

    static constexpr float kPadding = 4.0f;
    static constexpr float kBarHeight = 24.0f;

    std::vector<Entry> entries_;
    std::vector<Rect> entryRects_;
    int openIndex_ = -1;
};

} // namespace og
