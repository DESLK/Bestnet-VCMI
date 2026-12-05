/*
	MIT License

	Copyright (c) 2020 Oleksiy Ryabchun

	Permission is hereby granted, free of charge, to any person obtaining a copy
	of this software and associated documentation files (the "Software"), to deal
	in the Software without restriction, including without limitation the rights
	to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
	copies of the Software, and to permit persons to whom the Software is
	furnished to do so, subject to the following conditions:

	The above copyright notice and this permission notice shall be included in all
	copies or substantial portions of the Software.

	THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
	IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
	FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
	AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
	LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
	OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
	SOFTWARE.
*/

// SPDX-License-Identifier: MIT
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace VerokColor
{
struct Levels
{
    double inputLeft=0, inputRight=1, gamma=0.5, outputLeft=0, outputRight=1;
};
struct Adjustment
{
    double saturation=0.5, hue=0.5;
    std::array<Levels,3> rgb{};
    Levels master{};
};
inline double unit(double x, double fallback)
{
    return std::isfinite(x) ? std::clamp(x,0.0,1.0) : fallback;
}
inline double levels(double x,const Levels & l)
{
    const double lo=unit(l.inputLeft,0), hi=unit(l.inputRight,1);
    // Invalid ranges are treated as identity, avoiding division by zero.
    x=std::clamp(hi>lo ? (x-lo)/(hi-lo) : x,0.0,1.0);
    const double gamma=std::max(0.01,unit(l.gamma,0.5));
    const double exponent=1.0/std::pow(2.0*gamma,3.32);
    return std::clamp(std::pow(x,exponent)*(unit(l.outputRight,1)-unit(l.outputLeft,0))+unit(l.outputLeft,0),0.0,1.0);
}
inline std::array<uint8_t,3> grade(uint8_t r,uint8_t g,uint8_t b,const Adjustment & a)
{
    std::array<double,3> rgb{r/255.0,g/255.0,b/255.0};
    const auto original=rgb;
    const double hue=unit(a.hue,0.5);
    const double u=hue<0.5 ? 2*hue : 2*hue-1;
    // Port of HeroesGL LEV_HUE_L/R using its channel permutations.
    if(hue!=0.5)
        for(std::size_t i=0;i<3;++i)
        {
            const double c=original[i], gbr=original[(i+1)%3], brg=original[(i+2)%3];
            rgb[i]=hue<0.5
                ? brg+0.5*u*(c-gbr+u*(gbr-5*brg+4*c+3*u*(brg-c)))
                : c+0.5*u*(gbr-brg+u*(brg-5*c+4*gbr+3*u*(c-gbr)));
        }
    const double saturation=unit(a.saturation,0.5), factor=4*saturation*saturation;
    const double mean=(rgb[0]+rgb[1]+rgb[2])/3;
    std::array<uint8_t,3> result{};
    for(std::size_t i=0;i<3;++i)
    {
        const double channel=(rgb[i]-mean)*factor+mean;
        result[i]=static_cast<uint8_t>(std::lround(255*levels(levels(channel,a.rgb[i]),a.master)));
    }
    return result;
}
struct PreparedLevels
{
    double lo, hi, exponent, outLeft, outRight;
    explicit PreparedLevels(const Levels & l)
        : lo(unit(l.inputLeft,0)), hi(unit(l.inputRight,1)),
          exponent(1.0/std::pow(2.0*std::max(0.01,unit(l.gamma,0.5)),3.32)),
          outLeft(unit(l.outputLeft,0)), outRight(unit(l.outputRight,1)) {}
    double apply(double x) const
    {
        x=std::clamp(hi>lo ? (x-lo)/(hi-lo) : x,0.0,1.0);
        const double curved=exponent==1.0 ? x : std::pow(x,exponent);
        return std::clamp(curved*(outRight-outLeft)+outLeft,0.0,1.0);
    }
};
class PreparedAdjustment
{
    double hue, u, factor;
    std::array<PreparedLevels,3> rgbLevels;
    PreparedLevels master;
public:
    explicit PreparedAdjustment(const Adjustment & a)
        : hue(unit(a.hue,0.5)), u(hue<0.5 ? 2*hue : 2*hue-1),
          factor(4*unit(a.saturation,0.5)*unit(a.saturation,0.5)),
          rgbLevels{PreparedLevels(a.rgb[0]),PreparedLevels(a.rgb[1]),PreparedLevels(a.rgb[2])},
          master(a.master) {}
    std::array<uint8_t,3> grade(uint8_t r,uint8_t g,uint8_t b) const
    {
        std::array<double,3> rgb{r/255.0,g/255.0,b/255.0};
        const auto original=rgb;
        if(hue!=0.5)
            for(std::size_t i=0;i<3;++i)
            {
                const double c=original[i], gbr=original[(i+1)%3], brg=original[(i+2)%3];
                rgb[i]=hue<0.5
                    ? brg+0.5*u*(c-gbr+u*(gbr-5*brg+4*c+3*u*(brg-c)))
                    : c+0.5*u*(gbr-brg+u*(brg-5*c+4*gbr+3*u*(c-gbr)));
            }
        const double mean=(rgb[0]+rgb[1]+rgb[2])/3;
        std::array<uint8_t,3> result{};
        for(std::size_t i=0;i<3;++i)
        {
            const double channel=(rgb[i]-mean)*factor+mean;
            result[i]=static_cast<uint8_t>(std::lround(255*master.apply(rgbLevels[i].apply(channel))));
        }
        return result;
    }
};
inline std::array<uint8_t,3> grade(uint8_t r,uint8_t g,uint8_t b,double saturation=0.5,double gamma=0.5)
{
    Adjustment a;
    a.saturation=saturation;
    a.master.gamma=gamma;
    return grade(r,g,b,a);
}
}
