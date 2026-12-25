#include "GameWorld/GameWorld.hpp"
#include "Framework/LevelView.hpp"
#include "Framework/Resources.hpp"
#include "GameObject/GameObject.hpp"

#include <algorithm>
#include <cmath>
#include <raymath.h>
#include <stdexcept>
#include <utility>

namespace {
// The starter presents the authored positions. Only bodies with gameplay implemented should move.
class PreviewObject final : public GameObject {
public:
    PreviewObject(GameWorld &world, const ObjectType &type, LayerID layer, Vector2 position,
                  float angle)
        : GameObject(world, layer, PreviewBody(type, position, angle)), m_sprite(type.sprite) {}
    void Update() override {}
    bool IsDead() const override { return false; }
    void Draw() const override {
        Resources::Instance().DrawAnchored(m_sprite, Position(), Angle());
    }

private:
    static BodySpec PreviewBody(const ObjectType &type, Vector2 position, float angle) {
        auto spec = type.body;
        spec.position = position;
        spec.angle = angle;
        // Preview only. For gameplay preserve type.body.dynamic; enabled is a separate flag.
        spec.dynamic = false;
        return spec;
    }
    std::string_view m_sprite;
};
} // namespace

GameWorld::~GameWorld() { CleanUp(); }

void GameWorld::Init() {
    const auto &manager = GameManager::Instance();
    if (manager.Demo() || !manager.PlanFile().empty())
        throw std::runtime_error("replays belong to the solution");
    // Reloading the campaign invalidates placement types and sprite names.
    CleanUp();
    m_campaign.Load(manager.AssetRoot());
    const auto &id = manager.StartLevel();
    const auto &levels = m_campaign.Levels();
    if (!id.empty() && std::find(levels.begin(), levels.end(), id) == levels.end())
        throw std::runtime_error("unknown campaign level: " + id);
    Open(id.empty() ? levels.front() : id);
}

void GameWorld::Open(std::string_view id) {
    if (m_updating)
        throw std::logic_error("cannot change levels during object callbacks");
    auto next = m_campaign.Read(id); // id may refer to m_level.id.
    CleanUp();
    m_level = std::move(next);
    m_physics.Reset(m_level.gravity);
    m_camera = {{SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT / 2.0f},
                {m_level.sling.x + 150, m_level.ground - 150},
                0,
                1.58f};
    ClampCamera();
    for (const auto &entry : m_level.objects) {
        const auto layer =
            entry.type->material == BlockMaterial::PIG ? LayerID::PIG : LayerID::STRUCTURE;
        AddObject(std::make_shared<PreviewObject>(*this, *entry.type, layer, entry.position,
                                                  entry.angle));
    }
    for (std::size_t i = 0; i < m_level.birds.size(); ++i) {
        const auto &type = m_campaign.BirdType(m_level.birds[i]);
        AddObject(std::make_shared<PreviewObject>(
            *this, type, LayerID::BIRD, i == 0 ? m_level.sling : m_level.birdStarts[i], 0));
    }
}

void GameWorld::AddObject(std::shared_ptr<GameObject> object) {
    m_byBody.emplace(Physics::Key(object->Body()), object->weak_from_this());
    (m_updating ? m_pending : m_objects).push_back(std::move(object));
}

std::weak_ptr<GameObject> GameWorld::FindBody(BodyId id) const {
    const auto it = m_byBody.find(Physics::Key(id));
    return it == m_byBody.end() ? std::weak_ptr<GameObject>{} : it->second;
}

LevelStatus GameWorld::Update() {
    auto &manager = GameManager::Instance();
    if (GetKeyDown(KeyCode::ESCAPE))
        manager.RequestExit();
    if (GetKeyDown(KeyCode::F1)) {
        m_lastCheck = 1;
        const float middle = (m_level.sling.x + m_level.castle.x) / 2;
        m_camera.target.x = m_camera.target.x < middle ? m_level.castle.x : m_level.sling.x + 150;
    }
    if (GetKeyDown(KeyCode::F2))
        m_lastCheck = 2;
    if (GetKeyDown(KeyCode::F3))
        m_lastCheck = 3;
    if (GetKeyDown(KeyCode::F4))
        m_lastCheck = 4;
    const float pan = ((GetKey(KeyCode::RIGHT) ? 1 : 0) - (GetKey(KeyCode::LEFT) ? 1 : 0)) * 6;
    m_camera.target.x += pan / m_camera.zoom;
    m_camera.zoom =
        std::clamp(m_camera.zoom * std::pow(1.15f, manager.GetMouseWheel()), 0.84f, 2.95f);
    ClampCamera();
    // Use GetMouseWorldPosition() after applying this tick's camera changes.

    m_updating = true;
    m_physics.Step();
    for (const auto &impact : m_physics.Impacts()) {
        const auto a = FindBody(impact.first).lock(), b = FindBody(impact.second).lock();
        const bool liveA = a && !a->IsDead(), liveB = b && !b->IsDead();
        if (liveA)
            a->OnImpact(impact, liveB ? b.get() : nullptr);
        if (liveB)
            b->OnImpact(impact, liveA ? a.get() : nullptr);
    }
    for (const auto &object : m_objects)
        if (!object->IsDead())
            object->Update();
    m_updating = false;
    m_objects.splice(m_objects.end(), m_pending);
    m_objects.remove_if([this](const auto &object) {
        if (!object->IsDead())
            return false;
        m_byBody.erase(Physics::Key(object->Body()));
        return true;
    });
    // GameManager keeps ticking regardless of the result. Store scene state in GameWorld.
    return LevelStatus::ONGOING;
}

void GameWorld::CleanUp() {
    // GameObject destructors destroy their bodies, so release both lists before Clear().
    m_byBody.clear();
    m_pending.clear();
    m_objects.clear();
    m_physics.Clear();
    m_level = {};
    m_lastCheck = 0;
    m_updating = false;
}

void GameWorld::ClampCamera() { ClampLevelCamera(m_camera, m_level.bounds); }

void GameWorld::DrawBackground() const {
    DrawLevelBackdrop(m_level, m_camera);
    Resources::Instance().DrawAnchored("SLING_SHOT_01_BACK", m_level.sling);
}

void GameWorld::DrawForeground() const {
    BeginMode2D(m_camera);
    Resources::Instance().DrawAnchored("SLING_SHOT_01_FRONT", m_level.sling);
    EndMode2D();
    DrawRectangle(0, 0, SCREEN_WIDTH, 78, Fade({35, 35, 26, 255}, 0.82f));
    DrawText(TextFormat("CS100 HW7  |  ANGRY BIRDS STARTER  |  %s", m_level.title.c_str()), 21, 12,
             25, RAYWHITE);
    DrawText("Arrow keys to pan  /  Scroll to zoom  /  F1 to view the pigs  /  Esc to exit", 22, 46,
             17, RAYWHITE);
    if (m_lastCheck != 0)
        DrawText(TextFormat("F%d", m_lastCheck), SCREEN_WIDTH - 65, 15, 26, GOLD);
}
