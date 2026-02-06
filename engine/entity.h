#pragma once


#include <optional>

#include "phys.h"
#include "render.h"
#include "../src/DisplayableObject.h"
#include "vec2.h"

class Entity : public virtual DisplayableObject {
    friend class Engine;
    template<class T>
        requires std::is_base_of_v<Entity, T>
    friend class entity_ptr;
public:
    class Engine &engine;

    explicit Entity(class Engine &engine);

    DisplayableObject *base() {
        return static_cast<DisplayableObject *>(this);
    }

    virtual ~Entity() = default;

private:
    void virtDoUpdate(int iCurrentTime) override;

    void virtDraw() override;

public:
    virtual void update(class Events &events, float deltaTime) {};

    virtual void render(RenderCtx &ctx) {};
};

/**
 * Manages freeing and removing a DisplayableObject
 */
template<class T>
    requires std::is_base_of_v<Entity, T>
class entity_ptr {
private:
    friend class Engine;
    int index = -1;
    std::vector<DisplayableObject*>* container = nullptr;
public:
    constexpr entity_ptr() = default;
    constexpr explicit entity_ptr(std::vector<DisplayableObject*>* container, int index) :
        index(index), container(container) {}

    entity_ptr(const entity_ptr&) = delete;
    entity_ptr& operator=(const entity_ptr&) = delete;
    constexpr entity_ptr& operator=(entity_ptr&& other) noexcept {
        std::swap(this->index, other.index);
        std::swap(this->container, other.container);
        return *this;
    }

    constexpr entity_ptr(entity_ptr&& other) noexcept : entity_ptr() {
        std::swap(this->index, other.index);
        std::swap(this->container, other.container);
    }

    constexpr T *operator->() {
        return dynamic_cast<T*>(container->operator[](index));
    }

    constexpr T* operator*() {
        return dynamic_cast<T*>(container->operator[](index));
    }

    constexpr bool operator==(const entity_ptr &other) {
        return index == other.index;
    }

    constexpr bool isValid() const {
        return index != -1;
    }

    constexpr ~entity_ptr() {
        if (index != -1) {
            auto ptr = **this;
            delete ptr;
            container->operator[](index) = nullptr;
        }
    }
};

