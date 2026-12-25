#include "GameObject/GameObject.hpp"
#include "GameWorld/GameWorld.hpp"

GameObject::GameObject(GameWorld &world, LayerID layer, const BodySpec &body)
    : ObjectBase(layer), m_world(world), m_body(world.PhysicsWorld().Create(body)) {}

GameObject::~GameObject() { m_world.PhysicsWorld().Destroy(m_body); }

void GameObject::OnImpact(const Impact &, const GameObject *) {}
