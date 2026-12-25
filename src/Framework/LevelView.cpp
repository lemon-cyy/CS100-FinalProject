#include "Framework/LevelView.hpp"
#include "Framework/Resources.hpp"

#include <raymath.h>
#include <algorithm>
#include <cmath>

namespace {
void TiledRow(std::string_view sprite, float first, float last, float base) {
    auto &resources = Resources::Instance();
    const float width = resources.Size(sprite).x;
    if (width <= 0) return;
    for (float x = std::floor(first / width) * width; x < last + width; x += width)
        resources.DrawAnchored(sprite, {x, base});
}
}

void DrawLevelBackdrop(const LevelData &level, const Camera2D &camera) {
    auto &gfx = Resources::Instance();
    const auto min = GetScreenToWorld2D({0, 0}, camera);
    const auto max = GetScreenToWorld2D({SCREEN_WIDTH, SCREEN_HEIGHT}, camera);
    const float ground = level.ground;
    const auto tag = std::to_string(level.theme);
    const std::string background = "BACKGROUND_" + tag + "_LAYER_";
    const std::string foreground = "FOREGROUND_" + tag + "_LAYER_";
    DrawRectangleRec({min.x - 1, min.y - 1, max.x - min.x + 2, max.y - min.y + 2}, level.skyColor);
    // The 3 layers use the original horizontal parallax coefficients.
    for (int row = 1; row <= 3; ++row) {
        const std::string name = background + std::to_string(row);
        const auto natural = gfx.Size(name);
        if (natural.x <= 0) continue;
        const float scale = row == 3 ? 1.5f : 2.0f;
        const float width = natural.x * scale;
        const float offset = camera.target.x * (row == 1 ? 0.875f : row == 2 ? 0.5f : 0.0f);
        const float base = ground + (row == 1 ? 1.0f : row == 2 ? 0.0f : -4.0f);
        const float start = std::floor((min.x - offset) / width) * width + offset;
        for (float x = start; x < max.x + width; x += width)
            gfx.Draw(name, {x, base - natural.y * scale / 2}, Vector2Scale(natural, scale), 0, WHITE,
                     static_cast<int>(std::round((x - offset) / width)) % 2 != 0);
    }
    DrawRectangleRec({min.x - 1, ground, max.x - min.x + 2, std::max(1.0f, max.y - ground + 2)}, level.groundColor);
    TiledRow(foreground + '1', min.x, max.x, ground - 5);
    TiledRow(foreground + '2', min.x, max.x, ground);
}

void ClampLevelCamera(Camera2D &camera, Rectangle bounds) {
    const float halfWidth = SCREEN_WIDTH / (2 * camera.zoom), halfHeight = SCREEN_HEIGHT / (2 * camera.zoom);
    const auto inside = [](float value, float left, float span, float half) {
        return span > 2 * half ? std::clamp(value, left + half, left + span - half) : left + span / 2;
    };
    camera.target.x = inside(camera.target.x, bounds.x, bounds.width, halfWidth);
    camera.target.y = inside(camera.target.y, bounds.y, bounds.height, halfHeight);
}
