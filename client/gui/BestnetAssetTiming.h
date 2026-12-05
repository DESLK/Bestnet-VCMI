// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <chrono>
#include <string>
// Use only on ordinary resource loading paths, never in the real-time audio callback.
// Report individual slow operations even when they run outside the GUI frame.
namespace BestnetAssetTiming
{
using Clock=std::chrono::steady_clock;
class Scope
{
    const char * kind;
    std::string name;
    Clock::time_point start=Clock::now();
public:
    Scope(const char * k,std::string n):kind(k),name(std::move(n)){}
    ~Scope()
    {
        const double elapsed=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
        if(elapsed>=15.0)
            logGlobal->info("BESTNET ASSET kind=%s name=%s elapsed=%.2f ms",kind,name,elapsed);
    }
};
}
