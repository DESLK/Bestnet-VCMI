// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <SDL3/SDL.h>
#include <string>
#include "BestnetColorControls.h"
namespace BestnetMetal
{
// Native Metal pass is isolated from SDL's window encoder in an SDL-owned offscreen target.
class Pass
{
    SDL_Texture * source=nullptr, *output=nullptr;
    void * pipeline=nullptr;
    void * sourceNative=nullptr;
    void * sourceBuffer=nullptr;
    int sw=0,sh=0,dw=0,dh=0;
    bool failed=false;
    std::string lastError;
public:
    Pass()=default;
    Pass(const Pass&)=delete;
    Pass& operator=(const Pass&)=delete;
    ~Pass();
    void reset();
    bool prepare(SDL_Renderer*,int,int,int,int);
    SDL_Texture * frame() const { return source; }
    const std::string & error() const { return lastError; }
    bool draw(SDL_Renderer*,const BestnetColor::Controls&,bool);
};
}
