#include "object.h"

#include "../../core/input/input_event.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace {
std::vector<std::string> split_path(const std::string& path) {
    std::vector<std::string> parts;
    std::size_t start = 0;

    while (start <= path.size()) {
        const std::size_t slash = path.find('/', start);
        const std::size_t end = slash == std::string::npos ? path.size() : slash;
        if (end > start) {
            parts.push_back(path.substr(start, end - start));
        }
        if (slash == std::string::npos) {
            break;
        }
        start = slash + 1;
    }

    return parts;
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
    if (has_script()) {
        call_script("on_ready");
    }
}

void Object::update(float dt) {
    const auto children_snapshot = children;
    for (const auto& child : children_snapshot) {
        if (child) {
            child->update(dt);
        }
    }
    on_update(dt);
    if (has_script()) {
        call_script("on_update", {dt});
    }
}

void Object::free() {
    const auto children_snapshot = children;
    for (const auto& child : children_snapshot) {
        if (child) {
            child->free();
        }
    }
    children.clear();

    on_freed();
    if (has_script()) {
        call_script("on_freed");
    }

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

void Object::input(InputEvent event) {
    const auto children_snapshot = children;
    for (const auto& child : children_snapshot) {
        if (child) {
            child->input(event);
        }
    }
    on_input(event);
}

void Object::add_child(std::shared_ptr<Object> obj) {
    if (!obj) {
        throw std::invalid_argument("Cannot add a null child object");
    }
    if (obj.get() == this) {
        throw std::invalid_argument("An object cannot be its own child");
    }
    if (std::find(children.begin(), children.end(), obj) != children.end()) {
        return;
    }

    auto self = weak_from_this().lock();
    if (!self) {
        throw std::logic_error("Objects must be managed by shared_ptr before adding children");
    }

    for (auto ancestor = self; ancestor; ancestor = ancestor->parent.lock()) {
        if (ancestor == obj) {
            throw std::invalid_argument("Adding this child would create an object cycle");
        }
    }

    if (auto current_parent = obj->parent.lock()) {
        if (current_parent != self) {
            throw std::invalid_argument("Child object already belongs to another parent");
        }
    }

    obj->parent = self;
    children.push_back(std::move(obj));
}

std::shared_ptr<Object> Object::get_child(std::string path) const {
    const auto parts = split_path(path);
    if (parts.empty()) {
        return nullptr;
    }

    const Object* current = this;
    std::shared_ptr<Object> found;

    for (const auto& part : parts) {
        const auto child_it = std::find_if(
            current->children.begin(), current->children.end(),
            [&part](const std::shared_ptr<Object>& child) {
                return child && child->name == part;
            });
        if (child_it == current->children.end()) {
            return nullptr;
        }
        found = *child_it;
        current = found.get();
    }

    return found;
}

std::vector<std::shared_ptr<Object>> Object::get_children() const {
    return children;
}

void Object::remove_child(std::string path) {
    const auto parts = split_path(path);
    if (parts.empty()) {
        return;
    }

    Object* current = this;
    for (std::size_t i = 0; i + 1 < parts.size(); ++i) {
        const auto& part = parts[i];
        const auto child_it = std::find_if(
            current->children.begin(), current->children.end(),
            [&part](const std::shared_ptr<Object>& child) {
                return child && child->name == part;
            });
        if (child_it == current->children.end()) {
            return;
        }
        current = child_it->get();
    }

    const auto& target_name = parts.back();
    const auto child_it = std::find_if(
        current->children.begin(), current->children.end(),
        [&target_name](const std::shared_ptr<Object>& child) {
            return child && child->name == target_name;
        });
    if (child_it == current->children.end()) {
        return;
    }

    (*child_it)->parent.reset();
    current->children.erase(child_it);
}

std::weak_ptr<Object> Object::get_parent() const {
    return parent;
}

void Object::rename(std::string new_name) {
    name = std::move(new_name);
}

void Object::on_ready() {}
void Object::on_update(float) {}
void Object::on_freed() {}
void Object::on_input(InputEvent) {}
