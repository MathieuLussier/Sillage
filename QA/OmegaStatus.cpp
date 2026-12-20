// Status resolution across overlapping packs and changing seat owners.
#include "Flight.cpp"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace flight;
static Team t,mirror;
static Run r;
#define VERIFY(x) do{if(!(x)){std::fprintf(stderr,"Status line %d: %s\n",__LINE__,#x);std::exit(1);}}while(false)
static void teamStart(){
    const int heroes[]={4,6,2,7};
    t.begin(788,heroes);t.enterAct();t.count=4;t.connected=15;
    group=&t;
}
static Enemy& dummy(Run& w,float x=0){
    auto& e=w.enemies[w.nEnemies++];e={};e.age=10;e.uid=++w.serial;e.hp=e.maxHp=10000;e.r=.25f;
    e.p=w.p+V{x,0};return e;
}
static void overlap(){
    teamStart();auto& w=t.world;
    auto& a=dummy(w,-2.4f);auto& victim=dummy(w);auto& c=dummy(w,2.4f);
    a.mark=a.burn=c.mark=c.burn=2;
    fuse(w,a);
    VERIFY(victim.hp==9980&&victim.burn==3&&c.hp==10000);
    t.select(1);victim.chill=2;fuse(w,victim);
    VERIFY(victim.hp==9932&&c.hp==9928);
    t.select(2);fuse(w,c);
    std::printf("Overlap HP %.0f / %.0f, triggers %d %d %d\n",victim.hp,c.hp,
        t.heroes[0].resonance.fusion,t.heroes[1].resonance.fusion,w.resonance.fusion);
    VERIFY(c.hp==9898&&victim.hp==9932);
    group=nullptr;
}
// Actual binary layout of v2012 before the two additional locks.
struct Enemy203 {
    V p{},dir{1,0},vel{};
    float radius=.5f,hp=100,maxHp=100,flash=0,chill=0,burn=0,warn=0,clock=0,age=0,rush=0,mark=0;
    int type:16=0;
    unsigned breed:8=0,ward:8=0;
    int elite=-1;
    int16_t phase:8=0;
    uint16_t opened:4=0,secondary:1=0,spare:3=0;
    uint16_t powerHit:4=0,reactionTime:8=0,reactionType:4=0;
    int uid=0,action=0;
};
static_assert(sizeof(Enemy203)==sizeof(Enemy));
static void windows(){
    for(int type=0;type<NTypes;++type)for(int phase=0;phase<2;++phase)for(int key=1;key<=3;++key){
        Enemy203 old;
        old.type=type;old.phase=int16_t(phase);old.opened=11;old.secondary=1;
        old.breed=4;old.ward=133;old.powerHit=13;old.reactionType=uint16_t(key);old.reactionTime=48;old.uid=923;
        Enemy e{};
        std::memcpy(&e,&old,sizeof(e));
        VERIFY(e.type==type&&e.phase==phase&&e.breed==4&&e.ward==133&&e.opened==11&&e.powerHit==13);
        VERIFY(e.secondary&&e.uid==923&&!e.nextReaction&&!e.lastReaction&&e.reactionType==unsigned(key));
        for(int tick=0;tick<70;++tick){
            if(tick==9)registerFusion(e,1+key%3);
            if(tick==21)registerFusion(e,1+(key+1)%3);
            if(tick==30){std::memcpy(&old,&e,sizeof(e));e={};std::memcpy(&e,&old,sizeof(e));}
            VERIFY(fusionLock(e,SteamBurst+key-1)==higher(0,48-tick));
            VERIFY(fusionLock(e,SteamBurst+key%3)==(tick<9?0:higher(0,57-tick)));
            VERIFY(fusionLock(e,SteamBurst+(key+1)%3)==(tick<21?0:69-tick));
            VERIFY(e.type==type&&e.phase==phase&&e.breed==4&&e.ward==133&&e.opened==11&&e.secondary&&e.powerHit==13);
            advanceFusions(e);
        }
    }
    start(r,{},788,3);beginAct(r);
    auto& enemy=dummy(r,6);
    enemy.chill=enemy.mark=10;
    fuse(r,enemy);r.fire=r.pulse=100;
    for(int i=1;i<=96;++i){
        pilot(r,{});advanceFusions(enemy);
        VERIFY(r.resonance.lock==96-i);
        const float before=enemy.hp;
        fuse(r,enemy);
        VERIFY((enemy.hp<before)==(i==96));
    }
    registerFusion(enemy,1);registerFusion(enemy,3);
    VERIFY(valid(r));
    std::memcpy(&mirror.world,&r,sizeof(r));VERIFY(valid(mirror.world));
    auto& saved=mirror.world.enemies[0];
    VERIFY(saved.reactionTime==48&&saved.nextReaction==48&&saved.lastReaction==48);
    saved.nextReaction=49;VERIFY(!valid(mirror.world));
}
static void ownership(){
    teamStart();auto& w=t.world;
    auto& first=dummy(w,1);auto& second=dummy(w,5);
    ignite(w,first,5);t.select(1);ignite(w,first,5);ignite(w,first,3);
    VERIFY(first.burn==5&&t.igniter[0]==0);
    t.select(2);ignite(w,first,6);VERIFY(first.burn==6&&t.igniter[0]==2);
    ignite(w,second,4);t.select(3);addWounds(w,first.uid,4);addWounds(w,second.uid,1);
    auto id=first.uid;int kept=second.uid;
    t.heroes[1].line.target=id;
    t.heroes[2].pilot=8;t.heroes[2].line.target=id;t.heroes[2].line.ember=1;
    t.heroes[0].pilot=3;t.heroes[0].line.target=id;t.heroes[0].line.guard=1;
    removeFallen(w,0);
    VERIFY(!bleedOn(w,id)&&bleedOn(w,kept)&&w.enemies[0].uid==kept&&t.igniter[0]==2);
    VERIFY(t.heroes[1].line.target==id&&!t.heroes[2].line.target&&!t.heroes[2].line.ember);
    VERIFY(!t.heroes[0].line.target&&!t.heroes[0].line.guard);
    t.select(1);VERIFY(w.line.target==id);
    group=nullptr;
    start(r,{},788,5);beginAct(r);r.line.target=id;r.line.ember=2;r.line.streak=3;
    leaveTarget(r,kept);VERIFY(r.line.streak==3);leaveTarget(r,id);
    VERIFY(!r.line.streak&&!r.line.ember&&!r.line.target);
}
static void bleeding(){
    start(r,{},788,7);beginAct(r);r.artRank(4)=1;
    auto& f=dummy(r,1);addWounds(r,f.uid,4);
    for(int i=1;i<=209;++i){
        r.tick=i%60;
        if(i==30)addWounds(r,f.uid,2);
        signatureStep(r);
        const auto* w=bleedOn(r,f.uid);
        VERIFY(bool(w)==(i<209));
        if(w)VERIFY(w->stacks==(i<30?4:5));
        VERIFY(f.hp==10000-10*(i/30));
    }
    addWounds(r,f.uid,2);
    VERIFY(consumeWounds(r,f.uid)==2&&consumeWounds(r,f.uid)==0);
}
static void pairCue(){
    start(r,{},737,3);beginAct(r);
    auto& a=dummy(r,1);auto& b=dummy(r,2);
    auto contact=[&](Enemy& target,bool extra,bool critical,bool paired){
        Shot orb{};orb.source=-1;orb.style=extra?Secondary:CoreShot;
        orb.crit=critical;orb.vel={1,0};orb.dmg=20;
        r.nFx=0;
        impactShot(r,orb,target);
        VERIFY(r.nFx==1&&validNumber(r.fx[0]));
        VERIFY(r.fx[0].kind==(critical?Critical:Impact)&&r.fx[0].b.y==target.uid);
        VERIFY((r.fx[0].attack==OrbPairContact)==paired&&r.fx[0].owner==0);
    };
    contact(a,false,false,false);
    contact(a,true,false,false); // A secondary must not consume the open pair.
    contact(a,false,true,true);
    contact(a,false,false,false);
    contact(b,false,false,false); // Change targets, restarting the timer.
    for(int i=0;i<30;++i)advanceArts(r);
    contact(b,false,false,false);
    for(int i=0;i<29;++i)advanceArts(r);
    contact(b,false,false,true);
    VERIFY(!r.line.guard);
}
static void woundLimit(){
    start(r,{},727,7);beginAct(r);r.artRank(4)=1;
    int id[17]{};
    for(int i=0;i<17;++i)id[i]=dummy(r,1).uid;
    addWounds(r,id[1],4);
    r.tick=1;signatureStep(r);
    for(int i=2;i<16;++i)addWounds(r,id[i],1);
    addWounds(r,id[0],3);
    addWounds(r,id[16],1);
    VERIFY(!bleedOn(r,id[1])&&woundCount(r,id[0])==3);
    for(int i=2;i<=16;++i)VERIFY(woundCount(r,id[i])==1);
    addWounds(r,id[0],4);
    VERIFY(woundCount(r,id[0])==5&&bleedOn(r,id[0])->time==180);
}
static void passBleed(){
    for(int kill=0;kill<=1;++kill)for(int marked=0;marked<=1;++marked)for(int n=1;n<=5;++n){
        teamStart();auto& w=t.world;t.select(3);
        w.artRank(4)=1;
        auto& far=dummy(w,.25f);
        auto& victim=dummy(w,2.f);
        auto& near=dummy(w,2.5f);
        const int old=victim.uid,next=near.uid,other=far.uid;
        victim.mark=float(marked);
        addWounds(w,old,n);
        if(!kill)t.select(2);
        hit(w,victim,20000);
        defeat(w);
        t.select(3);
        VERIFY(!woundCount(w,old)&&!woundCount(w,other));
        VERIFY(woundCount(w,next)==(kill&&marked?n/2:0));
        t.select(2);
        VERIFY(!woundCount(w,next));
        group=nullptr;
    }
}
static void bones(){
    for(int army=0;army<2;++army)for(int n=0;n<=3;++n){
        start(r,{},788,8);beginAct(r);r.artRank(1)=1;r.power.cooldown=6;
        if(army)r.skill.minions[0].life=5;
        auto& f=dummy(r,1);
        for(int j=0;j<n;++j){auto& node=r.line.nodes[j];node.life=3;node.p=r.p;}
        shiftArts(r,{});
        VERIFY(r.power.cooldown==6-(army?0:lower(2,n)));
        VERIFY(f.hp==10000-68*n);
        shiftArts(r,{});
        VERIFY(f.hp==10000-68*n&&r.power.cooldown==6-(army?0:lower(2,n)));
    }
}
static void hammer(){
    for(int flip=0;flip<2;++flip)for(int lit=1;lit<=2;++lit){
        start(r,{},788,4);beginAct(r);r.artRank(4)=r.artRank(5)=1;r.hp=40;
        dummy(r,1).burn=1;dummy(r,2).burn=lit==2?1.f:0.f;
        // The distant witness is 2.75 m from the closest burning target only.
        auto& witness=dummy(r,-1.75f);
        if(flip){const Enemy tmp=r.enemies[0];r.enemies[0]=r.enemies[1];r.enemies[1]=tmp;}
        swing(r,{1,0},{2.5f,1},false);
        std::printf("Hammer order %d, already burning %d: healed %.0f, witness %.0f\n",flip,lit,r.hp-40,witness.hp);
        VERIFY(r.hp==40+lit&&witness.hp==9976&&witness.burn==3);
    }
}
static void lastFlame(){
    start(r,{},788,2);beginAct(r);r.fire=100;r.invuln=100;
    r.perks[35]=r.perks[36]=1;
    auto& slain=dummy(r,2);slain.burn=slain.chill=slain.mark=Dt;slain.hp=.1f;
    auto& nearFoe=dummy(r,3);nearFoe.clock=slain.clock=100;
    foes(r,Dt);defeat(r);
    std::printf("Last Burn tick: %d Rime projectiles, %.0f Kindling damage\n",r.nShots,10000-r.enemies[0].hp);
    VERIFY(r.nShots==5&&r.nEnemies==1&&r.enemies[0].hp==9977);
}
static void statusTimers(){
    int late=0;
    for(int ticks:{9,12,18,30,45,60,72,75,81,90,96,120,150,180,210,240,300,360,420,480,600,720,960,1200}){
        float seconds=float(ticks)/60;
        for(int j=1;j<ticks;++j)VERIFY(tickEffect(seconds)>0);
        tickEffect(seconds);
        if(seconds>0)++late;
    }
    start(r,{},788,0);beginAct(r);r.fire=100;r.pulse=0;r.perks[46]=1;r.hp=1;
    int pulses=0;
    for(int j=0;j<=120;++j){const float hp=r.hp;pilot(r,{});pulses+=r.hp>hp;}
    start(r,{},788,2);beginAct(r);r.fire=100;r.invuln=100;
    auto& subject=dummy(r,3);subject.hp=subject.maxHp=100;subject.burn=subject.mark=subject.chill=3;
    subject.clock=55;const V here=r.p;
    mirror.world=r;
    for(int j=0;j<180;++j){
        foes(r,Dt);
        spar(mirror.world,here,here+V{3,0},{});
    }
    std::printf("Extra frame on %d/24 timers, %d pulses in ticks 0..120, Burn %g left, lost %.3f vs %.3f training\n",
        late,pulses,subject.burn,100-subject.hp,mirror.world.dealt);
    VERIFY(!late&&pulses==3&&!subject.burn&&!subject.mark&&!subject.chill);
    VERIFY(std::abs(100-subject.hp-47.25f)<.01f);
    VERIFY(std::abs(mirror.world.dealt-47.25f)<.01f);
}
int main(){
    overlap();windows();ownership();bleeding();pairCue();woundLimit();passBleed();bones();hammer();lastFlame();statusTimers();
    std::puts("Status clocks, v2012, ownership, orb pairs on ticks 29/30, Bleed x 16, transfers on 20 kill conditions, Bones and prior Burn OK");
}
