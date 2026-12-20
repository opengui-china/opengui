#pragma once
#include <og/signal.hpp>
#include <og/widget.hpp>
#include <memory>
#include <string>
#include <vector>

namespace og {

// A node in a TreeView. Root items are owned by the TreeView; every child is
// owned by its parent through shared_ptr and observes its parent via weak_ptr.
class TreeItem : public std::enable_shared_from_this<TreeItem> {
public:
    explicit TreeItem(std::string text);

    const std::string& text() const { return text_; }
    void setText(std::string text) { text_ = std::move(text); }

    std::shared_ptr<TreeItem> parent() const { return parent_.lock(); }
    const std::vector<std::shared_ptr<TreeItem>>& children() const { return children_; }
    std::size_t childCount() const { return children_.size(); }
    std::shared_ptr<TreeItem> childAt(std::size_t i) const;

    std::shared_ptr<TreeItem> addChild(std::string text);

    bool isExpanded() const { return expanded_; }
    void setExpanded(bool e) { expanded_ = e; }

private:
    std::string text_;
    std::weak_ptr<TreeItem> parent_;
    std::vector<std::shared_ptr<TreeItem>> children_;
    bool expanded_ = false;
};

// A hierarchical, keyboard-navigable tree. Up/Down move between visible items,
// Right expands (or moves to the first child), Left collapses (or moves to the
// parent), and Enter toggles a branch or activates a leaf.
class TreeView : public Widget {
public:
    TreeView();

    std::shared_ptr<TreeItem> addRootItem(std::string text);
    const std::vector<std::shared_ptr<TreeItem>>& rootItems() const { return roots_; }
    void clear();

    void setCurrentItem(std::shared_ptr<TreeItem> item);
    std::shared_ptr<TreeItem> currentItem() const { return current_.lock(); }

    void expand(const std::shared_ptr<TreeItem>& item);
    void collapse(const std::shared_ptr<TreeItem>& item);
    bool isExpanded(const std::shared_ptr<TreeItem>& item) const;

    Signal<> selectionChanged;  // current item changed
    Signal<> itemActivated;     // Enter on a leaf item
    Signal<> itemToggled;       // branch expanded or collapsed

    const char* typeName() const override { return "TreeView"; }
    Size preferredSizeHint() const override;

protected:
    void onMousePress(MouseEvent& e) override;
    void onKeyPress(KeyEvent& e) override;
    void paint(Painter& painter) override;

private:
    std::vector<std::shared_ptr<TreeItem>> visibleItems() const;
    std::shared_ptr<TreeItem> itemAtRow(int row) const;
    int rowOf(const std::shared_ptr<TreeItem>& item) const;
    int depthOf(const std::shared_ptr<TreeItem>& item) const;
    void setCurrentInternal(const std::shared_ptr<TreeItem>& item, bool emit);
    void ensureCurrentVisible();

    static constexpr float kRowHeight = 20.0f;
    static constexpr float kPadding = 4.0f;
    static constexpr float kIndent = 16.0f;

    std::vector<std::shared_ptr<TreeItem>> roots_;
    std::weak_ptr<TreeItem> current_;
    int scroll_ = 0;
};

} // namespace og
