// SPDX-License-Identifier: GPL-2.0-or-later
// Shader math derived from HeroesGL, MIT, Copyright (c) 2020 Oleksiy Ryabchun.
// See third_party/heroesgl/hermite.glsl for the full license.
#include "BestnetMetal.h"
#import <Metal/Metal.h>
#import <Foundation/Foundation.h>
#import <QuartzCore/CAMetalLayer.h>
#import <CoreVideo/CoreVideo.h>
#import <IOSurface/IOSurface.h>

namespace BestnetMetal
{
static const char * shader=R"MSL(
#include <metal_stdlib>
using namespace metal;
struct V { float4 position [[position]]; float2 uv; };
vertex V bestnet_vertex(uint i [[vertex_id]])
{
    float2 uv=float2((i==1)?2.0:0.0,(i==2)?2.0:0.0);
    return {float4(uv.x*2.0-1.0,1.0-uv.y*2.0,0.0,1.0),uv};
}
float bestnetApplyLevels(float x,float lo,float hi,float g,float a,float b)
{
    x=clamp(hi>lo?(x-lo)/(hi-lo):x,0.0,1.0);
    return clamp((g==1.0 ? x : pow(x,g))*(b-a)+a,0.0,1.0);
}
fragment float4 bestnet_fragment(V in [[stage_in]],texture2d<float> tex [[texture(0)]],constant float * c [[buffer(0)]])
{
    constexpr sampler samp(coord::normalized,address::clamp_to_edge,filter::linear);
    float2 uv=in.uv;
    if(c[22]>0.5)
    {
        float2 sz=float2(tex.get_width(),tex.get_height());
        float2 pos=uv*sz-0.5;
        float2 t=fract(pos);
        uv=(floor(pos)+0.5+t*t*t*(t*(t*6.0-15.0)+10.0))/sz;
    }
    float3 col=tex.sample(samp,uv).rgb;
    float hue=c[1];
    if(hue!=0.5)
    {
        float u=hue<0.5?2.0*hue:2.0*hue-1.0;
        float3 gbr=col.gbr,brg=col.brg;
        col=hue<0.5 ? brg+0.5*u*(col-gbr+u*(gbr-5.0*brg+4.0*col+3.0*u*(brg-col)))
                    : col+0.5*u*(gbr-brg+u*(brg-5.0*col+4.0*gbr+3.0*u*(col-gbr)));
    }
    float mean=dot(col,float3(1.0))/3.0;
    col=(col-mean)*(4.0*c[0]*c[0])+mean;
    for(uint i=0;i<3;++i)
    {
        uint j=7+i*5;
        col[i]=bestnetApplyLevels(col[i],c[j],c[j+1],c[j+2],c[j+3],c[j+4]);
        col[i]=bestnetApplyLevels(col[i],c[2],c[3],c[4],c[5],c[6]);
    }
    return float4(col,1.0);
}
)MSL";
// SDL 3.4.16 can import an IOSurface-backed CVPixelBuffer into a render
// target. Create a second Metal view of the same IOSurface for sampling.
// SDL's target switches commit the preceding encoder on its own Metal queue.
static SDL_Texture * sharedSource(SDL_Renderer * r,id<MTLDevice> device,int w,int h,void * & nativePtr,void * & bufferPtr)
{
    CVPixelBufferRef buffer=nullptr;
    NSDictionary * attrs=@{(__bridge NSString*)kCVPixelBufferIOSurfacePropertiesKey:@{},
                            (__bridge NSString*)kCVPixelBufferMetalCompatibilityKey:@YES};
    if(CVPixelBufferCreate(kCFAllocatorDefault,w,h,kCVPixelFormatType_32BGRA,
                           (__bridge CFDictionaryRef)attrs,&buffer)!=kCVReturnSuccess || !buffer)
        return nullptr;
    IOSurfaceRef surface=CVPixelBufferGetIOSurface(buffer);
    if(!surface) { CFRelease(buffer); return nullptr; }
    MTLTextureDescriptor * desc=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm width:w height:h mipmapped:NO];
    desc.usage=MTLTextureUsageShaderRead;
    id<MTLTexture> tex=[device newTextureWithDescriptor:desc iosurface:surface plane:0];
    if(!tex) { CFRelease(buffer); return nullptr; }
    SDL_PropertiesID props=SDL_CreateProperties();
    if(!props) { CFRelease(buffer); return nullptr; }
    const bool configured=SDL_SetNumberProperty(props,SDL_PROP_TEXTURE_CREATE_FORMAT_NUMBER,SDL_PIXELFORMAT_ARGB8888) &&
        SDL_SetNumberProperty(props,SDL_PROP_TEXTURE_CREATE_ACCESS_NUMBER,SDL_TEXTUREACCESS_TARGET) &&
        SDL_SetNumberProperty(props,SDL_PROP_TEXTURE_CREATE_WIDTH_NUMBER,w) &&
        SDL_SetNumberProperty(props,SDL_PROP_TEXTURE_CREATE_HEIGHT_NUMBER,h) &&
        SDL_SetPointerProperty(props,SDL_PROP_TEXTURE_CREATE_METAL_PIXELBUFFER_POINTER,buffer);
    SDL_Texture * result=configured ? SDL_CreateTextureWithProperties(r,props) : nullptr;
    SDL_DestroyProperties(props);
    if(!result) { CFRelease(buffer); return nullptr; }
    if(!SDL_SetTextureBlendMode(result,SDL_BLENDMODE_NONE))
    { SDL_DestroyTexture(result); CFRelease(buffer); return nullptr; }
    nativePtr=(__bridge_retained void*)tex;
    bufferPtr=buffer;
    return result;
}
static SDL_Texture * target(SDL_Renderer * r,int w,int h)
{
    auto * t=SDL_CreateTexture(r,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_TARGET,w,h);
    if(t) { SDL_SetTextureBlendMode(t,SDL_BLENDMODE_NONE); SDL_SetTextureScaleMode(t,SDL_SCALEMODE_NEAREST); }
    return t;
}
Pass::~Pass(){reset();}
void Pass::reset()
{
    if(source) SDL_DestroyTexture(source);
    if(output) SDL_DestroyTexture(output);
    if(pipeline) CFRelease(pipeline);
    if(sourceNative) CFRelease(sourceNative);
    if(sourceBuffer) CFRelease(sourceBuffer);
    source=output=nullptr; pipeline=sourceNative=sourceBuffer=nullptr; sw=sh=dw=dh=0; failed=false; lastError.clear();
}
bool Pass::prepare(SDL_Renderer * r,int w,int h,int ow,int oh)
{
    if(failed) return false;
    if(w<=0 || h<=0 || ow<=0 || oh<=0) { lastError="Invalid target dimensions"; return false; }
    if(source && output && pipeline && sw==w && sh==h && dw==ow && dh==oh) return true;
    reset();
    @autoreleasepool {
        // SDL chooses BGRA8Unorm for ARGB8888 in its SDR sRGB renderer.
        if(SDL_GetNumberProperty(SDL_GetRendererProperties(r),SDL_PROP_RENDERER_OUTPUT_COLORSPACE_NUMBER,SDL_COLORSPACE_UNKNOWN)!=SDL_COLORSPACE_SRGB)
        { failed=true; lastError="Unsupported output color space (requires SDR sRGB)"; return false; }
        CAMetalLayer * layer=(__bridge CAMetalLayer*)SDL_GetRenderMetalLayer(r);
        id<MTLDevice> device=layer.device;
        if(!device) { failed=true; lastError="No Metal device"; return false; }
        source=sharedSource(r,device,w,h,sourceNative,sourceBuffer);
        output=target(r,ow,oh);
        if(!source || !output)
        { const std::string reason=SDL_GetError(); reset(); failed=true; lastError="Shared target creation failed: "+reason; return false; }
        NSError * error=nil;
        MTLCompileOptions * opts=[[MTLCompileOptions alloc] init];
        opts.fastMathEnabled=NO;
        id<MTLLibrary> lib=[device newLibraryWithSource:[NSString stringWithUTF8String:shader] options:opts error:&error];
        if(!lib) { const char * reason=error.localizedDescription.UTF8String; const std::string detail=reason?reason:"unknown"; reset(); failed=true; lastError="Shader compilation failed: "+detail; return false; }
        MTLRenderPipelineDescriptor * desc=[[MTLRenderPipelineDescriptor alloc] init];
        desc.vertexFunction=[lib newFunctionWithName:@"bestnet_vertex"];
        desc.fragmentFunction=[lib newFunctionWithName:@"bestnet_fragment"];
        desc.colorAttachments[0].pixelFormat=MTLPixelFormatBGRA8Unorm;
        id<MTLRenderPipelineState> ps=[device newRenderPipelineStateWithDescriptor:desc error:&error];
        if(!ps) { const char * reason=error.localizedDescription.UTF8String; const std::string detail=reason?reason:"unknown"; reset(); failed=true; lastError="Pipeline creation failed: "+detail; return false; }
        pipeline=(__bridge_retained void*)ps; sw=w;sh=h;dw=ow;dh=oh;
        SDL_Log("BESTNET METAL: native final-frame pipeline ready %dx%d -> %dx%d",w,h,ow,oh);
        return true;
    }
}
bool Pass::draw(SDL_Renderer * r,const BestnetColor::Controls & controls,bool hermite)
{
    lastError="Native output target / encoder / copy failed";
    if(!pipeline || !SDL_SetRenderTarget(r,output)) return false;
    if(!SDL_SetRenderLogicalPresentation(r,0,0,SDL_LOGICAL_PRESENTATION_DISABLED) || !SDL_FlushRenderer(r))
    { SDL_SetRenderTarget(r,nullptr); return false; }
    @autoreleasepool {
        id<MTLRenderCommandEncoder> enc=(__bridge id<MTLRenderCommandEncoder>)SDL_GetRenderMetalCommandEncoder(r);
        if(!enc) { SDL_SetRenderTarget(r,nullptr); return false; }
        float values[23];
        for(unsigned i=0;i<22;++i) values[i]=std::clamp(controls[i],0,100)/100.0f;
        for(unsigned i : {4u,9u,14u,19u})
            values[i]=1.0f/std::pow(2.0f*std::max(values[i],0.01f),3.32f);
        values[22]=hermite?1.0f:0.0f;
        [enc setRenderPipelineState:(__bridge id<MTLRenderPipelineState>)pipeline];
        [enc setViewport:MTLViewport{0,0,double(dw),double(dh),0,1}];
        [enc setScissorRect:MTLScissorRect{0,0,NSUInteger(dw),NSUInteger(dh)}];
        [enc setCullMode:MTLCullModeNone];
        [enc setFragmentTexture:(__bridge id<MTLTexture>)sourceNative atIndex:0];
        [enc setFragmentBytes:values length:sizeof(values) atIndex:0];
        [enc drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
        // SDL owns the encoder and command buffer. Never end/commit them ourselves.
        if(!SDL_FlushRenderer(r)) { SDL_SetRenderTarget(r,nullptr); return false; }
    }
    if(!SDL_SetRenderTarget(r,nullptr)) return false;
    SDL_SetRenderDrawColor(r,0,0,0,255);
    return SDL_RenderClear(r) && SDL_RenderTexture(r,output,nullptr,nullptr);
}
}
