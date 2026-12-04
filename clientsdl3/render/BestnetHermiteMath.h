// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <algorithm>
#include <cmath>
namespace BestnetHermite
{
// Map an output pixel center to the bilinear sampler's normalized UV.
inline float sampleUV(int index, int source, int destination)
{
    const double p = (index + 0.5) * source / destination - 0.5;
    const double base = std::floor(p), t = p - base;
    const double q = base + t*t*(3.0-2.0*t);
    return static_cast<float>((std::clamp(q, 0.0, double(source-1)) + 0.5) / source);
}
}
