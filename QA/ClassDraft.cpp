// Deterministic Act I draft. No saves, engine or live network required.
#include "Flight.cpp"
#include <cassert>
#include <cstdio>
using namespace flight;

static Run draftRun;
static Team draftParty;
static int artSlot(const Run& hero){
    int slot=-1;
    for(int j=0;j<3;++j){
        const int id=hero.choice[j];
        assert(id>=0&&id<CardCount&&hero.stack(id)<cardCap(id));
        for(int i=0;i<j;++i)assert(hero.choice[i]!=id);
        if(classArt(id))slot=slot<0?j:3;
    }
    return slot;
}
static void measureHands(){
    int dealt=0;
    auto& r=draftRun;
    for(int p=0;p<NPilots;++p)for(unsigned seed=1;seed<=128;++seed){
        start(r,{},seed,p);beginAct(r);
        for(int level=2;level<=12;++level){
            r.level=r.act.offered=level;
            actHand(r);
            if(level==3||level==7||level==5||level==9){
                assert(r.gift==(level==5?Calling:level==9?Evolution:Attunement));
                choose(r,0);continue;
            }
            assert(artSlot(r)==3);
            int personal=0;bool premium=false;
            for(int id:r.choice)if(classArt(id)){++personal;premium|=rareCard(id);}
            assert(personal==2);
            if(level%6==0)assert(premium);
            ++dealt;
            choose(r,(level+int(seed))%3);
        }
    }
    std::printf("Act I: %d hands with two class arts and one shared tool within their rank limits.\n",dealt);
}
static void depletedDecks(){
    auto& r=draftRun;
    for(int p=0;p<NPilots;++p){
        start(r,{},733,p);beginAct(r);
        r.level=4;
        for(int i=0;i<ClassCards;++i)r.artRank(i)=MaxRank;
        actHand(r);
        assert(artSlot(r)==-1);
        for(auto& level:r.perks)level=MaxRank;
        actHand(r);
        assert(overdrive(r));
    }
}
static void parties(){
    auto& t=draftParty;
    for(int p=0;p<NPilots;++p){
        const int pilots[]={p,p,p,p};
        t.begin(321,pilots);t.enterAct();t.connected=15;t.count=4;
        t.world.level=2;
        for(int i=0;i<4;++i)t.dealPersonal(i);
        const auto saved=t.heroes[3].rng;
        const int waiting=t.heroes[3].choice[0];
        t.world.level=4;
        for(int i=0;i<3;++i){
            auto& h=t.heroes[i];
            assert(artSlot(h)==3);const int at=classArt(h.choice[0])?0:1;
            assert(at>=0&&at<3);
            const int id=h.choice[at];
            assert(t.pick(i,2,at,true)&&h.stack(id)==1);
            assert(!t.pick(i,2,at,true));
            assert(t.pick(i,3,0,true));
            const int next=artSlot(h);
            assert(next==3&&h.act.offered==4);
        }
        t.dealPersonal(3);
        assert(t.heroes[3].rng==saved&&t.heroes[3].choice[0]==waiting&&t.heroes[3].act.offered==2);
    }
}
static void signatures(){
    auto& r=draftRun;
    // Native producers, independent of any item, partner or passive.
    constexpr int aspects[]={0,0,4,0,1,0,2,4,0};
    for(int p=0;p<NPilots;++p)for(int rank=1;rank<=MaxRank;++rank){
        start(r,{},113,p);
        r.line.ranks[3]=uint8_t(rank);
        assert(elements(r)==aspects[p]);
        r.waiting=4;
        r.dashDir={1,0};
        spawn(r,0,{1,0});
        auto& foe=r.enemies[0];
        foe.maxHp=foe.hp=10000;
        const int fusion=aspects[p]==4?StarPrison:aspects[p]==0?0:SteamBurst;
        if(p==2||p==4||p==7)foe.chill=2;
        if(p==6)foe.burn=2;
        Input in{};
        switch(p){
        case 0:
            shiftArts(r,in);assert(!r.line.ember);
            parryArts(r);assert(r.line.ember>5);
            swing(r,{1,0},{2.4f,1.2f},false);break;
        case 1:case 8:shiftArts(r,in);break;
        case 2:
            spawn(r,0,{2,0});r.enemies[1].mark=2;r.enemies[1].hp=0;
            defeat(r);assert(r.nShots==r.art(3));break;
        case 3:lightning(r,r.p,1,18);break;
        case 4:
            beginPower(r,in);r.p={12,0};foe.p=r.p;
            advancePower(r);break;
        default:dashArts(r);break;
        }
        for(int j=0;j<52;++j)advanceArts(r);
        if(!fusion){
            assert(!r.resonance.fusion&&!pairing(foe));
            assert(!foe.mark&&!foe.chill&&!foe.burn);
            if(p==8)assert(r.nShots==r.art(3));
            else assert(foe.hp<10000);
            continue;
        }
        assert(r.resonance.fusion==1+fusion-SteamBurst);
        assert(pairing(foe)==fusion);
        const float before=foe.hp;
        fuse(r,foe);assert(before==foe.hp);
    }
}
static void prerequisites(){
    auto& r=draftRun;
    start(r,{},9,6);beginAct(r);
    assert(elements(r)==2);
    assert(!hasCardSource(r,37,0)&&hasCardSource(r,37,1));
    assert(!hasCardSource(r,39,5)); // An ally's own fire can't use our Pyromancy.
    r.perks[17]=1;
    assert(!hasCardSource(r,39,0)&&hasCardSource(r,39,4));
    assert(!hasCardSource(r,38,7));
    r.perks[30]=1;assert(hasCardSource(r,38,0));
    start(r,{},9,0);beginAct(r);
    r.talents=4|32|256;assert(hasCardSource(r,38,0));
    start(r,{},9,6);beginAct(r);
    r.talents=1;
    assert(readyForHand(r,r,6,elements(r),0)&&rankValue(6,1)*.1f>2);
    assert(!readyForHand(r,r,26,elements(r),0));
    r.hp=19;
    assert(readyForHand(r,r,26,elements(r),0));
    auto& t=draftParty;
    const int ids[]={6,4,5,8};
    t.begin(9,ids);t.enterAct();t.connected=3;t.count=2;
    t.world.act.started=t.world.act.done=142;
    for(int i:{48,49,50})assert(!readyForHand(r,t.world,i,elements(r),0));
    zone(t.world,Shrine,r.p,1,2);
    assert(readyForHand(r,t.world,48,elements(r),0));
    assert(!readyForHand(r,t.world,50,elements(r),0));
    t.world.nZones=0;
    // A late hand reads the true world progress without copying it into the seat.
    auto& h=t.heroes[0];
    t.world.level=2;
    for(auto& k:h.perks)k=MaxRank;
    for(int i:{37,48,49,50,59})h.perks[i]=0;
    h.perks[1]=0;
    h.perks[5]=h.perks[45]=h.perks[17]=h.perks[38]=MaxRank;
    t.dealPersonal(0);
    assert(artSlot(h)>=0);
    for(int id:h.choice)assert(id!=48&&id!=49&&id!=50);
    // On a second seat the same enemy keeps its existing, longer burn.
    auto& w=t.world;
    group=&t;
    auto& target=w.enemies[w.nEnemies++];
    target={};target.hp=target.maxHp=1000;target.uid=1;
    ignite(w,target,5);t.select(1);
    ignite(w,target,3);assert(t.igniter[0]==0&&target.burn==5);
    ignite(w,target,6);assert(t.igniter[0]==1&&target.burn==6);
    group=nullptr;
    std::puts("PASS source ownership, connected allies, health, active shrines, team progress and burn attribution.");
}
static void identity(){
    auto& r=draftRun;
    Input dash{};dash.dash=true;dash.move={1,0};
    for(int p:{5,6,7,8}){
        start(r,{},17,p);r.talents=2|16;r.hp=20;r.fire=3;
        r.waiting=1;spawn(r,0,{1,0});
        if(p==8)r.skill.minions[0]={{},{1,0},3,.7f};
        pilot(r,dash);
        assert(r.hp==(p==5?22.f:20.f));
        if(p==7)assert(r.shield==2&&r.enemies[0].mark>0);
        if(p==8)assert(r.shield==1&&r.skill.minions[0].wait<.3f);
    }
    start(r,{},17,6);
    r.talents=2|16|128;r.hp=20;r.dashCD=1.5f;r.waiting=4;
    for(int i=0;i<4;++i){
        spawn(r,0,{float(1+i),0});
        auto& foe=r.enemies[i];foe.hp=foe.maxHp=1000;foe.chill=3;
    }
    Input shift{};shift.skill=true;
    technique(r,shift);
    assert(r.hp==20&&r.shield==18&&std::abs(r.dashCD-.3f)<.001f);
    start(r,{},17,4);
    r.line.ranks[3]=1;r.path=1;r.waiting=1;
    spawn(r,0,{1,0});auto& foe=r.enemies[0];foe.hp=foe.maxHp=4000;
    r.velocity={3,0};beginPower(r,{});advancePower(r);
    assert(!foe.mark&&foe.burn>0&&!r.resonance.fusion&&foe.hp<4000-r.art(3));
    std::puts("PASS four personal dodge effects, Shatter cap, moving aura with Day Pilgrim.");
}
int main(){
    measureHands();
    depletedDecks();
    parties();
    signatures();
    prerequisites();
    identity();
    std::puts("PASS 9 heroes, depleted tiers, four independent drafts and 27 signature and element boundaries.");
}
