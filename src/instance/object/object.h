#ifndef LOOM_OBJECT_H
#define LOOM_OBJECT_H

#include <memory>
#include <string>
#include <vector>
#include "../instance.h"

struct InputEvent;

class Object : public Instance, public std::enable_shared_from_this<Object> {
    public:

    std::string get_class_name() override { return "Object"; }

    void ready();
    void update(float dt);
    void free();
    void input(InputEvent event);

    void add_child(std::shared_ptr<Object> obj);
    std::shared_ptr<Object> get_child(std::string path) const;
    std::vector<std::shared_ptr<Object>> get_children() const;
    void remove_child(std::string path);
    std::weak_ptr<Object> get_parent() const;

    void rename(std::string name);
    const std::string& get_name() const { return name; }

    protected:

    virtual void on_ready();
    virtual void on_update(float dt);
    virtual void on_freed();
    virtual void on_input(InputEvent event);

    private:

    std::string name;
    std::vector<std::shared_ptr<Object>> children;
    std::weak_ptr<Object> parent;

};

#endif