#pragma once
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace og {

// Base of the object tree. Ownership follows the project's iron rules:
//   * a parent owns its children through std::vector<std::shared_ptr<Object>>
//   * a child observes its parent through std::weak_ptr<Object>
//   * no raw owning pointer crosses an API boundary.
//
// Objects are expected to be managed exclusively by std::shared_ptr; methods
// that need shared_from_this() will throw if that is not the case.
class Object : public std::enable_shared_from_this<Object> {
public:
    Object() = default;
    explicit Object(std::string name);
    virtual ~Object();

    Object(const Object&) = delete;
    Object& operator=(const Object&) = delete;

    // Name
    const std::string& objectName() const { return name_; }
    void setObjectName(std::string name) { name_ = std::move(name); }

    // Parent / children
    std::weak_ptr<Object> parent() const { return parent_; }
    const std::vector<std::shared_ptr<Object>>& children() const { return children_; }
    std::size_t childCount() const { return children_.size(); }

    // Add a child (removes it from its previous parent first). Returns the child.
    std::shared_ptr<Object> addChild(std::shared_ptr<Object> child);
    std::shared_ptr<Object> removeChild(const std::shared_ptr<Object>& child);
    void removeFromParent();

    // Reparent this object under `parent` (nullptr detaches it).
    void setParent(const std::shared_ptr<Object>& parent);

    // Lifecycle flag: false once the object is destroyed.
    bool alive() const { return alive_; }

    // Depth-first search by object name.
    std::shared_ptr<Object> findChild(std::string_view name) const;

protected:
    // Hook called after the parent relationship changes.
    virtual void onParentChanged() {}

private:
    void detach();

    std::string name_;
    std::weak_ptr<Object> parent_;
    std::vector<std::shared_ptr<Object>> children_;
    bool alive_ = true;
};

} // namespace og
