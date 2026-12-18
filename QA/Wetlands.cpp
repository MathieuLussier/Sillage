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
    for(int x=-205;x<=82;++x)for(int y=-135;y<=135;++y)
        total+=onTrail(a,{x+.5f,y+.5f},.4f);
    return total;
}
int main(){
    start(r,profile,49,0);beginAct(r);
    int oldTotal=0,newTotal=0,vaults=0;
    double low=10,high=0;
    for(int k=1;k<=255;++k){
        r.act.plan=uint8_t(k);
        const Act& a=r.act;
        assert(wildFen(a)&&dungeon(a,7));
        Act legacy=a;
        legacy.terrain=0;
        assert(!wildFen(legacy)&&!dungeon(legacy,7));
        for(int site:{6,7})if(dungeon(a,site)){
            ++vaults;
            for(int room=0;room<2;++room){
                V p=chamber(a,site,room),q=chamber(a,site,room+1);
                assert(len2(p-q)>sq(2*5.3f));
                for(int n=0;n<=32;++n)assert(onTrail(a,p+(q-p)*(n/32.f),.4f));
            }
        }
        const int oldArea=area(legacy),newArea=area(a);
        double ratio=double(newArea)/oldArea;
        assert(ratio>2.48);
        if(ratio<low)low=ratio;
        if(ratio>high)high=ratio;
        oldTotal+=oldArea;newTotal+=newArea;
    }
    const double avg=double(newTotal)/oldTotal;
    assert(vaults==383&&avg>=2.5&&avg<=3.);
    std::printf("PASS 255 paired maps, %d dungeons. Terrain (1 m grid) %.1f -> %.1f m2, ratio %.3f (%.3f to %.3f)\n",
        vaults,oldTotal/255.,newTotal/255.,avg,low,high);
}
