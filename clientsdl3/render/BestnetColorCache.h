// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "BestnetColorMath.h"
#include "BestnetColorControls.h"
#include <vector>

namespace BestnetColor
{
// Exact RGB memoization, bounded to 2 MiB per active rendering thread.
// No approximate LUT interpolation, no alpha changes, no texture ownership.
class ColorCache
{
    static constexpr uint32_t count=1u<<18;
    struct Entry { uint32_t key=0xffffffffu, value=0; };
    std::vector<Entry> entries;
    Controls controls{};
    int profile=-1;
    VerokColor::PreparedAdjustment prepared{VerokColor::Adjustment{}};
public:
    void configure(int p,const Controls & c)
    {
        if(p==profile && c==controls) return;
        profile=p; controls=c;
        prepared=VerokColor::PreparedAdjustment(adjustment(c));
        if(entries.empty()) entries.resize(count);
        else std::fill(entries.begin(),entries.end(),Entry{});
    }
    std::array<uint8_t,3> grade(uint8_t r,uint8_t g,uint8_t b)
    {
        const uint32_t key=(uint32_t(r)<<16)|(uint32_t(g)<<8)|uint32_t(b);
        uint32_t hash=key;
        hash ^= hash >> 16; hash *= 0x7feb352du;
        hash ^= hash >> 15; hash *= 0x846ca68bu; hash ^= hash >> 16;
        auto & entry=entries[hash&(count-1)];
        if(entry.key!=key)
        {
            const auto v=profile==2 ? prepared.grade(r,g,b) : vivid(r,g,b);
            entry={key,(uint32_t(v[0])<<16)|(uint32_t(v[1])<<8)|uint32_t(v[2])};
        }
        return {uint8_t(entry.value>>16),uint8_t(entry.value>>8),uint8_t(entry.value)};
    }
};
}
