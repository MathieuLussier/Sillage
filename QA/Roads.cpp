// Exercise the real encounter code without overfilling other branches.
#include "Flight.cpp"
#include <cassert>
#include <cstdio>
using namespace flight;
static Run r{};
static Profile profile{};
int main(){
    int seen[3]{};
    for(int k=1;k<=255;++k){
        start(r,profile,234,2);beginAct(r);r.act.plan=uint8_t(k);
        int eligible=0;
        for(int route=0;route<10;++route){
            const int kind=roadside(r.act,route);
            if(kind<0)continue;
            ++eligible;
            const auto& e=land(r.act).spans[route*3+1];
            V aim=normal(e.axis);
            const auto p=roadsidePoint(r.act,route);
            assert(onTrail(r.act,p,.45f));
            // Use a fresh approach. The same road must stay consumed after
            // the actors have moved on, even when the direction is reversed.
            r.act.beat[5]=15;
            r.nEnemies=r.nZones=r.nFx=0;
            r.p=constrainRoom(r,p-aim*9,.4f);
            r.velocity=aim*6;
            ambushRoad(r);
            assert(r.act.beat[5]&roadsideFlag(route));
            assert(r.nEnemies>0);
            for(int i=0;i<r.nEnemies;++i){
                assert(onTrail(r.act,r.enemies[i].p,.2f));
                assert(len2(r.enemies[i].p-r.p)>sq(4.8f));
            }
            assert((r.act.beat[5]&15)==15&&valid(r));
            const auto flags=r.act.beat[5];
            ambushRoad(r);
            assert(flags==r.act.beat[5]);
            r.nEnemies=r.nZones=0;
            r.p=constrainRoom(r,p+aim*9,.4f);r.velocity=aim*-6;
            ambushRoad(r);
            assert(r.act.beat[5]&roadsideFlag(route));
            ++seen[kind];
        }
        assert(eligible==7);
    }
    std::printf("PASS 255 plans, 7 ambush sites per plan. Shrine %d, crossfire %d, wolves %d. No overlap with brazier flags.\n",
        seen[0],seen[1],seen[2]);
}
