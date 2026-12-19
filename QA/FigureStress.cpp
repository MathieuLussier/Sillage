// Synthetic placement only. Frame time and rendering are measured in the packaged game.
#include "CombatFigures.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <chrono>
#include <cmath>
#include <random>
using namespace flight;
static std::mt19937 engine(621);
static float rollPoint(float extent){return float(engine()%int(extent*10))*.1f;}
struct Scene {
    FigureLayout layout;
    FigureRect candidate[44*4];
    Scene(float pressure){
        layout.reserve({755,370,844,488});
        layout.reserve({0,0,495,192});
        layout.reserve({1250,0,1600,495});
        layout.reserve({0,680,430,900});
        layout.reserve({1190,690,1600,900});
        const int count=int(MaxEnemies*pressure);
        for(int j=0;j<count;++j){
            const float x=rollPoint(1600),y=rollPoint(900);
            layout.reserve({x-20,y-8,x+20,y+12});
            if(j%10==0)layout.protect({x,y},{x+rollPoint(360)-180,y+rollPoint(360)-180},9);
        }
        for(int j=0;j<int(MaxShots*pressure*.6f);++j){
            const float x=rollPoint(1600),y=rollPoint(900);
            layout.protect({x,y},{x+rollPoint(50)-25,y+rollPoint(50)-25},11);
        }
        for(int j=0;j<int(MaxZones*pressure*.34f);++j){
            V centre{rollPoint(1600),rollPoint(900)};
            layout.protect(centre,centre,40+rollPoint(70));
        }
        for(auto& item:candidate){
            const float x=rollPoint(1600),y=rollPoint(900);
            item={x-34,y-23,x+34,y+16};
        }
    }
    void check(){
        for(const auto& r:candidate){
            if(!layout.free(r))continue;
            for(int j=0;j<layout.lanes;++j){
                const auto& v=layout.paths[j];
                for(int k=0;k<=80;++k){
                    const float t=k/80.f;
                    const float x=v.a.x+t*(v.b.x-v.a.x),y=v.a.y+t*(v.b.y-v.a.y);
                    const float dx=x-std::clamp(x,r.l,r.r),dy=y-std::clamp(y,r.t,r.b);
                    assert(dx*dx+dy*dy+.01f >= v.radius*v.radius);
                }
            }
        }
    }
    int countVisible() const{
        FigureLayout work=layout;
        int n=0;
        for(int j=0;j<44&&n<18;++j)
            for(int k=0;k<4;++k){
                auto r=candidate[4*j+k];
                if(work.free(r)){work.reserve(r);++n;break;}
            }
        return n;
    }
};
int main(){
    using namespace std::chrono;
    for(float pressure:{.15f,.45f,1.f}){
        double samples[31];int seen=0;
        for(int n=0;n<31;n++){
            Scene scene(pressure);
            scene.check();
            auto begin=steady_clock::now();
            for(int i=0;i<100;++i){
                scene.candidate[i].t+=.01f;
                seen+=scene.countVisible();
            }
            samples[n]=duration<double,std::micro>(steady_clock::now()-begin).count()/100;
        }
        std::sort(samples,samples+31);
        std::printf("%d enemies, %d shots, %d zones, 44x4 positions. Median %.2f us, p95 %.2f us. Mean %.2f placements\n",
            int(MaxEnemies*pressure),int(MaxShots*pressure*.6f),int(MaxZones*pressure*.34f),samples[15],samples[29],seen/3100.);
    }
}