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
// Port of HeroesGL's LEV_SAT and LEV_GAMMA_A operations.
// The original shader uses equal RGB weights, not luminance weights.
// Sliders are normalized as in HeroesGL ShaderProgram::Update.
inline std::array<uint8_t,3> grade(uint8_t r,uint8_t g,uint8_t b,double saturation=0.5,double gamma=0.5)
{
    saturation=std::clamp(saturation,0.0,1.0);
    gamma=std::clamp(gamma,0.01,1.0);
    const double factor=4.0*saturation*saturation;
    const double exponent=1.0/std::pow(2.0*gamma,3.32);
    const std::array<double,3> rgb{r/255.0,g/255.0,b/255.0};
    const double mean=(rgb[0]+rgb[1]+rgb[2])/3.0;
    std::array<uint8_t,3> result{};
    for(std::size_t i=0;i<3;++i)
    {
        // Clamp before pow to avoid undefined negative-base fractional exponent.
        const double channel=std::clamp((rgb[i]-mean)*factor+mean,0.0,1.0);
        result[i]=static_cast<uint8_t>(std::lround(255.0*std::pow(channel,exponent)));
    }
    return result;
}
}
