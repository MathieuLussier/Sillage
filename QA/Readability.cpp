#include "Readability.h"
#include "CombatFigures.h"
#include <cassert>
#include <cstdio>
#include <cstring>

int main(){
    using sail::Readability;
    Readability p;
    assert(p.valid()&&p.figureStyle==2&&p.profile()==1&&p.hudScale()==1.f&&p.numberScale()==1.f&&p.textScale()==1.f);
    for(unsigned flags=0;flags<16;++flags){
        auto v=Readability::migrate(flags);
        assert(v.valid()&&v.figureStyle==2&&!v.allyNumbers&&bool(v.numbers)==!(flags&8)&&bool(v.dps)==!(flags&8));
        assert(bool(v.vitalNumbers)==!(flags&8));
    }
    p.guideSeen=0xa188u;p.guide=0;p.legacyVolume=13;p.text=2;p.cursor=2;p.cursorContrast=1;
    p.reducedMotion=p.reducedFlash=p.contrast=1;p.palette=1;p.figureStyle=0;
    for(int i=0;i<3;++i){
        p.apply(i);
        assert(p.valid()&&p.profile()==i&&p.numbers==i+1);
        assert(p.guideSeen==0xa188u&&!p.guide&&p.legacyVolume==13&&p.figureStyle==0&&p.textScale()>1.f);
        assert(p.reducedFlash&&p.reducedMotion&&p.cursorScale()>1.f&&p.contrast&&p.palette==1&&p.cursorContrast);
        p.dps^=1;
        assert(p.profile()==-1&&p.numbers==i+1);
    }
    auto baseline=p;p.apply(-1);p.apply(3);assert(!std::memcmp(&p,&baseline,sizeof p));
    for(int i=0;i<4;++i){
        p.palette=std::uint8_t(i);
        assert(p.dangerColor()!=p.warningColor());
        for(int x=0;x<4;++x)for(int y=0;y<x;++y)
            assert(p.teamColor(x)!=p.teamColor(y));
    }
    p.legacyVolume=101;assert(!p.valid());p.legacyVolume=100;
    p.figureStyle=3;assert(!p.valid());p.figureStyle=2;
    for(unsigned i=4;i<sizeof p;++i){
        auto damaged=p;reinterpret_cast<unsigned char*>(&damaged)[i]=255;
        assert(!damaged.valid());
    }
    // Third-person camera above and behind. A servant on the ray obstructs the
    // feet. A servant the same distance on the opposite side stays visible.
    assert(Readability::coversPlayer(-1,0,-18,0,26,false));
    assert(!Readability::coversPlayer(1,0,-18,0,26,false));
    assert(!Readability::coversPlayer(-1,.66f,-18,0,26,false));
    assert(Readability::coversPlayer(-1,.66f,-18,0,26,true));
    assert(!Readability::coversPlayer(-1,1,-18,0,26,true));
    assert(!Readability::coversPlayer(-1,0,-18,0,0,false));
    assert(!Readability::coversPlayer(-5,0,-18,0,26,false));
    // The local camera protects the viewer from both friendly and own
    // rock bursts. Never flatten an entire row or the far side.
    assert(Readability::rubbleScale(-1,0,-18,0,26)==.14f);
    assert(Readability::rubbleScale(0,-1,0,-18,26)==.14f);
    assert(Readability::rubbleScale(1.5f,0,-18,0,26)==1.f);
    assert(Readability::rubbleScale(-1,0,-18,0,0)==1.f);
    float height=0;
    for(int j=0;j<=500;++j){
        const float side=j*.01f;
        const auto rock=Readability::rubbleScale(-1,side,-18,0,26);
        assert(rock>=.14f&&rock>=height&&rock<=1);
        assert(rock==Readability::rubbleScale(side,1,0,18,26));
        if(j>0)assert(rock-height<.025f);
        height=rock;
    }
    // A distant warning never costs a player their name. A close warning
    // or an incoming shot takes precedence, even when numbers are hidden.
    flight::FigureLayout space;
    flight::FigureRect name{600,303,764,340};
    space.protect({100,200},{200,350},30);
    space.protect({560,260},{870,260},26);
    assert(space.free(name));
    space.protect({640,380},{658,349},10);
    assert(!space.free(name));
    space.lanes=0;
    space.protect({550,311},{900,340},15);
    assert(!space.free(name));
    puts("PASS 16 legacy masks and style C, independent display profiles, settings integrity, four palettes, occlusion hysteresis and caption exclusions");
}
