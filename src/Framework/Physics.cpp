#include "Framework/Physics.hpp"

#include <algorithm>
#include <array>
#include <cmath>

Physics::~Physics() { Clear(); }

void Physics::Reset(float gravity) {
    Clear();
    auto config = b2DefaultWorldDef();
    config.gravity = {0, gravity};
    config.hitEventThreshold = 0.7f;
    m_world = b2CreateWorld(&config);
}

void Physics::Clear() {
    if (B2_IS_NON_NULL(m_world)) b2DestroyWorld(m_world);
    m_world = {};
    m_impacts.clear();
}

b2BodyId Physics::Create(const BodySpec &spec) {
    auto bodyDef = b2DefaultBodyDef();
    bodyDef.type = spec.dynamic ? b2_dynamicBody : b2_staticBody;
    bodyDef.position = ToPhysics(spec.position);
    bodyDef.rotation = b2MakeRot(spec.angle * DEG2RAD);
    bodyDef.isBullet = spec.bullet;
    bodyDef.isEnabled = spec.enabled;
    bodyDef.sleepThreshold = 0.10f;
    const auto body = b2CreateBody(m_world, &bodyDef);
    auto shape = b2DefaultShapeDef();
    shape.density = spec.density;
    shape.material.friction = spec.friction;
    shape.material.restitution = spec.restitution;
    shape.material.rollingResistance = 0.09f;
    shape.enableHitEvents = spec.dynamic;
    if (spec.bird) {
        constexpr std::uint64_t birdCategory = 1u << 1u;
        shape.filter.categoryBits = birdCategory;
        shape.filter.maskBits &= ~birdCategory;
    }
    const auto half = 0.5f * ToPhysics(spec.size);
    if (spec.circle) {
        const b2Circle circle{{}, half.x};
        b2CreateCircleShape(body, &shape, &circle);
    } else {
        b2Polygon polygon = b2MakeBox(half.x, half.y);
        if (spec.vertexCount != 0) {
            std::array<b2Vec2, B2_MAX_POLYGON_VERTICES> points{};
            std::transform(spec.vertices.begin(), spec.vertices.begin() + spec.vertexCount, points.begin(), ToPhysics);
            const auto hull = b2ComputeHull(points.data(), static_cast<int>(spec.vertexCount));
            polygon = b2MakePolygon(&hull, 0);
        }
        b2CreatePolygonShape(body, &shape, &polygon);
    }
    return body;
}

void Physics::Connect(BodyId first, BodyId second, Vector2 firstPoint, Vector2 secondPoint) {
    const b2Vec2 a{firstPoint.x, firstPoint.y}, b{secondPoint.x, secondPoint.y};
    auto joint = b2DefaultDistanceJointDef();
    joint.bodyIdA = first;
    joint.bodyIdB = second;
    joint.localAnchorA = b2Body_GetLocalPoint(first, a);
    joint.localAnchorB = b2Body_GetLocalPoint(second, b);
    joint.length = b2Distance(a, b);
    b2CreateDistanceJoint(m_world, &joint);
}

void Physics::Destroy(b2BodyId id) {
    b2DestroyBody(id);
}

const std::vector<BodyId> &Physics::QueryCircle(Vector2 center, float radius) {
    m_nearby.clear();
    const auto p = ToPhysics(center);
    const float r = radius / PIXELS_PER_METRE;
    struct Query { b2Vec2 center; float radiusSquared; std::vector<BodyId> &result; };
    Query query{p, r * r, m_nearby};
    const auto report = [](b2ShapeId shape, void *context) {
        auto &data = *static_cast<Query *>(context);
        const auto body = b2Shape_GetBody(shape);
        if (Simulated(body) && b2DistanceSquared(b2Body_GetPosition(body), data.center) < data.radiusSquared)
            data.result.push_back(body);
        return true;
    };
    b2World_OverlapAABB(m_world, {{p.x - r, p.y - r}, {p.x + r, p.y + r}}, b2DefaultQueryFilter(), report, &query);
    std::sort(m_nearby.begin(), m_nearby.end(), [](BodyId a, BodyId b) { return Key(a) < Key(b); });
    m_nearby.erase(std::unique(m_nearby.begin(), m_nearby.end(), [](BodyId a, BodyId b) { return B2_ID_EQUALS(a, b); }), m_nearby.end());
    return m_nearby;
}

std::uint64_t Physics::Key(BodyId id) { return b2StoreBodyId(id); }
Vector2 Physics::Position(BodyId id) { return ToWorld(b2Body_GetPosition(id)); }
Vector2 Physics::Velocity(BodyId id) {
    const auto v = b2Body_GetLinearVelocity(id);
    return {v.x, v.y};
}
float Physics::Angle(BodyId id) { return b2Rot_GetAngle(b2Body_GetRotation(id)) * RAD2DEG; }
float Physics::Mass(BodyId id) { return b2Body_GetMass(id); }
bool Physics::Simulated(BodyId id) { return b2Body_IsEnabled(id) && b2Body_GetType(id) == b2_dynamicBody; }
bool Physics::Moving(BodyId id) {
    return Simulated(id) && b2Body_IsAwake(id) &&
           (b2LengthSquared(b2Body_GetLinearVelocity(id)) > 0.45f * 0.45f || std::abs(b2Body_GetAngularVelocity(id)) > 0.35f);
}
void Physics::ApplyImpulse(BodyId id, Vector2 impulse) { b2Body_ApplyLinearImpulseToCenter(id, {impulse.x, impulse.y}, true); }
void Physics::SetVelocity(BodyId id, Vector2 velocity) { b2Body_SetLinearVelocity(id, {velocity.x, velocity.y}); }
void Physics::MoveTo(BodyId id, Vector2 position, float angle) { b2Body_SetTransform(id, ToPhysics(position), b2MakeRot(angle * DEG2RAD)); }
Vector2 Physics::UnitVector(float radians) {
    const auto rotation = b2ComputeCosSin(radians);
    return {rotation.cosine, rotation.sine};
}
void Physics::Enable(BodyId id) { b2Body_Enable(id); }

void Physics::Step() {
    b2World_Step(m_world, FIXED_STEP, 4);
    m_impacts.clear();
    const auto events = b2World_GetContactEvents(m_world);
    for (int i = 0; i < events.hitCount; ++i) {
        const auto &hit = events.hitEvents[i];
        const auto count = b2Shape_GetContactCapacity(hit.shapeIdA);
        m_contacts.resize(static_cast<std::size_t>(count));
        const auto active = b2Shape_GetContactData(hit.shapeIdA, m_contacts.data(), count);
        const auto contact = std::find_if(m_contacts.begin(), m_contacts.begin() + active, [&hit](const auto &entry) {
            return B2_ID_EQUALS(entry.shapeIdA, hit.shapeIdA) && B2_ID_EQUALS(entry.shapeIdB, hit.shapeIdB);
        });
        if (contact == m_contacts.begin() + active) continue;
        float impulse = 0;
        for (int point = 0; point < contact->manifold.pointCount; ++point) {
            const auto &p = contact->manifold.points[point];
            if (p.normalVelocity < -0.35f) impulse += p.totalNormalImpulse;
        }
        if (impulse > 0)
            m_impacts.push_back({b2Shape_GetBody(hit.shapeIdA), b2Shape_GetBody(hit.shapeIdB),
                                 ToWorld(hit.point), impulse, hit.approachSpeed});
    }
}

bool Physics::IsMoving() const {
    return b2World_GetAwakeBodyCount(m_world) > 0;
}
