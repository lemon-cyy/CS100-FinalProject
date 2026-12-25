#include "Framework/LevelData.hpp"
#include "Framework/Json.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace {
constexpr std::array<std::string_view, static_cast<std::size_t>(BirdKind::COUNT)> BIRDS{
    "RedBird", "SmallBlueBird", "YellowBird", "BlackBird"};

float Number(const Json &record, std::string_view key, float fallback = 0) {
    const auto *value = record.Find(key);
    return value ? static_cast<float>(value->AsNumber()) : fallback;
}

Vector2 Location(const Json &record) {
    return {PIXELS_PER_METRE * Number(record, "x"), PIXELS_PER_METRE * Number(record, "y")};
}

Color ColorFrom(const Json &record) {
    return {static_cast<unsigned char>(record.At("r").AsInt()), static_cast<unsigned char>(record.At("g").AsInt()),
            static_cast<unsigned char>(record.At("b").AsInt()), 255};
}

BirdKind BirdFrom(std::string_view name) {
    const auto it = std::find(BIRDS.begin(), BIRDS.end(), name);
    if (it == BIRDS.end()) throw std::runtime_error("unknown bird: " + std::string(name));
    return static_cast<BirdKind>(it - BIRDS.begin());
}

BlockMaterial MaterialFrom(std::string_view name, std::string_view key) {
    if (name == "piglette") return BlockMaterial::PIG;
    if (name == "staticGround" || name == "immovable" || name == "immovableRubber" || name == "clouds")
        return BlockMaterial::GROUND;
    if (name == "decoration") return BlockMaterial::DECORATION;
    if (key == "ExtraBlockTNT") return BlockMaterial::TNT;
    if (name == "light") return BlockMaterial::GLASS;
    if (name == "rock") return BlockMaterial::STONE;
    return BlockMaterial::WOOD;
}

ObjectType ParseType(std::string_view name, const Json &data) {
    ObjectType type;
    type.sprite = data.String("sprite", {});
    type.flyingSprite = data.String("spriteFlying", {});
    type.hitSound = data.String("collisionSound", {});
    type.launchSound = data.String("launchSound", {});
    type.selectSound = data.String("selectionSound", {});
    type.specialSound = data.String("specialSound", {});
    type.damageSound = data.String("damageSound", {});
    type.destroyedSound = data.String("destroyedSound", {});
    const auto material = data.At("material").AsString();
    type.material = MaterialFrom(material, name);
    type.points = type.material == BlockMaterial::PIG ? 5000 : 500;
    type.health = std::max(1.0f, Number(data, "hp", 1));
    type.defence = Number(data, "defence", 1);
    auto &body = type.body;
    body.density = Number(data, "density", 1);
    body.friction = Number(data, "friction", 0.5f);
    body.restitution = Number(data, "restitution", 0.1f);
    body.dynamic = body.density > 0 && type.material != BlockMaterial::GROUND && type.material != BlockMaterial::DECORATION;
    const auto shape = data.At("shape").AsString();
    body.circle = shape == "circle";
    if (body.circle) {
        const float diameter = 2 * Number(data, "radius") * PIXELS_PER_METRE;
        body.size = {diameter, diameter};
    } else {
        body.size = {Number(data, "width") * PIXELS_PER_METRE, Number(data, "height") * PIXELS_PER_METRE};
        if (shape == "polygon") {
            const auto &vertices = data.At("vertices").AsArray();
            if (vertices.size() < 3 || vertices.size() > body.vertices.size())
                throw std::runtime_error("invalid polygon for " + std::string(name));
            for (const auto &vertex : vertices)
                body.vertices[body.vertexCount++] = {(Number(vertex, "x") - 0.5f) * body.size.x,
                                                      (Number(vertex, "y") - 0.5f) * body.size.y};
        }
    }
    if (const auto *damaged = data.Find("damageSprites")) {
        for (const auto &entry : damaged->AsObject()) {
            type.damagedSprites.push_back(entry.second.At("sprite").AsString());
            type.damagedThresholds.push_back(Number(entry.second, "min") * 0.01f);
        }
    } else if (const auto *collision = data.Find("spriteCollision")) {
        type.damagedSprites.push_back(collision->AsString());
    }
    if (const auto *table = data.Find("damageFactorTable")) {
        const auto &factors = table->At("damageMultiplier");
        type.damageFactors = {Number(factors, "wood", 1), Number(factors, "light", 1), Number(factors, "rock", 1),
                              Number(factors, "immovable", 1), 1, 1, 0};
    }
    return type;
}
}

void Campaign::Load(const std::string &assetRoot) {
    m_root = assetRoot;
    m_types.clear();
    m_levels.clear();
    m_overrides.clear();
    const auto definitions = Json::Load(m_root + "levels/object-definitions.json");
    for (const auto &[name, definition] : definitions.AsObject())
        m_types.emplace(name, ParseType(name, definition));
    const auto manifest = Json::Load(m_root + "levels/campaign.json");
    for (const auto &entry : manifest.At("levels").AsArray()) {
        const auto &id = entry.At("id").AsString();
        m_levels.push_back(id);
        if (const auto *replace = entry.Find("replaceBirds")) {
            auto &birds = m_overrides[id];
            for (const auto &[index, type] : replace->AsObject())
                birds.emplace_back(std::stoul(index) - 1, BirdFrom(type.AsString()));
        }
    }
    if (m_levels.empty()) throw std::runtime_error("no playable levels in assets/levels");
}

LevelData Campaign::Read(std::string_view id) const {
    const auto root = Json::Load(m_root + "levels/" + std::string(id) + ".json");
    const auto materials = Json::Load(m_root + "levels/materials.json");
    const auto &theme = materials.At("themes").At(root.At("theme").AsString());
    LevelData level;
    level.id = root.At("id").AsString();
    level.title = std::to_string(root.At("chapter").AsInt()) + '-' + std::to_string(root.At("stage").AsInt());
    level.theme = theme.At("index").AsInt();
    level.skyColor = ColorFrom(theme.At("color"));
    level.groundColor = ColorFrom(theme.At("groundColor"));
    level.sling = Location(root.At("slingshot"));
    level.ground = Number(root, "groundY") * PIXELS_PER_METRE;
    const auto &camera = root.At("camera").At("castle");
    const auto *windows = camera.Find("windows");
    const auto &frame = windows ? *windows : camera;
    level.castle = {Number(frame, "px", level.sling.x + 900), Number(frame, "py", level.ground - 200)};
    const auto &limits = root.At("starLimits").AsArray();
    level.starLimits = {limits.at(0).AsInt(), limits.at(1).AsInt()};
    for (const auto &bird : root.At("birds").AsArray()) level.birds.push_back(BirdFrom(bird.AsString()));
    if (const auto it = m_overrides.find(id); it != m_overrides.end())
        for (const auto &[index, kind] : it->second) level.birds.at(index) = kind;
    const auto &objects = root.At("objects").AsArray();
    level.objects.reserve(objects.size());
    level.birdStarts.resize(level.birds.size(), {level.sling.x - 55, level.ground - 20});
    float left = level.sling.x, right = std::max(level.castle.x, level.sling.x + 480), top = level.sling.y;
    for (const auto &entry : objects) {
        const auto &name = entry.At("type").AsString();
        const auto position = Location(entry);
        const int start = entry.Int("startNumber", 0);
        if (start > 0) {
            if (static_cast<std::size_t>(start) <= level.birdStarts.size()) level.birdStarts[start - 1] = position;
            continue;
        }
        const auto it = m_types.find(name);
        if (it == m_types.end()) throw std::runtime_error(level.id + ": unknown object type " + name);
        const auto &type = it->second;
        if (type.body.size.x <= 0 || type.body.size.y <= 0) throw std::runtime_error(level.id + ": invalid object size " + name);
        level.objects.push_back({&type, position, Number(entry, "angle") * RAD2DEG, entry.At("id").AsString()});
        if (name != "Ground") {
            left = std::min(left, position.x - type.body.size.x / 2);
            right = std::max(right, position.x + type.body.size.x / 2);
            top = std::min(top, position.y - type.body.size.y / 2);
        }
    }
    for (const auto &joint : root.At("joints").AsArray()) {
        if (joint.At("type").AsInt() != 1 || joint.At("coordType").AsInt() != 0)
            throw std::runtime_error(level.id + ": unsupported joint");
        level.joints.push_back({joint.At("end1").AsString(), joint.At("end2").AsString(),
                                {Number(joint, "x1"), Number(joint, "y1")},
                                {Number(joint, "x2"), Number(joint, "y2")}});
    }
    left -= 310;
    right += 350;
    top = std::min(top - 320, level.ground - 720);
    level.bounds = {left, top, right - left, level.ground + 220 - top};
    if (level.birds.empty()) throw std::runtime_error(level.id + ": no birds in queue");
    return level;
}

const ObjectType &Campaign::BirdType(BirdKind kind) const { return m_types.find(BIRDS.at(static_cast<std::size_t>(kind)))->second; }

Color BirdColor(BirdKind kind) {
    constexpr std::array<Color, BIRDS.size()> colors{{{218, 43, 45, 255}, {76, 174, 207, 255}, {255, 201, 32, 255},
                                                       {48, 46, 56, 255}}};
    return colors.at(static_cast<std::size_t>(kind));
}

Color MaterialColor(BlockMaterial material) {
    switch (material) {
    case BlockMaterial::WOOD: return {176, 109, 50, 255};
    case BlockMaterial::GLASS: return {125, 211, 239, 255};
    case BlockMaterial::STONE: return {124, 140, 142, 255};
    case BlockMaterial::GROUND: return {104, 122, 48, 255};
    case BlockMaterial::PIG: return {149, 212, 41, 255};
    case BlockMaterial::TNT: return {221, 81, 54, 255};
    case BlockMaterial::DECORATION: return BROWN;
    }
    return WHITE;
}
