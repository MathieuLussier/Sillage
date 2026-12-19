// Earned XP, level scaling and save compatibility of the retired timer.
#include "Flight.cpp"
#include <cassert>
#include <cstdio>
using namespace flight;
static Team seats;
static Run solo;
static void check(int players){
    const int ids[]={8,6,4,2};
    Run& w=players==1?solo:seats.world;
    if(players>1){
        seats.begin(662,ids);seats.enterAct();seats.count=players;seats.connected=(1<<players)-1;
        group=&seats;
    }else{start(w,{},662,8);beginAct(w);}
    V p=land(w.act).sites[1].p;
    if(group){
        for(auto& h:seats.heroes)h.p=p;
        personal(w,seats.heroes[0]);
    }
    w.p=p;
    w.act.started=2;
    assert(w.level==1&&!w.xp&&wideFen(w.act));
    assert(enlist(w,1,0,p+V{3,1})&&enlist(w,1,0,p+V{3,-1}));
    w.rules.bank=18;
    for(int tick=0;tick<7200;++tick)draft(w);
    assert(!w.xp&&!w.rules.bank&&w.level==1);
    zone(w,Shrine,p,1,5);areas(w,Dt);
    assert(!w.xp&&!w.rules.bank&&w.nZones==0);
    if(group)group->select(0);
    w.enemies[1].hp=0;
    defeat(w);
    const float earned=w.xp;
    assert(earned>0&&w.nEnemies==1);
    defeat(w);
    for(int tick=0;tick<7200;++tick)draft(w);
    assert(w.xp==earned&&!w.rules.bank);
    auto& foe=w.enemies[0];
    const float base=foe.maxHp;
    foe.hp=base*.5f;
    w.xp=w.need;draft(w);
    assert(w.level==2&&std::abs(foe.maxHp/base-1.035f)<.0001f&&foe.hp==.5f*foe.maxHp);
    assert(enlist(w,1,0,p+V{3,-1}));
    assert(std::abs(w.enemies[1].maxHp-foe.maxHp)<.01f);
    for(int step=0;step<15;++step)advanceLevel(w);
    assert(std::abs(foe.maxHp/base-1.385f)<.0001f);
    assert(std::abs(levelLife(w,20,w.level)-1.154f)<.0001f);
    w.enemies[0].hp=w.enemies[1].hp=0;
    defeat(w);
    assert(!w.act.live[1]);
    const float before=w.xp;
    w.act.progress[1]=1;
    secureMarch(w,1,p);secureMarch(w,1,p);
    assert(std::abs(w.xp-before-14)<.001f);
    group=nullptr;
    std::printf("PASS %d seats, no timer or shrine XP, one kill %.3f XP, one clear +14, health ratio and caps\n", players,earned);
}
static float damage(int level){
    start(solo,{},662,0);beginAct(solo);
    solo.invuln=0;solo.level=level;
    hurt(solo,10,1);
    return solo.incoming;
}
int main(){
    const float first=damage(1),second=damage(2),late=damage(12),cap=damage(22);
    assert(first>0&&std::abs(second/first-1.014f)<.0001f);
    assert(late==cap&&std::abs(cap/first-1.154f)<.0001f);
    std::puts("PASS damage +1.4% per level to level 12");
    start(solo,{},662,1);beginAct(solo);
    solo.hp=11;solo.perks[49]=1;
    zone(solo,Shrine,solo.p,1,5);areas(solo,Dt);
    assert(solo.hp==26&&solo.xp==0);
    std::puts("PASS Magnet restores 15 HP and grants no XP");
    for(int i=1;i<=4;++i)check(i);
}
