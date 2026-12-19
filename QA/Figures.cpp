// Compile the same events, placement, display grouping and guest timeline.
#include "Flight.cpp"
#include "CombatFigures.h"
#include <cassert>
#include <iostream>
using namespace flight;
#include "TimelineTest.inl"

static Team squad;
static Run solo;
static sail::Readability accessOptions;
static FigureStream stream;
static VitalHistory history;
static void consume(const Run& r,int seat,float at){
    for(int i=0;i<r.nFx;++i){
        const auto& f=r.fx[i];
        assert(validNumber(f));
        stream.push(f,at,seat,accessOptions,history);
    }
}
static int entries(int seat,int uid,int family,float total,float at=0){
    float sum=0;int count=0;
    for(const auto& x:stream.entries)
        if(x.active(at)&&x.uid==uid&&x.seat==seat&&x.source==family&&x.kind==NoticeKind::Strike){sum+=x.amount;++count;}
    assert(std::abs(sum-total)<.002f);
    return count;
}
static void arrows(){
    Run& r=solo;
    r=Run{};r.nEnemies=2;
    auto& a=r.enemies[0];auto& b=r.enemies[1];
    a.uid=1;b.uid=2;a.hp=300;b.hp=11;b.p.x=.01f;
    hit(r,a,18);hit(r,a,18);hit(r,a,24,true);hit(r,b,99);
    for(int i=0;i<5;++i)hit(r,a,10,false,false,false,MinionHit);
    consume(r,0,0);
    assert(entries(0,1,PhysicalHit,60)==1);
    assert(entries(0,2,PhysicalHit,11)==1);
    assert(entries(0,1,MinionHit,50)==1);
    assert(r.dealt==121&&r.enemies[0].hp==190);
    stream={};accessOptions.numbers=3;consume(r,0,0);
    assert(entries(0,1,PhysicalHit,60)==3);
    accessOptions.numbers=2;stream={};r.nFx=0;
    for(int i=0;i<30;++i)hit(r,a,.25f,false,false,false,FlameHit);
    assert(r.nFx==1&&r.fx[0].kind==Supplement);
    consume(r,0,0);
    assert(entries(0,1,FlameHit,7.5f)==1);
    Fx invalid=r.fx[0];invalid.b.y=1.5f;assert(!validNumber(invalid));
    invalid.b.y=-1;assert(!validNumber(invalid));
    invalid.b.y=2;invalid.owner=1;assert(!validNumber(invalid));
    invalid.b.x=1;assert(validNumber(invalid));
    stream.push(invalid,0,0,accessOptions,history);
    assert(entries(1,2,FlameHit,0)==0);
    accessOptions.allyNumbers=1;
    stream.push(invalid,0,0,accessOptions,history);
    assert(entries(1,2,FlameHit,7.5f)==1);
    std::cout<<"Arrows, distinct IDs and seats, clamped overkill, minions, burn pulses, invalid metadata OK\n";
}
static void vital(){
    auto& r=solo;r=Run{};r.hp=r.maxHp=100;r.shield=4;r.wave=1;
    accessOptions={};stream={};history={};
    hurt(r,34,8,1,{0,5});heal(r,12);
    consume(r,0,0);
    assert(history.count==2&&history.record[0].heal==12);
    auto& loss=history.record[1];
    assert(loss.broken&&loss.absorbed==4&&loss.loss==30&&loss.foe==8&&loss.attack==1&&stream.direction.y==1);
    assert(r.hp==82&&r.shield==0);
    history={};stream={};accessOptions.numbers=0;accessOptions.vitalNumbers=0;
    consume(r,0,0);assert(history.count==2&&history.record[1].loss==30);
    for(const auto& line:stream.entries)assert(!line.active(0));
    int ids[4]={4,4,4,4};
    squad.begin(191,ids);squad.count=4;squad.connected=15;
    auto& w=squad.world;w.p={};w.nFx=0;
    for(auto& h:squad.heroes){h.p={};h.hp=h.maxHp-20;}
    group=&squad;
    wardCircle(w,17,11);
    group=nullptr;
    for(int i=1;i<4;++i){
        history={};stream={};accessOptions={};
        consume(w,i,0);
        assert(history.count==2&&history.record[0].heal==11&&history.record[1].shield==17);
    }
    std::cout<<"Distinct damage, absorption, heal, history with hidden numbers, four recipients OK\n";
}
static void placement(){
    FigureLayout layout;
    layout.reserve({700,400,900,530});
    layout.protect({440,320},{680,670},12);
    layout.protect({1120,480},{1120,480},72);
    assert(!layout.free({640,380,739,420}));
    assert(!layout.free({470,375,500,394}));
    assert(!layout.free({1110,540,1130,580}));
    assert(!layout.free({1410,42,1490,70}));
    assert(layout.free({720,310,800,340}));
    layout.reserve({720,310,800,340});
    assert(!layout.free({703,301,756,321}));
    std::cout<<"Projected beam, blast, HUD and overlap exclusions OK\n";
}
static void network(){
    using namespace playback_test;
    static Playback timeline;
    static State a,b;
    static Run view;
    playback_test::sail::Cabin cabin;
    auto& r=a.run;
    r.nEnemies=1; r.enemies[0].uid=31;r.enemies[0].hp=120;
    hit(r,r.enemies[0],18);a.effectEnd=1;
    b=a;b.run.tick=6;hit(b.run,b.run.enemies[0],24);b.effectEnd=2;
    timeline.push(a,10);timeline.push(b,10.1);
    stream={};history={};accessOptions={};accessOptions.allyNumbers=1;
    auto show=[&](float t){
        timeline.playAt=t;timeline.render(b,cabin,view,1,{},0,false,10.11);
        consume(view,1,t);
    };
    show(.05f);show(.05f);show(.1f);show(.1f);
    assert(entries(0,31,PhysicalHit,42,.1f)==1);
    std::cout<<"Repeated overlapping network snapshots counted once OK\n";
}
int main(){arrows();vital();placement();network();}
