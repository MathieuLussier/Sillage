// Compile against either revision using CombatCheck -Source. Ignore card
// order so shuffling alone never counts as a different build opportunity.
#include "Flight.cpp"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <set>
using namespace flight;
static Run hero;
int main(){
    int minimum[13],maximum[13]{};
    for(auto& m:minimum)m=256;
    for(int p=0;p<NPilots;++p){
        std::set<int> sets[13];
        for(unsigned seed=1;seed<=255;++seed){
            start(hero,{},seed,p);beginAct(hero);
            for(int l=2;l<=12;++l){
                hero.level=hero.act.offered=l;
                actHand(hero);
                int ids[]={hero.choice[0],hero.choice[1],hero.choice[2]};
                const int count=ids[0]==ids[1]?1:ids[0]==ids[2]?2:3;
                std::sort(ids,ids+count);
                int key=count;
                for(int j=0;j<count;++j)key=key*100+ids[j];
                sets[l].insert(key);
                choose(hero,(seed+l+p)%count);assert(!hero.reward);
            }
        }
        std::printf("hero %d",p);
        for(int l=2;l<=12;++l){
            const int n=int(sets[l].size());
            minimum[l]=std::min(n,minimum[l]);maximum[l]=std::max(n,maximum[l]);
            std::printf(" %d",n);
        }
        std::puts("");
    }
    for(int l=2;l<=12;++l)std::printf("L%d %d-%d\n",l,minimum[l],maximum[l]);
}
