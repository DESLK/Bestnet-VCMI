// SPDX-License-Identifier: GPL-2.0-or-later
#include "../../clientsdl3/render/BestnetColorMath.h"
#include "../../clientsdl3/render/VerokColorMath.h"
#include "../../clientsdl3/render/BestnetColorControls.h"
#include "../../clientsdl3/render/BestnetHermiteMath.h"
#include "../../clientsdl3/render/BestnetColorCache.h"
#include <cassert>
#include <iostream>
int main()
{
    using BestnetColor::vivid;
    const auto black=vivid(0,0,0), white=vivid(255,255,255);
    assert((black==std::array<uint8_t,3>{0,0,0}));
    assert((white==std::array<uint8_t,3>{255,255,255}));
    for(int n=0;n<256;++n)
    {
        auto v=vivid(n,n,n);
        assert(v[0]==v[1] && v[1]==v[2]);
        assert(v[0]>=n);
    }
    // Verok neutral sliders preserve every sampled RGB triplet exactly.
    for(int r=0;r<=255;r+=5) for(int g=0;g<=255;g+=5) for(int b=0;b<=255;b+=5)
    {
        assert((VerokColor::grade(r,g,b)==std::array<uint8_t,3>{uint8_t(r),uint8_t(g),uint8_t(b)}));
    }
    assert((VerokColor::grade(0,0,0,0.58,0.5)==std::array<uint8_t,3>{0,0,0}));
    assert((VerokColor::grade(255,255,255,0.58,0.5)==std::array<uint8_t,3>{255,255,255}));
    const auto verokGrass=VerokColor::grade(42,66,26,0.58,0.5);
    assert(verokGrass[1]-verokGrass[2]>40);
    assert(verokGrass[1]>verokGrass[0] && verokGrass[0]>verokGrass[2]);
    assert(VerokColor::grade(128,128,128,0.5,0.55)[0]>128);
    VerokColor::Adjustment adj;
    adj.hue=0;
    assert((VerokColor::grade(12,34,56,adj)==std::array<uint8_t,3>{56,12,34}));
    adj.hue=1;
    assert((VerokColor::grade(12,34,56,adj)==std::array<uint8_t,3>{34,56,12}));
    adj=VerokColor::Adjustment{};
    adj.master.inputLeft=0.25;
    adj.master.inputRight=0.75;
    assert((VerokColor::grade(0,128,255,adj)==std::array<uint8_t,3>{0,129,255}));
    adj=VerokColor::Adjustment{};
    adj.rgb[0].outputRight=0.5;
    assert((VerokColor::grade(255,255,255,adj)==std::array<uint8_t,3>{128,255,255}));
    auto controls=BestnetColor::defaults();
    assert(BestnetColor::adjustment(controls).saturation==0.58);
    controls[21]=50;
    assert(BestnetColor::adjustment(controls).rgb[2].outputRight==0.5);
    const auto grass=vivid(42,66,26);
    assert(grass[1]-grass[2]>40);
    assert(grass[1]>grass[0] && grass[0]>grass[2]);
    for(int r=0;r<=255;r+=5) for(int g=0;g<=255;g+=5) for(int b=0;b<=255;b+=5)
    {
        auto a=vivid(r,g,b);
        if(r>=g) assert(a[0]>=a[1]);
        if(g>=b) assert(a[1]>=a[2]);
        if(b>=r) assert(a[2]>=a[0]);
    }
    // At destination index 2, source 4 / destination 8 gives fractional position .75.
    // Verok's quintic remapping is .896484375 instead of cubic .84375.
    assert(std::abs(BestnetHermite::sampleUV(2,4,8) - (0.5+0.896484375)/4.0) < 1e-6);
    for(int x=0;x<128;++x)
    {
        float v=BestnetHermite::sampleUV(x,64,128);
        assert(v>=0 && v<=1);
        if(x) assert(v>=BestnetHermite::sampleUV(x-1,64,128));
    }
    // Compare optimized path byte-for-byte against the original grading function.
    for(int preset=0;preset<5;++preset)
    {
        auto c=BestnetColor::defaults();
        if(preset==1) c[0]=50;
        if(preset==2) { c[1]=23; c[4]=67; c[9]=31; }
        if(preset==3) { c[2]=15; c[3]=90; c[6]=87; c[15]=11; }
        if(preset==4) { c[1]=82; c[4]=0; c[19]=99; c[7]=30; c[8]=30; }
        const auto a=BestnetColor::adjustment(c);
        const VerokColor::PreparedAdjustment fast(a);
        for(int r=0;r<=255;r+=5) for(int g=0;g<=255;g+=5) for(int b=0;b<=255;b+=5)
            assert(fast.grade(r,g,b)==VerokColor::grade(r,g,b,a));
    }
    BestnetColor::ColorCache cache;
    for(int p : {2,1,2})
    {
        auto c=BestnetColor::defaults();
        for(int variant=0;variant<2;++variant)
        {
            c[4]=variant ? 63 : 50;
            cache.configure(p,c);
            auto a=BestnetColor::adjustment(c);
            for(int repeat=0;repeat<2;++repeat)
                for(int r=0;r<256;r+=7) for(int g=0;g<256;g+=7) for(int b=0;b<256;b+=7)
                {
                    const auto expected=p==2 ? VerokColor::grade(r,g,b,a) : vivid(r,g,b);
                    assert(cache.grade(r,g,b)==expected);
                }
        }
    }
    std::cout << "Bestnet color and Hermite mathematical checks passed\n";
}
