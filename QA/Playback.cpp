// Compile the actual guest renderer and simulation together without Unreal.
#include "Flight.cpp"
#include <cassert>
#include <iostream>
#include <chrono>
#include <cmath>
using namespace flight;
#include "TimelineTest.inl"

namespace playback_test {
static Playback timeline;
static State first,second;
static Run out;
static sail::Cabin cabin;

static void sample(float t){
    timeline.playAt=Playback::stamp(first)+double(t)*(Playback::stamp(second)-Playback::stamp(first));
    timeline.render(second,cabin,out,1,{},0,false,10.11);
}
static void swapStress(bool collisions){
    first=State{};second=State{};timeline.size=0;
    auto& a=first.run;
    a.nEnemies=MaxEnemies;a.nShots=MaxShots;
    // Adjacent pairs intentionally share a bucket in each lookup table.
    for(int i=0;i<a.nEnemies;++i){
        a.enemies[i].uid=collisions?100+i/2+256*(i&1):100+i;
        a.enemies[i].p.x=collisions?float(i):0;
    }
    for(int i=0;i<a.nShots;++i){
        auto& shot=a.shots[i];shot.track=(16100+(collisions?i/2+1024*(i&1):i))&16383;shot.life=1;shot.p={float(i%10),0};
    }
    second=first;
    auto& b=second.run;b.tick=3;
    for(int i=0;i<a.nEnemies;++i){
        b.enemies[i]=a.enemies[a.nEnemies-i-1];b.enemies[i].p.y=.1f;
    }
    for(int i=0;i<a.nShots;++i){
        b.shots[i]=a.shots[a.nShots-i-1];b.shots[i].life=.95f;b.shots[i].p.y=.1f;
    }
    timeline.push(first,10);timeline.push(second,10.05);
    const auto start=std::chrono::steady_clock::now();
    for(int n=0;n<400;n++)sample(.5f);
    const auto elapsed=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
    std::cout<<"400 reversed arrays, "<<MaxEnemies<<" enemies, "<<MaxShots<<" shots"<<(collisions?" (paired buckets): ":": ")<<elapsed<<" ms"<<std::endl;
    for(int i=0;i<a.nEnemies;++i)assert(std::abs(out.enemies[i].p.y-.05f)<.0001f&&out.enemies[i].p.x==a.enemies[i].p.x);
    for(int i=0;i<a.nShots;++i)assert(std::abs(out.shots[i].p.y-.05f)<.0001f&&out.shots[i].p.x==a.shots[i].p.x);
}
static void movement(){
    first=State{};second=State{};timeline.size=0;
    auto& a=first.run;
    auto& b=second.run;
    a.nEnemies=1;
    auto& unit=a.enemies[0];
    unit.uid=72;
    unit.hp=100;
    unit.clock=.4f;unit.age=2;unit.flash=.08f;
    auto& hero=first.members[0].pose;
    hero.flash=.2f;
    hero.shots=1;
    hero.reload=.3f;
    second=first;b.tick=3;
    auto& end=b.enemies[0];
    end.p={.2f,0};end.age+=.05f;end.clock=.35f;end.flash=.03f;
    second.members[0].pose.flash=.15f;
    second.members[0].pose.reload=.25f;
    timeline.push(first,10);timeline.push(second,10.05);
    sample(.25f);
    const auto& e=out.enemies[0];
    const auto& peer=cabin.party[0].pose;
    std::cout<<"Monster travel at 25%: "<<e.p.x<<" m, clock "<<e.clock<<" flash "<<e.flash<<" partner flash "<<peer.flash<<std::endl;
    assert(std::abs(e.p.x-.05f)<.0001f&&std::abs(e.clock-.3875f)<.0001f&&std::abs(e.flash-.0675f)<.0001f);
    assert(std::abs(peer.flash-.1875f)<.0001f&&std::abs(peer.reload-.2875f)<.0001f);
}
static void dodge(){
    first=State{};timeline.size=0;
    auto& ally=first.members[0].pose;
    ally.velocity={0,42};ally.dir={1,0};ally.dash=.1f;
    second=first;second.run.tick=3;
    auto& next=second.members[0].pose;
    next.p={0,2.1f};next.dir={-1,0};next.dash=.05f;
    second.run.p={4,0};second.run.dashTime=.1f;second.run.dashDir={1,0};
    timeline.push(first,10);timeline.push(second,10.05);
    sample(.25f);
    const auto& pose=cabin.party[0].pose;
    assert(std::abs(pose.p.y-.525f)<.0001f&&pose.velocity.y==42&&std::abs(pose.dash-.0875f)<.0001f);
    assert(out.p.x==4&&out.velocity.x==42&&cabin.party[1].pose.p.x==4&&cabin.party[1].pose.velocity.x==42);
    sample(.5f);
    assert(std::abs(pose.dir.x)==1&&pose.dir.y==0);
    // Last simulation tick of a dodge, followed by two resting ticks.
    next.p.y=.7f;next.dash=0;next.velocity={};
    timeline.size=0;timeline.push(first,10);timeline.push(second,10.05);
    sample(.25f);
    assert(std::abs(pose.p.y-.175f)<.0001f&&pose.velocity.y==42);
    sample(1);
    assert(pose.velocity.y==0&&pose.dash==0);
    std::cout<<"Dodge directions, stops and local prediction OK"<<std::endl;
}
static void identity(){
    first=State{};timeline.size=0;
    auto& src=first.members[0].pose;src.pilot=8;src.shots=10;
    src.skill.minions[0].life=11;
    src.skill.minions[1].life=4;
    src.skill.minions[2].life=5;
    first.run.nEnemies=2;
    for(int i=0;i<2;++i){auto& e=first.run.enemies[i];e.uid=i+1;e.age=5;}
    second=first;second.run.tick=3;
    auto& dst=second.members[0].pose;
    dst.p={.3f,0};
    dst.skill.minions[0].p={.35f,0};dst.skill.minions[0].life=4;
    dst.skill.minions[1].p={1.2f,0};dst.skill.minions[1].life=3.95f;
    dst.skill.minions[2].p={.45f,0};dst.skill.minions[2].life=4.95f;
    second.run.enemies[0].age=0;
    second.run.enemies[1].breed=3;
    for(int i=0;i<2;++i)second.run.enemies[i].p={.6f,0};
    auto blend=[](){
        timeline.size=0;timeline.push(first,10);timeline.push(second,10.05);sample(.5f);
    };
    blend();
    auto& shown=cabin.party[0].pose;
    assert(shown.skill.minions[0].p.x==0&&shown.skill.minions[1].p.x==0);
    assert(std::abs(shown.skill.minions[2].p.x-.225f)<.0001f);
    assert(out.enemies[0].p.x==0&&out.enemies[1].p.x==0);
    dst.casts=1;blend();assert(shown.skill.minions[2].p.x==0);
    dst.pilot=2;blend();assert(shown.p.x==0&&shown.pilot==8);
    dst.pilot=8;dst.shots=0;blend();assert(shown.p.x==0&&shown.shots==10);
    sample(1);assert(shown.p.x==.3f&&shown.shots==0&&shown.skill.minions[0].life==4);
    std::cout<<"Party identity, counter reset, summon replacement and uid reuse OK"<<std::endl;
}
static void telegraph(){
    first=State{};timeline.size=0;timeline.played=0;
    auto& a=first.run;
    a.nEnemies=2;
    a.enemies[0].uid=1;a.enemies[0].clock=.5f;
    a.enemies[1].uid=2;
    a.nZones=2;
    a.zones[0]={{0,0},{4,0},1,.95f,1,Beam,8};
    a.zones[1]={{0,0},{0,4},1,.82f,1,Beam,8};
    second=first;
    auto& b=second.run;b.tick=3;
    b.enemies[0].flash=.1f;b.enemies[0].action=1;b.enemies[0].clock=.2f;
    b.enemies[1].p.x=90;
    b.zones[0]=a.zones[1];b.zones[0].time-=.05f;
    b.zones[1]=a.zones[0];b.zones[1].time-=.05f;
    second.effectEnd=1;b.nFx=1;b.fx[0].kind=Impact;b.fx[0].b={2,1};
    timeline.push(first,10);timeline.push(second,10.05);
    sample(.5f);
    assert(out.enemies[0].clock==.5f&&out.enemies[0].flash==0&&out.nFx==0&&out.enemies[1].p.x==0);
    assert(std::abs(out.zones[0].time-.925f)<.0001f&&std::abs(out.zones[1].time-.795f)<.0001f);
    sample(1);
    assert(out.enemies[0].action==1&&out.enemies[0].flash==.1f&&out.nFx==1&&out.enemies[1].p.x==90);
    std::cout<<"Crossing beams, attack and impact onset, teleport OK"<<std::endl;
}
static void catchup(){
    first=State{};timeline.size=0;timeline.played=0;
    timeline.head=8; // exercise ring wrap
    auto& r=first.run;
    for(int i=0;i<5;++i){
        r.tick=i*3;first.effectEnd=i+1;
        r.nFx=i?2:1;
        r.fx[0].value=float(i?i:1);r.fx[1].value=float(i+1);
        timeline.push(first,10+i*.05);
    }
    auto show=[](){
        timeline.playAt=Playback::stamp(first);
        timeline.render(first,cabin,out,1,{},0,false,timeline.arrival);
    };
    show();
    assert(out.nFx==5);
    for(int i=0;i<5;++i)assert(out.fx[i].value==float(i+1));
    show();assert(out.nFx==0);
    r.tick+=3;r.nFx=MaxFx;first.effectEnd+=MaxFx;
    for(auto& f:r.fx)f.kind=Impact;
    timeline.push(first,10.25);
    r.tick+=3;r.nFx=1;first.effectEnd++;r.fx[0].kind=Major;
    timeline.push(first,10.30);
    show();assert(out.nFx==MaxFx&&out.fx[0].kind==Major);
    show();assert(out.nFx==0);
    std::cout<<"Overlapping effect windows, ring wrap, priority and duplicate suppression OK"<<std::endl;
}
}
int main(){
    playback_test::check();
    playback_test::swapStress(false);
    playback_test::swapStress(true);
    playback_test::movement();
    playback_test::identity();
    playback_test::dodge();
    playback_test::telegraph();
    playback_test::catchup();
}
