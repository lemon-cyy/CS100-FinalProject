#pragma once

#include "utils.hpp"

class ObjectBase {
public:
    explicit ObjectBase(LayerID layer);
    virtual ~ObjectBase();
    ObjectBase(const ObjectBase &) = delete;
    ObjectBase &operator=(const ObjectBase &) = delete;
    virtual void Update() = 0;
    virtual void Draw() const = 0;
    LayerID Layer() const { return m_layer; }

private:
    LayerID m_layer;
};
