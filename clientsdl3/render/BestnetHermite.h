// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "BestnetHermiteMath.h"
#include <SDL3/SDL.h>
#include <vector>
namespace BestnetHermite
{
// Separable quintic HeroesGL Hermite remapping of the linear sampler.
class Pass
{
    SDL_Texture * frame = nullptr;
    SDL_Texture * horizontal = nullptr;
    int sw = 0, sh = 0, dw = 0, dh = 0;
    std::vector<SDL_Vertex> xMesh, yMesh;
    std::vector<int> xIndices, yIndices;
    int lastLogicalW = 0, lastLogicalH = 0;
    static void quad(std::vector<SDL_Vertex> & mesh, std::vector<int> & indices, float x0, float y0, float x1, float y1,
                     float u0, float v0, float u1, float v1)
    {
        constexpr SDL_FColor white{1,1,1,1};
        SDL_Vertex a{{x0,y0},white,{u0,v0}}, b{{x1,y0},white,{u1,v0}};
        SDL_Vertex c{{x1,y1},white,{u1,v1}}, d{{x0,y1},white,{u0,v1}};
        const int offset = static_cast<int>(mesh.size());
        mesh.insert(mesh.end(), {a,b,c,d});
        indices.insert(indices.end(), {offset,offset+1,offset+2,offset,offset+2,offset+3});
    }
    static SDL_Texture * target(SDL_Renderer * r, int w, int h)
    {
        auto * t = SDL_CreateTexture(r, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET,w,h);
        if(t && (!SDL_SetTextureBlendMode(t, SDL_BLENDMODE_NONE) || !SDL_SetTextureScaleMode(t, SDL_SCALEMODE_LINEAR)))
        { SDL_DestroyTexture(t); return nullptr; }
        return t;
    }
public:
    Pass() = default;
    Pass(const Pass &) = delete;
    Pass & operator=(const Pass &) = delete;
    ~Pass() { reset(); }
    void reset()
    {
        if(frame) SDL_DestroyTexture(frame);
        if(horizontal) SDL_DestroyTexture(horizontal);
        frame = horizontal = nullptr;
        sw = sh = dw = dh = 0;
        xMesh.clear(); yMesh.clear(); xIndices.clear(); yIndices.clear();
        lastLogicalW = lastLogicalH = 0;
    }
    bool prepare(SDL_Renderer * r, int sourceW, int sourceH, int destW, int destH)
    {
        if(sourceW <= 0 || sourceH <= 0 || destW < sourceW || destH < sourceH ||
           (sourceW == destW && sourceH == destH)) return false;
        if(frame && horizontal && sw == sourceW && sh == sourceH && dw == destW && dh == destH) return true;
        reset();
        frame = target(r,sourceW,sourceH); horizontal = target(r,destW,sourceH);
        if(!frame || !horizontal) { reset(); return false; }
        sw=sourceW; sh=sourceH; dw=destW; dh=destH;
        xMesh.reserve(size_t(dw)*4); yMesh.reserve(size_t(dh)*4);
        xIndices.reserve(size_t(dw)*6); yIndices.reserve(size_t(dh)*6);
        for(int x=0;x<dw;++x)
        {
            float u = sampleUV(x,sw,dw);
            quad(xMesh,xIndices,float(x),0,float(x+1),float(sh),u,0,u,1);
        }
        for(int y=0;y<dh;++y)
        {
            float v=sampleUV(y,sh,dh);
            quad(yMesh,yIndices,0,float(y),float(dw),float(y+1),0,v,1,v);
        }
        return true;
    }
    SDL_Texture * sourceFrame() const { return frame; }
    bool draw(SDL_Renderer * r, int logicalW, int logicalH)
    {
        if(!SDL_SetRenderTarget(r,horizontal)) { SDL_SetRenderTarget(r,nullptr); return false; }
        bool ok = SDL_SetRenderLogicalPresentation(r,0,0,SDL_LOGICAL_PRESENTATION_DISABLED) &&
                  SDL_RenderGeometry(r,frame,xMesh.data(),int(xMesh.size()),xIndices.data(),int(xIndices.size()));
        if(!SDL_SetRenderTarget(r,nullptr)) return false;
        if(!ok) return false;
        if(!SDL_SetRenderDrawColor(r,0,0,0,255) || !SDL_RenderClear(r)) return false;
        if(logicalW != lastLogicalW || logicalH != lastLogicalH)
        {
            // Derive coordinates from the original stripe index, never accumulate rounding.
            for(int y=0;y<dh;++y)
            {
                auto * v = &yMesh[size_t(y)*4];
                const float y0=float(y)*logicalH/dh, y1=float(y+1)*logicalH/dh;
                v[0].position={0,y0}; v[1].position={float(logicalW),y0};
                v[2].position={float(logicalW),y1}; v[3].position={0,y1};
            }
            lastLogicalW=logicalW; lastLogicalH=logicalH;
        }
        return SDL_RenderGeometry(r,horizontal,yMesh.data(),int(yMesh.size()),yIndices.data(),int(yIndices.size()));
    }
};
}
