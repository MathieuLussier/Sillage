#include "Flight.cpp"
#include "../Source/Sillage/FirstSteps.h"
#include <cstdio>
#include <cassert>
#include <memory>
int main(){
    using T=sail::FirstSteps;
    T state;
    std::uint32_t seen=0;
    auto run=std::make_unique<flight::Run>();
    auto& r=*run;
    assert(T::quiet(r)&&state.wanted(r,seen)==T::Banks);
    state.step(0,true,T::Banks,seen,false);
    assert(state.current==-1);
    state.step(1.25f,true,T::Banks,seen,false);
    assert(state.current==T::Banks);
    r.nShots=1;r.shots[0].hostile=true;
    assert(!T::quiet(r));
    assert(!state.step(1.4f,false,-1,seen,false)&&seen==0&&state.current==-1);
    r.nShots=0;r.nEnemies=1;r.enemies[0].hp=5;
    assert(!T::quiet(r));
    r.nEnemies=0;r.reward=true;
    assert(!T::quiet(r));r.reward=false;
    state.step(3,true,T::Banks,seen,false);
    state.step(4.5f,true,T::Banks,seen,false);
    assert(state.step(4.6f,true,T::Banks,seen,true)&&seen==1);
    assert(state.wanted(r,seen)==-1);
    r.act.taken=4;r.resonance.fusion=1;
    assert(state.wanted(r,seen)==T::Loot);
    state.step(6,true,T::Loot,seen,false);
    state.step(9,true,T::Loot,seen,false);
    assert(state.current==-1);
    state.step(20,true,T::Loot,seen,false);
    assert(state.current==T::Loot&&!state.step(26,true,T::Loot,seen,false));
    assert(state.step(28,true,T::Loot,seen,false)&&state.wanted(r,seen)==T::Link);
    state.startRun();assert(state.current<0&&state.next==0);
    r.act.active=true;r.act.plan=flight::CrossingPlan;r.act.terrain=flight::ExpeditionBase+1;
    for(int site:{5,8}){
        r.p=flight::land(r.act).sites[site].p;
        assert(state.wanted(r,0)==T::Hunt);
        r.act.started|=1<<site;
        assert(state.wanted(r,0)!=T::Hunt);
    }
    for(int site:{6,7}){
        r.p=flight::chamber(r.act,site,0);
        assert(state.wanted(r,1u<<T::Hunt)==T::Dungeon);
        assert(state.wanted(r,(1u<<T::Hunt)|(1u<<T::Dungeon))!=T::Dungeon);
    }
    std::printf("PASS quiet prompts, danger, dismissal, persistence, two hunts and both dungeon entrances\n");
}
