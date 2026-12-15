#ifndef LOOM_OBJECT_H
#define LOOM_OBJECT_H

#include "../instance.h"
#include <vector>

class Object : public Instance, public std::enable_shared_from_this<Object> {
    public:

    void ready();
    void update(float delta);
    void draw();
    void free();

    void add_child(std::shared_ptr<Object> child);
    std::shared_ptr<Object> get_child(std::string name);
    std::vector<std::shared_ptr<Object>> get_children() { return children; };
    std::shared_ptr<Object> get_parent() const { return parent.lock(); }
    void remove_child(std::string name);

    protected:

    virtual void on_ready() {};
    virtual void on_update(float delta) {};
    virtual void on_draw() {};
    virtual void on_free() {};

    std::vector<std::shared_ptr<Object>> children;
    std::weak_ptr<Object> parent;

};

#endif