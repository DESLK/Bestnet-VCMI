// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "VerokColorMath.h"
#include <array>
namespace BestnetColor
{
using Controls = std::array<int,22>;
inline Controls defaults()
{
    return {58,50,0,100,50,0,100,0,100,50,0,100,0,100,50,0,100,0,100,50,0,100};
}
inline VerokColor::Adjustment adjustment(const Controls & c)
{
    VerokColor::Adjustment a;
    a.saturation=c[0]/100.0; a.hue=c[1]/100.0;
    a.master={c[2]/100.0,c[3]/100.0,c[4]/100.0,c[5]/100.0,c[6]/100.0};
    a.rgb[0]={c[7]/100.0,c[8]/100.0,c[9]/100.0,c[10]/100.0,c[11]/100.0};
    a.rgb[1]={c[12]/100.0,c[13]/100.0,c[14]/100.0,c[15]/100.0,c[16]/100.0};
    a.rgb[2]={c[17]/100.0,c[18]/100.0,c[19]/100.0,c[20]/100.0,c[21]/100.0};
    return a;
}
}
