#pragma once

#include <SDL3/SDL_pixels.h>
#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_render.h>

// radius is clamped to half of the shortest side
void fillRoundedRect(SDL_Renderer *renderer, const SDL_FRect &bounds,
                     float corner_radius, SDL_Color color);
