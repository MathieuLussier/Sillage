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
    assert(state.current==T::Banks&&state.voiced);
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
    sail::BellVoice voice;
    voice.start(0);assert(voice.sample()==0);
    voice.start(100);float peak=0;
    for(int j=0;j<voice.Length;++j){
        const float v=std::abs(voice.sample());if(v>peak)peak=v;
    }
    assert(peak>1000&&peak<3400&&voice.sample()==0);
    std::printf("PASS guide delay, threats, interruption, priority, dismissal, persistence mask and voice peak %.0f\n",peak);
}
