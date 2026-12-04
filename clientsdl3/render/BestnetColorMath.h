// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace BestnetColor
{
// sRGB code-value artistic grading, not a color-space conversion.
inline std::array<uint8_t, 3> vivid(uint8_t r, uint8_t g, uint8_t b)
{
    const double y = (0.2126*r + 0.7152*g + 0.0722*b);
    const double t = y / 255.0;
    // Small midtone lift, anchored at exact black and white.
    const double target = y + 255.0 * 0.035 * t * (1.0 - t);
    const std::array<double,3> delta{r-y,g-y,b-y};
    double sat = 1.35;
    for(double v : delta)
    {
        if(v > 0) sat = std::min(sat,(255.0-target)/v);
        else if(v < 0) sat = std::min(sat,target/(-v));
    }
    std::array<uint8_t,3> out{};
    for(size_t i=0;i<3;++i)
        out[i]=static_cast<uint8_t>(std::lround(std::clamp(target+sat*delta[i],0.0,255.0)));
    return out;
}
}
