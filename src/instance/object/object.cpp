#include "object.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace {
std::string object_name(Object& object) {
    auto property = object.get_mut("name");
    if (!property) {
        throw std::runtime_error("Object has no name property");
    }

    const auto* name = std::get_if<std::string>(property.get());
    if (!name) {
        throw std::runtime_error("Object name property is not a string");
    }
    return *name;
}
}

void Object::ready() {
    const auto children_snapshot = children;
    for (const auto& child : children_snapshot) {
        if (child) {
            child->ready();
        }
    }
    on_ready();
    invoke_script_ready();
}

void Object::update(float delta) {
    const auto children_snapshot = children;
    for (const auto& child : children_snapshot) {
        if (child) {
            child->update(delta);
        }
    }
    on_update(delta);
    invoke_script_update(delta);
}

void Object::draw() {
    const auto children_snapshot = children;
    for (const auto& child : children_snapshot) {
        if (child) {
            child->draw();
        }
    }
    on_draw();
    invoke_script_draw();
}

void Object::free() {
    const auto children_snapshot = children;
    for (const auto& child : children_snapshot) {
        if (child) {
            child->free();
        }
    }

    on_free();
    invoke_script_free();

    if (auto owner = parent.lock()) {
        const auto child_it = std::find_if(
            owner->children.begin(), owner->children.end(),
            [this](const std::shared_ptr<Object>& child) { return child.get() == this; });
        if (child_it != owner->children.end()) {
            owner->children.erase(child_it);
        }
        parent.reset();
    }
}

void Object::add_child(std::shared_ptr<Object> child) {
    if (!child) {
        throw std::invalid_argument("Cannot add a null child object");
    }
    if (child.get() == this) {
        throw std::invalid_argument("An object cannot be its own child");
    }
    if (std::find(children.begin(), children.end(), child) != children.end()) {
        return;
    }

    auto self = weak_from_this().lock();
    if (!self) {
        throw std::logic_error("Objects must be managed by shared_ptr before adding children");
    }

    for (auto ancestor = self; ancestor; ancestor = ancestor->parent.lock()) {
        if (ancestor == child) {
            throw std::invalid_argument("Adding this child would create an object cycle");
        }
    }

    if (auto current_parent = child->parent.lock()) {
        if (current_parent != self) {
            throw std::invalid_argument("Child object already belongs to another parent");
        }
    }

    child->parent = self;
    children.push_back(std::move(child));
}

std::shared_ptr<Object> Object::get_child(std::string name) {
    const auto child_it = std::find_if(
        children.begin(), children.end(),
        [&name](const std::shared_ptr<Object>& child) {
            return child && object_name(*child) == name;
        });
    return child_it == children.end() ? nullptr : *child_it;
}

void Object::remove_child(std::string name) {
    const auto child_it = std::find_if(
        children.begin(), children.end(),
        [&name](const std::shared_ptr<Object>& child) {
            return child && object_name(*child) == name;
        });
    if (child_it == children.end()) {
        return;
    }

    (*child_it)->parent.reset();
    children.erase(child_it);
}
