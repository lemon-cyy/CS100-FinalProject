#pragma once

#include "Framework/ObjectBase.hpp"
#include "Framework/Physics.hpp"

#include <memory>

class GameWorld;

class GameObject : public ObjectBase, public std::enable_shared_from_this<GameObject> {
public:
    GameObject(GameWorld &world, LayerID layer, const BodySpec &body);
    ~GameObject() override;
    virtual bool IsDead() const = 0;

    BodyId Body() const { return m_body; }
    Vector2 Position() const { return Physics::Position(m_body); }
    Vector2 Velocity() const { return Physics::Velocity(m_body); }
    float Angle() const { return Physics::Angle(m_body); }
    float Mass() const { return Physics::Mass(m_body); }
    void MoveTo(Vector2 position) { Physics::MoveTo(m_body, position); }
    void SetVelocity(Vector2 velocity) { Physics::SetVelocity(m_body, velocity); }
    void ApplyImpulse(Vector2 impulse) { Physics::ApplyImpulse(m_body, impulse); }
    // Re-enable a body created with enabled = false; this does not make a static body dynamic.
    void EnablePhysics() { Physics::Enable(m_body); }
    virtual void OnImpact(const Impact &impact, const GameObject *other);

protected:
    GameWorld &m_world;

private:
    BodyId m_body;
};
