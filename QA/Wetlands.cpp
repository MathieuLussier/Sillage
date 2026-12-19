// Sample the actual collision envelope in square metres, with the same
// 40 cm clearance on both generations. Closed gates are transient obstacles.
#include "Flight.cpp"
#include <cassert>
#include <cstdio>
using namespace flight;
static Run r{};
static Profile profile{};
static int area(const Act& a){
    int total=0;
    for(int x=-210;x<=82;++x)for(int y=-224;y<=224;++y)
        total+=onTrail(a,{x+.5f,y+.5f},.4f);
    return total;
}
int main(){
    start(r,profile,49,0);beginAct(r);
    int oldTotal=0,newTotal=0,vaults=0,priorTotal=0,windingTotal=0;
    float oldWidth=0,newWidth=0;
    auto width=[](const Act& act){
        float lo=0,hi=0;
        for(const auto& l:land(act).sites){
            lo=std::min(lo,l.p.y-l.radius);hi=std::max(hi,l.p.y+l.radius);
        }
        return hi-lo;
    };
    double low=10,high=0;
    for(int k=1;k<=255;++k){
        r.act.plan=uint8_t(k);
        const Act& a=r.act;
        assert(wildFen(a)&&dungeon(a,7));
        Act legacy=a;
        legacy.terrain=0x6fea;
        assert(wildFen(legacy)&&!wideFen(legacy)&&wideFen(a));
        Act prior=a;prior.terrain=0x6feb;
        for(int i=0;i<4;++i){
            assert(land(prior).costs[i+1][i]==land(legacy).costs[i+1][i]);
            assert(land(a).costs[i+1][i]>0&&land(a).costs[i+1][i]<180);
        }
        Act winding=a;winding.terrain=0x6fec;
        assert(windingFen(winding)&&!braidedFen(winding)&&land(winding).spanCount==40&&land(prior).spanCount==34);
        assert(braidedFen(a)&&land(a).spanCount==50);
        for(int edge=40;edge<land(a).spanCount;++edge){
            const auto& span=land(a).spans[edge];
            const auto p=land(a).node[span.a];
            assert(!crossesWall(a,p,p+span.axis,.52f));
            for(int n=0;n<=60;++n)assert(onTrail(a,p+span.axis*(n/60.f),.52f));
        }
        for(auto e:land(a).roads())assert(e.inverse>0&&e.inverse<100);
        for(int site:{6,7})if(dungeon(a,site)){
            ++vaults;
            if(secretHall(a,site)){
                V sideRoom=hiddenRoom(a,site),origin=chamber(a,site,1);
                assert(len2(sideRoom-origin)>200);
                for(int step=0;step<=32;++step)assert(onTrail(a,origin+(sideRoom-origin)*(step/32.f),.4f));
            }
            for(int room=0;room<2;++room){
                V p=chamber(a,site,room),q=chamber(a,site,room+1);
                assert(len2(p-q)>sq(2*5.3f));
                for(int n=0;n<=32;++n)assert(onTrail(a,p+(q-p)*(n/32.f),.4f));
            }
        }
        const int oldArea=area(legacy),newArea=area(a),windingArea=area(winding);
        assert(newArea>windingArea&&newArea<windingArea*1.5);
        windingTotal+=windingArea;
        priorTotal+=area(prior);
        oldWidth+=width(prior);newWidth+=width(a);
        assert(width(a)>width(prior));
        double ratio=double(newArea)/oldArea;
        assert(ratio>1.25);
        if(ratio<low)low=ratio;
        if(ratio>high)high=ratio;
        oldTotal+=oldArea;newTotal+=newArea;
    }
    std::printf("PASS 9.4 to 17: playable %.1f -> %.1f m2, width %.1f -> %.1f m\n",
        priorTotal/255.,newTotal/255.,oldWidth/255.,newWidth/255.);
    const double avg=double(windingTotal)/oldTotal;
    assert(vaults==383&&avg>=1.40&&avg<=2.00);
    std::printf("PASS previous terrain %.1f m2, 10 new road segments per plan, area gain %.1f%%\n",
        windingTotal/255.,100.*(newTotal-windingTotal)/windingTotal);
    std::printf("PASS 255 paired maps, %d dungeons. Terrain (1 m grid) %.1f -> %.1f m2, ratio %.3f (%.3f to %.3f)\n",
        vaults,oldTotal/255.,newTotal/255.,double(newTotal)/oldTotal,low,high);
}
