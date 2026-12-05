// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <chrono>
#include <cstdint>
#include <algorithm>
namespace BestnetProfiler
{
using Clock = std::chrono::steady_clock;
inline double ms(Clock::duration d) { return std::chrono::duration<double,std::milli>(d).count(); }
struct Frame
{
    bool active=false;
    unsigned clicks=0, hits=0, misses=0, uploads=0, destroyed=0;
    double queueMs=0, eventMs=0, gradingMs=0, textureMs=0, uploadMs=0, destructionMs=0;
    double lockMs=0, reclaimMs=0, updateMs=0, dispatchMs=0, redrawMs=0, finishMs=0;
    double composeMs=0, cursorMs=0, swapMs=0;
    Clock::time_point firstClick{};
};
inline thread_local Frame frame;
inline void begin() { frame=Frame{}; frame.active=true; }
inline void end() { frame.active=false; }
}
