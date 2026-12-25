#pragma once

#include "Framework/LevelData.hpp"

// Draw inside BeginMode2D(camera), with level positions in unscaled pixels.
void DrawLevelBackdrop(const LevelData &level, const Camera2D &camera);
void ClampLevelCamera(Camera2D &camera, Rectangle bounds);
