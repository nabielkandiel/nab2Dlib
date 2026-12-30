#include "nab2D/shapes.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <vector>

void fillRoundedRect(SDL_Renderer *renderer, const SDL_FRect &bounds,
                     float corner_radius, SDL_Color color)
{
    const float radius =
        std::min(corner_radius, std::min(bounds.w, bounds.h) * 0.5F);

    if (radius < 1.0F) {
        SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
        SDL_RenderFillRect(renderer, &bounds);
        return;
    }

    const SDL_FColor float_c{.r = static_cast<float>(color.r) / 255.F,
                             .g = static_cast<float>(color.g) / 255.F,
                             .b = static_cast<float>(color.b) / 255.F,
                             .a = static_cast<float>(color.a) / 255.F};
    constexpr int seg = 6; // arc segments per corner
    std::vector<SDL_Vertex> verts;
    std::vector<int> idx;
    // Centre vertex (index 0)
    verts.push_back({.position = {.x = bounds.x + (bounds.w * 0.5F),
                                  .y = bounds.y + (bounds.h * 0.5F)},
                     .color = float_c,
                     .tex_coord = {}});

    struct Corner
    {
        float ox, oy, a0;
    };
    const std::array<Corner, 4> corners{
        {{.ox = bounds.x + radius, .oy = bounds.y + radius, .a0 = 180.F},
         {.ox = bounds.x + bounds.w - radius,
          .oy = bounds.y + radius,
          .a0 = 270.F},
         {.ox = bounds.x + bounds.w - radius,
          .oy = bounds.y + bounds.h - radius,
          .a0 = 0.F},
         {.ox = bounds.x + radius,
          .oy = bounds.y + bounds.h - radius,
          .a0 = 90.F}}};

    for (const auto &corner : corners) {
        for (int i = 0; i <= seg; ++i) {
            const float angle =
                (corner.a0 + (90.F * static_cast<float>(i) / seg)) *
                std::numbers::pi_v<float> / 180.F;
            verts.push_back(
                {.position = {.x = corner.ox + (std::cos(angle) * radius),
                              .y = corner.oy + (std::sin(angle) * radius)},
                 .color = float_c,
                 .tex_coord = {}});
        }
    }

    const int rim = static_cast<int>(verts.size()) - 1;
    for (int i = 1; i <= rim; ++i) {
        const int next = (i % rim) + 1;
        idx.push_back(0);
        idx.push_back(i);
        idx.push_back(next);
    }
    SDL_RenderGeometry(renderer, nullptr, verts.data(),
                       static_cast<int>(verts.size()), idx.data(),
                       static_cast<int>(idx.size()));
}
