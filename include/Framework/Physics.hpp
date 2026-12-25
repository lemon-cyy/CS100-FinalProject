#pragma once

#include "utils.hpp"

#include <box2d/box2d.h>
#include <array>
#include <vector>

inline constexpr float PIXELS_PER_METRE = 20;
using BodyId = b2BodyId;

// Course units: world positions in pixels; velocities and impulses in Box2D units.
constexpr b2Vec2 ToPhysics(Vector2 p) { return {p.x / PIXELS_PER_METRE, p.y / PIXELS_PER_METRE}; }
constexpr Vector2 ToWorld(b2Vec2 p) { return {p.x * PIXELS_PER_METRE, p.y * PIXELS_PER_METRE}; }

// Pure data exchanged at the framework boundary; contains no owning object references.
struct BodySpec {
    Vector2 position{}, size{};
    float angle = 0, density = 1, friction = 0.5f, restitution = 0.1f;
    bool dynamic = true, circle = false, bullet = false, enabled = true;
    bool bird = false;
    std::array<Vector2, B2_MAX_POLYGON_VERTICES> vertices{};
    std::size_t vertexCount = 0;
};
struct Impact {
    BodyId first{}, second{};
    Vector2 position{};
    float impulse = 0, speed = 0;
};

class Physics {
public:
    Physics() = default;
    ~Physics();
    Physics(const Physics &) = delete;
    Physics &operator=(const Physics &) = delete;

    void Reset(float gravity);
    void Clear();
    BodyId Create(const BodySpec &spec);
    void Connect(BodyId first, BodyId second, Vector2 firstPoint, Vector2 secondPoint);
    void Destroy(BodyId id);
    const std::vector<BodyId> &QueryCircle(Vector2 center, float radius);
    static std::uint64_t Key(BodyId id);
    static Vector2 Position(BodyId id);
    static Vector2 Velocity(BodyId id);
    static float Angle(BodyId id);
    static float Mass(BodyId id);
    static bool Simulated(BodyId id);
    static bool Moving(BodyId id);
    static void ApplyImpulse(BodyId id, Vector2 impulse);
    static void SetVelocity(BodyId id, Vector2 velocity);
    static void MoveTo(BodyId id, Vector2 position, float angle = 0);
    static Vector2 UnitVector(float radians);
    static void Enable(BodyId id);
    void Step();
    const std::vector<Impact> &Impacts() const { return m_impacts; }
    bool IsMoving() const;

private:
    b2WorldId m_world{};
    std::vector<Impact> m_impacts;
    std::vector<BodyId> m_nearby;
    std::vector<b2ContactData> m_contacts;
};
