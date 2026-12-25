#include "Framework/ObjectBase.hpp"
#include "Framework/GameManager.hpp"

ObjectBase::ObjectBase(LayerID layer) : m_layer(layer) {
    GameManager::Instance().Register(this);
}

ObjectBase::~ObjectBase() {
    GameManager::Instance().Unregister(this);
}
