// Sample the regular schedule with real selections, no reroll and no
// discovery. Isolate offers from the movement and combat of OmegaRuns.
#include "Flight.cpp"
#include <cassert>
#include <cstdio>
using namespace flight;
#include "HandsFree.inl"

static Run run;
int main(){
    constexpr int seeds=2048;
    std::puts("Hero   normal L2empty empty multi usableArt emptyIfLearned L3/7empty L5empty L9empty");
    for(int h=0;h<NPilots;++h){
        int normal=0,first=0,empty=0,multi=0,anyArt=0,afterArt=0,passive=0,call=0,evolution=0;
        Run& r=run;
        for(int seed=1;seed<=seeds;++seed){
            start(r,{},seed,h);beginAct(r);
            bool learned=false;
            for(int level=2;level<=9;++level){
                r.level=r.act.offered=level;
                actHand(r);
                int available=0,arts=0;
                for(int id:r.choice)if(freeScore(r,id)){
                    ++available;
                    if(r.gift==Normal&&classArt(id))++arts;
                }
                if(r.gift==Normal){
                    ++normal;
                    first+=level==2&&!available;
                    empty+=!available;
                    multi+=available>=2;
                    anyArt+=arts>0;
                    afterArt+=learned&&!available;
                }else if(!available){
                    passive+=r.gift==Attunement;
                    call+=r.gift==Calling;
                    evolution+=r.gift==Evolution;
                }
                int pick=freeBest(r);
                if(!available)pick=(seed+level)%3;
                learned|=r.gift==Normal&&classArt(r.choice[pick])&&available;
                choose(r,pick);
                assert(!r.reward);
            }
        }
        assert(normal==seeds*4);
        std::printf("H%d %d %d %d %d %d %d %d %d %d\n",h,normal,first,empty,multi,anyArt,afterArt,passive,call,evolution);
    }
}
