// Compile the actual guest renderer and simulation together without Unreal.
#include "Flight.cpp"
#include "BestiaryAudio.h"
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
static sillage::contact::GuestContacts contacts;
static auto& retired=contacts.retired;

static void sample(float t){
    timeline.playAt=Playback::stamp(first)+double(t)*(Playback::stamp(second)-Playback::stamp(first));
    timeline.render(second,cabin,out,1,{},0,false,10.11,&contacts);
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
    for(int i=0;i<2;++i){auto& e=first.run.enemies[i];e.uid=i+1;e.age=5;e.hp=100;}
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
    // The old snapshot still owns both impacts until playback crosses the
    // replacement. Neither a younger body nor a new breed inherits the kick.
    sillage::contact::Response body[2];
    for(int i=0;i<2;++i){
        body[i].start({Critical,{}, {0,float(i+1)}, {1,0},20},1);
        assert(body[i].advance(out.enemies[i],Dt,false)>0);
    }
    dst.casts=1;blend();assert(shown.skill.minions[2].p.x==0);
    dst.pilot=2;blend();assert(shown.p.x==0&&shown.pilot==8);
    dst.pilot=8;dst.shots=0;blend();assert(shown.p.x==0&&shown.shots==10);
    sample(1);assert(shown.p.x==.3f&&shown.shots==0&&shown.skill.minions[0].life==4);
    const float younger=body[0].advance(out.enemies[0],Dt,false);
    const float breed=body[1].advance(out.enemies[1],Dt,false);
    std::cout<<"Inherited response after age reset: "<<younger<<", breed change: "<<breed<<std::endl;
    assert(younger==0&&breed==0&&!body[0].uid&&!body[1].uid);
    for(int i=0;i<2;++i){
        sillage::contact::Response next;
        next.observe(first.run.enemies[i]);
        assert(next.start({Critical,{}, {0,float(i+1)}, {1,0},20},1));
        assert(next.observe(out.enemies[i]));
        assert(next.start({Impact,{}, {1,float(i+1)}, {-1,0},5},.38f));
        assert(next.advance(out.enemies[i],Dt,false)>0&&next.axis.x==-1&&next.age==Dt);
    }
    std::cout<<"Party identity, counter reset, summon replacement and uid reuse OK"<<std::endl;
}
static void skippedLife(){
    // Two snapshots crossed without a render. Only one replacement was hit.
    first=State{};timeline.size=0;timeline.played=0;
    auto& a=first.run;
    a.nEnemies=a.nFx=first.effectEnd=4;
    for(int i=0;i<4;++i){
        auto& e=a.enemies[i];e.uid=i+1;e.age=5;e.hp=100;
        a.fx[i]={Critical,{}, {0,float(i+1)}, {1,0},20};
        a.fx[i].owner=0;
    }
    second=first;second.run.tick=3;
    second.run.enemies[0].age=0;second.run.enemies[1].breed=3;
    second.run.enemies[2].age+=Dt;
    --second.run.nEnemies; // UID 4's mark may finish where it was recorded.
    second.run.nFx=1;second.effectEnd=5;
    auto& f=second.run.fx[0];
    f={Impact,{}, {1,1}, {-1,0},5};f.owner=1;f.family=MinionHit;
    timeline.push(first,10);timeline.push(second,10.05);
    sample(1);
    assert(out.nFx==5); // Keep the original events for sound and numbers.
    assert(retired[0]&&retired[1]&&!retired[2]&&!retired[3]&&!retired[4]);
    sillage::contact::Response bodies[4];
    for(int i=0;i<3;++i)bodies[i].observe(out.enemies[i]);
    for(int j=0;j<out.nFx;++j){
        if(retired[j])continue;
        const auto& hit=out.fx[j];
        bodies[sillage::contact::victim(hit)-1].start(hit,1,0);
    }
    std::cout<<"Crossed snapshots: first axis "<<bodies[0].axis.x<<", quiet uid "<<bodies[1].uid<<std::endl;
    assert(bodies[0].advance(out.enemies[0],Dt,false)>0&&bodies[0].axis.x==-1&&!bodies[1].uid);
    assert(bodies[2].advance(out.enemies[2],Dt,false)>0&&bodies[2].axis.x==1);
    sample(1);assert(!out.nFx);

    // A full queue can reuse the first retired slot for a warning or death.
    // Reorder and collide two UIDs in the playback index at the same time.
    timeline.size=0;timeline.head=9;timeline.played=0;
    a.nEnemies=2;a.enemies[1].uid=257;
    a.nFx=MaxFx;first.effectEnd=MaxFx;
    for(int j=0;j<MaxFx;++j)a.fx[j]={Impact,{},{0,j%2?257.f:1.f},{0,1},20};
    second=first;second.run.tick=3;
    second.run.enemies[0]=a.enemies[1];
    second.run.enemies[1]=a.enemies[0];second.run.enemies[1].type=2;
    second.run.nFx=1;second.effectEnd=MaxFx+1;second.run.fx[0]={Major};
    timeline.push(first,10);timeline.push(second,10.05);
    sample(1);
    assert(out.nFx==MaxFx&&out.fx[0].kind==Major&&!retired[0]);
    for(int j=1;j<MaxFx;++j)assert(retired[j]==(j%2==0));
}
// A was already drawn. Its strong contact lives in the stage, outside the
// effect window that Playback will collect while crossing B and C.
enum class Break { Younger, Absent, Breed, Flush, SameTick, Epoch, HitAtB };
static void priorDraw(Break change,bool quiet){
    first=State{};timeline.size=0;timeline.head=9;timeline.played=0;
    auto& a=first.run;
    a.nEnemies=a.nFx=first.effectEnd=2;
    for(int i=0;i<2;++i){
        auto& e=a.enemies[i];e.uid=1+i*256;e.age=2*Dt;e.hp=100;
        a.fx[i]={Critical,{}, {1,float(e.uid)}, {1,0},20};
        a.fx[i].owner=1;
    }
    second=first;
    timeline.push(first,10);sample(0);
    assert(out.nFx==2);
    sillage::contact::Response target,neighbor;
    assert(target.start(out.fx[0],1,cabin.seat)&&neighbor.start(out.fx[1],1,cabin.seat));
    assert(target.advance(out.enemies[0],Dt,false)>0&&neighbor.advance(out.enemies[1],Dt,false)>0);

    auto& r=second.run;
    const bool absent=change==Break::Absent;
    const bool breed=change==Break::Breed||change==Break::Flush;
    const bool epoch=change==Break::Epoch;
    const bool pending=breed&&!quiet;
    auto weakPair=[&](){
        for(int uid:{257,1}){
            auto& f=r.fx[r.nFx++];f={Impact,{}, {0,float(uid)}, {-1,0},5};
            f.owner=0;f.family=MinionHit;
            ++second.effectEnd;
        }
    };
    r.tick=3;r.nFx=0;
    if(absent){r.nEnemies=1;r.enemies[0]=a.enemies[1];}
    else if(breed)r.enemies[0].breed=3;
    else if(!epoch)r.enemies[0].age=0;
    // A new critical from B also appears in C's overlapping effect window.
    if(pending){r.nFx=1;second.effectEnd=3;}
    // A strike on the new life at B is still valid at C.
    if(change==Break::HitAtB)weakPair();
    timeline.push(second,10.05);
    if(epoch){timeline.size=0;timeline.played=0;second.effectEnd=0;}
    if(change==Break::Flush)second.online=7; // third seat joins; the observing guest stays
    r.tick=change==Break::SameTick?3:6;
    r.nEnemies=2;r.enemies[0]=a.enemies[1];r.enemies[1]=a.enemies[0];
    r.enemies[1].age=3*Dt;r.enemies[1].p.y=1;
    if(!quiet&&change!=Break::HitAtB)weakPair();
    timeline.push(second,10.10);
    if(change!=Break::Flush&&!epoch){
        sample(.25f);
        assert(out.tick==0&&!out.nFx&&!contacts.hasReplacements&&target.advance(out.enemies[0],Dt,false)>0);
        // Replacing the future sample at the same tick must not make A
        // start moving towards C when B already broke the link.
        if(change==Break::SameTick)std::cout<<"Before C: A.y "<<out.enemies[0].p.y<<std::endl;
        assert(out.enemies[0].p.y==0);
    }else assert(timeline.size==1); // history was discarded, not traversed
    sample(1);
    assert(out.tick==r.tick&&out.nFx==r.nFx&&contacts.hasReplacements);
    assert(contacts.replaced[1]&&contacts.replaced[0]==epoch);
    neighbor.observe(out.enemies[0],contacts.replaced[0]);
    target.observe(out.enemies[1],contacts.replaced[1]);
    assert(!target.uid&&target.rank<0);
    if(!quiet){
        if(pending)assert(retired[0]&&out.fx[0].kind==Critical&&out.fx[0].value==20);
        const int hit=pending?1:0;
        assert(!retired[hit]&&!retired[hit+1]);
        assert(neighbor.start(out.fx[hit],.38f,cabin.seat)==epoch);
        assert(target.start(out.fx[hit+1],.38f,cabin.seat));
        assert(target.advance(out.enemies[1],Dt,false)>0&&target.axis.x==-1);
    }else assert(!target.advance(out.enemies[1],Dt,false));
    if(!epoch)assert(neighbor.advance(out.enemies[0],Dt,false)>0&&neighbor.axis.x==1&&neighbor.age==2*Dt);
    sample(1);
    assert(!out.nFx&&!contacts.hasReplacements&&!contacts.replaced[0]&&!contacts.replaced[1]);
    if(!quiet)assert(target.advance(out.enemies[1],Dt,false)>0&&target.age==2*Dt);
    const char* names[]={"age","missing","breed","flush","same tick","epoch","hit at B"};
    std::cout<<"Prior draw A -> B -> C: "<<names[int(change)]<<", quiet "<<quiet
             <<", axis "<<target.axis.x<<", neighbor "<<neighbor.axis.x<<", pending "<<pending<<std::endl;
}
static void overwrittenHistory(){
    // Fill the ring until both A and B are gone. The first UID changed at B,
    // the second just after the volley. Only the second's effects are stale.
    first=State{};
    auto& a=first.run;
    a.nEnemies=MaxEnemies;
    for(int i=0;i<MaxEnemies;++i){
        auto& e=a.enemies[i];e.uid=1+i/2+256*(i&1);e.age=2*Dt;
    }
    const auto start=std::chrono::steady_clock::now();
    for(int trial=0;trial<100;++trial){
        timeline.size=0;timeline.played=0;second=first;
        timeline.push(first,10);sample(0);
        auto& r=second.run;
        for(int n=1;n<=11;++n){
            r.tick=n*3;
            r.enemies[0].age=n==1?0:3*Dt;
            if(n==10){
                r.nFx=second.effectEnd=MaxFx;
                for(int i=0;i<MaxFx;++i)r.fx[i]={Impact,{},{0,i%2?257.f:1.f},{1,0},5};
            }
            if(n==11)r.enemies[1].breed=3;
            timeline.push(second,10+n*.05);
        }
        sample(1);
        assert(out.nFx==MaxFx&&contacts.hasReplacements);
        for(int i=0;i<MaxEnemies;++i)assert(contacts.replaced[i]==(i<2));
        for(int i=0;i<MaxFx;++i)assert(retired[i]==(i%2!=0));
        sample(1);assert(!out.nFx&&!contacts.hasReplacements);
    }
    const auto elapsed=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
    std::cout<<"100 ring overwrites, 180 enemies, 192 effects: "<<elapsed<<" ms; history metadata "
             <<sizeof(timeline.lives)<<", view masks "<<sizeof(contacts)<<" bytes"<<std::endl;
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
// Removal precedes guest playback. The next enemy in the array must
// never supply the sound, variant or elemental death of the fallen one.
static void bossFalls(){
    for(int type=16;type<=18;++type)for(int skin=0;skin<=2;++skin){
        first=State{};timeline.size=0;timeline.played=0;
        auto& a=first.run;
        start(a,{},603711,0);
        a.nEnemies=2;a.nFx=0;
        a.enemies[0]={};a.enemies[1]={};
        auto& e=a.enemies[0];
        e.type=type;e.breed=skin?8+skin:0;e.uid=111;e.burn=1;e.hp=20;
        a.enemies[1].uid=222;a.enemies[1].hp=30;
        second=first;
        auto& b=second.run;
        b.tick+=3;b.enemies[0].hp=0;
        defeat(b);
        assert(b.nEnemies==1&&b.enemies[0].uid==222);
        second.effectEnd=b.nFx;
        timeline.push(first,10);timeline.push(second,10.05);
        sample(1);
        int seen=0;
        for(int j=0;j<out.nFx;++j){
            const auto& fx=out.fx[j];
            if(fx.kind!=Major)continue;
            ++seen;
            assert(validNumber(fx)&&fx.c.x==type+1&&fx.c.y==deathMark(111,2));
            assert(int(fx.attack)==skin);
            const int slot=skin?5+2*(type-16)+skin-1:type-15;
            assert(sillage::bestiary::fall(int(fx.c.x)-1,fx.attack)==266+slot);
        }
        assert(seen==1);
        sample(1);assert(out.nFx==0);
    }
    std::cout<<"PASS 9 boss skins after removal and guest playback"<<std::endl;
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
    playback_test::skippedLife();
    using playback_test::Break;
    for(auto change:{Break::Younger,Break::Absent,Break::Breed,Break::Flush,Break::SameTick,Break::Epoch})
        for(bool quiet:{false,true})playback_test::priorDraw(change,quiet);
    playback_test::priorDraw(Break::HitAtB,false);
    playback_test::overwrittenHistory();
    playback_test::dodge();
    playback_test::telegraph();
    playback_test::catchup();
    playback_test::bossFalls();
}
