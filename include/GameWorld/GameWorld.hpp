#pragma once

#include "Framework/LevelData.hpp"
#include "Framework/WorldBase.hpp"

#include <list>
#include <memory>
#include <string_view>
#include <unordered_map>

class GameObject;

class GameWorld final : public WorldBase {
public:
    ~GameWorld() override;
    void Init() override;
    LevelStatus Update() override;
    void CleanUp() override;
    void DrawBackground() const override;
    void DrawForeground() const override;
    Camera2D Camera() const override { return m_camera; }
    bool ShowObjects() const override { return true; }

    // Screen coordinates are logical pixels, not raw window coordinates.
    Vector2 ScreenToWorld(Vector2 point) const { return GetScreenToWorld2D(point, Camera()); }
    Vector2 WorldToScreen(Vector2 point) const { return GetWorldToScreen2D(point, Camera()); }
    Vector2 GetMouseWorldPosition() const { return ScreenToWorld(GetMousePosition()); }

    const LevelData &Level() const { return m_level; }
    Physics &PhysicsWorld() { return m_physics; }
    void AddObject(std::shared_ptr<GameObject> object);
    std::weak_ptr<GameObject> FindBody(BodyId id) const;

private:
    // Call between ticks or at the start of Update, never from an object callback.
    void Open(std::string_view id);
    void ClampCamera();

    Campaign m_campaign;
    LevelData m_level;
    Physics m_physics;
    std::list<std::shared_ptr<GameObject>> m_objects, m_pending;
    std::unordered_map<std::uint64_t, std::weak_ptr<GameObject>> m_byBody;
    Camera2D m_camera{};
    int m_lastCheck = 0;
    bool m_updating = false;
};
