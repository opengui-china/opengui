#include <og/object.hpp>
#include <algorithm>
#include <cassert>

namespace og {

Object::Object(std::string name) : name_(std::move(name)) {}

Object::~Object() {
    alive_ = false;
    detach();
}

std::shared_ptr<Object> Object::addChild(std::shared_ptr<Object> child) {
    assert(child != nullptr);
    if (!child) return child;
    child->setParent(shared_from_this());
    return child;
}

std::shared_ptr<Object> Object::removeChild(const std::shared_ptr<Object>& child) {
    if (!child) return nullptr;
    auto it = std::find(children_.begin(), children_.end(), child);
    if (it == children_.end()) return child;
    (*it)->parent_.reset();
    (*it)->onParentChanged();
    children_.erase(it);
    return child;
}

void Object::removeFromParent() {
    if (auto p = parent_.lock()) {
        p->removeChild(shared_from_this());
    }
}

void Object::setParent(const std::shared_ptr<Object>& parent) {
    if (parent.get() == this) {
        assert(false && "Object cannot be its own parent");
        return;
    }
    // Reject cycles: `parent` must not already be a descendant of this object.
    for (auto* p = parent.get(); p != nullptr; p = p->parent_.lock().get()) {
        if (p == this) {
            assert(false && "Cycle detected in object tree");
            return;
        }
    }
    detach();
    if (parent) {
        parent_ = parent;
        parent->children_.push_back(shared_from_this());
    }
    onParentChanged();
}

std::shared_ptr<Object> Object::findChild(std::string_view name) const {
    for (const auto& child : children_) {
        if (child->objectName() == name) return child;
    }
    for (const auto& child : children_) {
        if (auto found = child->findChild(name)) return found;
    }
    return nullptr;
}

void Object::detach() {
    if (auto p = parent_.lock()) {
        auto& siblings = p->children_;
        siblings.erase(std::remove(siblings.begin(), siblings.end(), shared_from_this()), siblings.end());
        parent_.reset();
    }
}

} // namespace og
