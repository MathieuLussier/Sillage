// Compare the real rendering field with closestTrail, before the separate
// building masks, and exercise the presentation clock independently of UE.
#include "Flight.cpp"
#include "FenAtmosphere.h"
#include "FenShore.h"
#include <cstdio>
#include <cassert>
using namespace flight;
static Run r{};
static void verifySky(uint16_t terrain){
    r.act.terrain=terrain;
    r.act.active=true;
    int rooms=0,checks=0,fronts=0,sides=0,thunder=0;
    for(int k=1;k<=255;++k){
        r.seed=uint32_t(k)*0x52dce729u;
        r.act.plan=uint8_t(k);
        const auto& a=r.act;
        const auto& m=land(a);
        int sectorMask=0;
        auto check=[&](V v){
            MarshSample s=sampleMarsh(m,v.x,v.y);
            assert(s.blend>=0&&s.blend<=.5f&&!std::isnan(s.shore));
            if(std::abs(s.shore)>.0005f){
                bool inside=false;
                closestTrail(a,v,0,inside);
                assert((s.shore>0)==inside);
                ++checks;
            }
            assert(fenSector(a,v)==sectorOf(s.site));
        };
        for(int site=0;site<SiteCount;++site){
            V c=m.sites[site].p;
            check(c);sectorMask|=1<<fenSector(a,c);
            if(!dungeon(a,site))continue;
            ++rooms;
            assert(inMarshHall(a,m,c.x,c.y));
            if(!secretHall(a,site))continue;
            ++sides;
            V mid=chamber(a,site,1);
            auto end=hiddenRoom(a,site);
            assert(inMarshHall(a,m,end.x,end.y));
            for(int i=-3;i<=36;++i){
                V v=mid+(end-mid)*(i/32.f);
                assert(inMarshHall(a,m,v.x,v.y));
                for(float y:{-6.1f,-5.9f,-3.7f,-3.5f,-.3f,0.f,.3f,3.5f,3.7f,5.9f,6.1f}){
                    check({v.x,v.y+y});
                }
            }
        }
        for(int x=-216;x<104;x+=6)for(int y=-224;y<=224;y+=6)check({x+.326f,y+.163f});
        assert(!inMarshHall(a,m,m.sites[5].p.x,m.sites[5].p.y));
        assert(sectorMask==(1<<RegionCount)-1);
        int skyMask=0;
        int before=-1;
        for(int seconds=0;seconds<FrontSeconds*16;++seconds){
            r.seconds=seconds;
            auto sky=fenWeather(r);
            assert(sky>=0&&sky<SkyCount);
            skyMask|=1<<sky;
            if(seconds%FrontSeconds!=0)assert(sky==before);
            else{assert(sky!=before);++fronts;}
            before=sky;
            for(int tick=0;tick<60;tick+=5){
                r.tick=tick;
                auto pulse=fenThunder(r);assert(pulse>=0.f&&pulse<=1.f);
                if(sky!=Tempest)assert(!pulse);
                if(pulse>0)++thunder;
            }
        }
        assert(skyMask==(1<<SkyCount)-1);
    }
    assert(rooms==383&&sides==128);
    assert(thunder>0);
    std::printf("PASS terrain %04x, 255 maps. %d land comparisons, %d halls, %d annexes, 6 regions, %d fronts, %d rumble samples\n",unsigned(terrain),checks,rooms,sides,fronts,thunder);
}
int main(){
    for(int terrain:{0x6feb,0x6fec,0x6fed})verifySky(uint16_t(terrain));
}
