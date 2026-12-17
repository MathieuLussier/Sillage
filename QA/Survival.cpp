// Normal Survival, full training, no gear, no external healing. Same pilot across versions.
#include "Flight.cpp"
#include <cassert>
#include <cstdio>
using namespace flight;
static Run r;
static void play(int hero,int seed,int trophy){
    startTrained(r,{(1u<<NMeta)-1,45,4},seed,hero);
    r.charm=trophy;
    int given=0,first=0,wave=0,time=0;
    for(;time<540*60&&!r.dead;++time){
        if(r.reward)choose(r,0);
        auto input=autopilot(r);
        input.skill=r.nEnemies&&r.skill.cooldown<=0&&(hero!=8||
            (r.skill.minions[0].life>0&&r.skill.minions[0].life<6));
        step(r,input);
        while(given<r.drops){
            int slot=0;
            ++given;
            if(!first&&(grade(spoils(r.seed,given,0,slot))||grade(treasure(r.seed,given,0)))){
                first=time+1;wave=r.wave;
            }
        }
    }
    assert(valid(r));
    std::printf("%d,%d,%d,%.2f,%d,%d,%d,%d,%d,%.2f\n",hero,seed,trophy,time/60.,r.wave,
        int(r.dead),r.kills,given,wave,first/60.);
}
int main(){
    std::puts("hero,seed,trophy,seconds,wave,dead,kills,rewards,rareWave,rareSecond");
    for(int hero=0;hero<NPilots;++hero)for(int seed=172;seed<180;++seed){
        play(hero,seed,0);
#ifdef SILLAGE_PATHS
        for(int t=6;t<=8;++t)play(hero,seed,t);
#endif
    }
}
