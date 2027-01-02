#pragma once

#include "silica/Color.h"

#include <vector>

// Only the host test DLL and its consumers see this stand-in. Production
// widgets only pass the opaque reference through to the renderer.
class MinecraftUIRenderContext {
public:
    enum class Kind { Fill, Gradient, Frame, PushClip, PopClip };
    struct Draw {
        Kind          kind;
        float         x, y, width, height;
        silica::Color color;
        float         radius = 0.f;
    };
    std::vector<Draw> draws;
};
