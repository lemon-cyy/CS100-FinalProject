#pragma once

#include "utils.hpp"

#include <array>
#include <memory>
#include <string>
#include <vector>

class ObjectBase;
class WorldBase;

class GameManager {
public:
    static GameManager &Instance();
    GameManager(const GameManager &) = delete;
    GameManager &operator=(const GameManager &) = delete;

    int Play(int argc, char **argv, std::shared_ptr<WorldBase> world);
    bool GetKey(KeyCode key) const;
    bool GetKeyDown(KeyCode key) const;
    bool GetKeyUp(KeyCode key) const;
    Vector2 GetMousePosition() const;
    Vector2 GetMouseDelta() const;
    float GetMouseWheel() const;
    const std::string &AssetRoot() const { return m_assetRoot; }
    const std::string &StartLevel() const { return m_level; }
    std::uint32_t Seed() const { return m_seed; }
    bool Demo() const { return m_demo; }
    bool Replay() const { return m_replay; }
    bool TraceHash() const { return m_stateHash; }
    const std::string &PlanFile() const { return m_plan; }
    void RequestExit(int code = 0) { m_exit = true; m_exitCode = code; }

private:
    friend class ObjectBase;
    GameManager() = default;
    void Register(const ObjectBase *object);
    void Unregister(const ObjectBase *object);
    void Render(const WorldBase &world) const;
    void PollInput(const Rectangle &viewport);
    void ConsumeInput();

    std::vector<const ObjectBase *> m_objects;
    static constexpr std::size_t KEY_COUNT = static_cast<std::size_t>(KeyCode::COUNT);
    std::array<bool, KEY_COUNT> m_held{}, m_pressed{}, m_released{};
    Vector2 m_mouse{}, m_delta{};
    float m_wheel = 0;
    std::string m_assetRoot, m_level, m_plan;
    std::uint32_t m_seed = DEFAULT_SEED;
    bool m_demo = false, m_replay = false, m_stateHash = false, m_exit = false;
    int m_exitCode = 0;
};
