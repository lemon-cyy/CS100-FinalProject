#pragma once

#include "Framework/Physics.hpp"

#include <array>
#include <map>
#include <string>
#include <string_view>
#include <vector>

enum class BirdKind { RED_BIRD, BLUE_BIRD, YELLOW_BIRD, BLACK_BIRD, COUNT };
enum class BlockMaterial { WOOD, GLASS, STONE, GROUND, PIG, TNT, DECORATION };

struct ObjectType {
    std::string flyingSprite, hitSound, launchSound, selectSound, specialSound, damageSound, destroyedSound;
    std::array<float, 7> damageFactors{1, 1, 1, 1, 1, 1, 1};
    std::vector<float> damagedThresholds;
    std::string sprite;
    std::vector<std::string> damagedSprites;
    BodySpec body;
    BlockMaterial material = BlockMaterial::WOOD;
    float health = 1;
    float defence = 1;
    int points = 500;
};

struct Placement {
    const ObjectType *type;
    Vector2 position;
    float angle;
    std::string id;
};

struct JointPlacement {
    std::string first, second;
    Vector2 firstAnchor, secondAnchor;
};

struct LevelData {
    std::string id, title;
    Vector2 sling{}, castle{};
    Rectangle bounds{};
    float ground = 0, gravity = 20;
    int theme = 1;
    Color skyColor{}, groundColor{};
    std::vector<Vector2> birdStarts;
    std::array<int, 2> starLimits{};
    std::vector<BirdKind> birds;
    std::vector<Placement> objects;
    std::vector<JointPlacement> joints;
};

class Campaign {
public:
    void Load(const std::string &assetRoot);
    LevelData Read(std::string_view id) const;
    const std::vector<std::string> &Levels() const { return m_levels; }
    const ObjectType &BirdType(BirdKind kind) const;

private:
    std::string m_root;
    std::vector<std::string> m_levels;
    std::map<std::string, ObjectType, std::less<>> m_types;
    std::map<std::string, std::vector<std::pair<std::size_t, BirdKind>>, std::less<>> m_overrides;
};

Color BirdColor(BirdKind kind);
Color MaterialColor(BlockMaterial material);
