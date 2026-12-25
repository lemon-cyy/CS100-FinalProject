#pragma once

#include "Framework/GameManager.hpp"

class WorldBase {
public:
    virtual ~WorldBase() = default;
    virtual void Init() = 0;
    virtual LevelStatus Update() = 0;
    virtual void CleanUp() = 0;
    virtual void DrawBackground() const = 0;
    virtual void DrawForeground() const = 0;
    virtual Camera2D Camera() const = 0;
    virtual bool ShowObjects() const = 0;

    bool GetKey(KeyCode key) const { return GameManager::Instance().GetKey(key); }
    bool GetKeyDown(KeyCode key) const { return GameManager::Instance().GetKeyDown(key); }
    bool GetKeyUp(KeyCode key) const { return GameManager::Instance().GetKeyUp(key); }
    Vector2 GetMousePosition() const { return GameManager::Instance().GetMousePosition(); }
};
