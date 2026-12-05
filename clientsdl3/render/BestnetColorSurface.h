// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "BestnetColorMath.h"
#include "VerokColorMath.h"
#include "BestnetColorControls.h"
#include <SDL3/SDL.h>

namespace BestnetColor
{
// Work on a private copy only, so palette animation, color keys and source data
// remain untouched. No frame readback; cost is paid when a GPU texture is built.
inline SDL_Surface * gradedCopy(SDL_Surface * source, int profile, const Controls & controls)
{
    if(!source || SDL_GetSurfaceColorspace(source) != SDL_COLORSPACE_SRGB)
        return nullptr;
    auto * copy = SDL_ConvertSurface(source, SDL_PIXELFORMAT_RGBA32);
    if(!copy) return nullptr;
    // Never transform a still-active color key; let the upstream upload handle it.
    if(SDL_SurfaceHasColorKey(copy) || !SDL_LockSurface(copy))
    {
        SDL_DestroySurface(copy);
        return nullptr;
    }
    const VerokColor::PreparedAdjustment adjustment(BestnetColor::adjustment(controls));
    for(int y=0;y<copy->h;++y)
    {
        auto * row = static_cast<uint8_t *>(copy->pixels) + size_t(y)*copy->pitch;
        for(int x=0;x<copy->w;++x)
        {
            auto * p = row + size_t(x)*4;
            if(p[3] == 0) continue;
            const auto v = profile == 2 ? adjustment.grade(p[0],p[1],p[2]) : vivid(p[0],p[1],p[2]);
            p[0]=v[0]; p[1]=v[1]; p[2]=v[2];
        }
    }
    SDL_UnlockSurface(copy);
    return copy;
}
}
