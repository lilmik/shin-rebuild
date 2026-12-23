#pragma once
#include "menu.hpp"
#include "../assets/asset_store.hpp"

namespace shin {
// evframe.app has a two-pixel border around a 360 x 248 opening.
inline void blit_story_layers(IndexedSurface& frame, AssetStore& assets,
                              const std::vector<MenuDraw>& draws) {
    const int ox = frame.origin_x, oy = frame.origin_y;
    const bool clip = frame.clip_core;
    frame.origin_x = (frame.width - 640) / 2;
    frame.origin_y = (frame.height - 480) / 2;
    frame.clip_core = false;
    frame.border_rgb.clear();
    frame.clear();
    const bool panel = !draws.empty() && draws.front().resource == "evframe.app";
    for (const auto& draw : draws) {
        const auto& image = assets.image(draw.resource);
        // Some sequences include their own border. Keep only the picture
        // so the underlying frame stays intact, including at scene changes.
        if (panel && image.width == 364 && image.height == 252)
            frame.blit(image, draw.x, draw.y, draw.color_key, 2, 2, 360, 248);
        else
            frame.blit(image, draw.x, draw.y, draw.color_key);
    }
    frame.origin_x = ox;
    frame.origin_y = oy;
    frame.clip_core = clip;
}
}
