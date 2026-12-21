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
    assert(std::abs(earned-1.107f/(1.f+.31f*(players-1)))<.00001f&&w.nEnemies==1);
    defeat(w);
    for(int tick=0;tick<7200;++tick)draft(w);
    assert(w.xp==earned&&!w.rules.bank);
    auto& foe=w.enemies[0];
    const float base=foe.maxHp;
    assert(std::abs(base/(frontHealth(1,0,-1,players)*FenLife)-1.15f)<.0001f);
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
    assert(std::abs(w.xp-before-12.6f)<.001f);
    assert(std::abs(objectiveXP(w.act,7)-30.6f)<.001f&&objectiveXP(w.act,4)==0);
    group=nullptr;
    std::printf("PASS %d seats, no timer or shrine XP, one kill %.3f XP, one clear +12.6, health ratio and caps\n", players,earned);
}
static void monsterHealth(){
    start(solo,{},662,0);beginAct(solo);
    auto& a=solo.act;
    constexpr float bossScale[]={1.f,1.22f,1.35f,1.47f,1.55f};
    assert(braidedFen(a));
    for(int seatsInFight=1;seatsInFight<=4;++seatsInFight){
        auto den=a;den.plan=4;
        assert(twinsDen(den));
        for(int twin:{16,17}){
            const auto base=frontHealth(4,20,-1,seatsInFight)*FenLife*keeperLife(den,20)*
                (twin==17?.68f:.64f)*bossScale[seatsInFight];
            assert(std::abs(frontCapacity(den,6,twin,-1,seatsInFight)-base)<.01f);
        }
        for(int type=0;type<NTypes;++type)for(int site:{1,2,3,4,5,7,8})for(int elite:{-1,2}){
            const bool boss=type>=15||(type==11&&site==2);
            const float before=frontHealth(site,type,elite,seatsInFight)*FenLife*keeperLife(a,type)*
                (boss?bossScale[seatsInFight]:1.f);
            const float now=frontCapacity(a,site,type,elite,seatsInFight);
            assert(std::abs(now/before-(type==20?.95f:boss?1.f:1.15f))<.0001f);
        }
    }
    for(int type:{0,11,15,20}){
        assert(enlist(solo,0,type,solo.p+V{2,0}));
        auto& e=solo.enemies[solo.nEnemies-1];
        assert(std::abs(e.maxHp/(enemyLife(type,solo.wave)*FenLife)-(type==20?.95f:type>=15?1.f:1.15f))<.0001f);
    }
    std::puts("PASS +15% ordinary and elite life, -5% Lich King, unchanged wardens and twins at equal level, patrols and 1-4 seats");
}
static float damage(int level,int type=2){
    start(solo,{},662,0);beginAct(solo);
    solo.invuln=0;solo.level=level;
    shoot(solo,solo.p,{1,0},10,1,type);
    projectiles(solo,Dt);
    return solo.incoming;
}
static float witchContact(int site,int elite){
    start(solo,{},662,0);beginAct(solo);solo.invuln=0;
    solo.p=frontArena(solo.act,2).p;
    assert(enlist(solo,site,11,solo.p+V{.25f,0},elite));
    auto& witch=solo.enemies[solo.nEnemies-1];
    witch.age=1;witch.clock=2;
    foes(solo,Dt);
    assert(solo.incoming>0&&solo.lastHit==11);
    return solo.incoming;
}
static float zoneDamage(int kind,int type,bool monster){
    start(solo,{},662,0);beginAct(solo);solo.invuln=0;
    if(monster)monsterZone(solo,kind,solo.p,2,1,type,solo.p+V{1,0});
    else zone(solo,kind,solo.p,2,1,type,solo.p+V{1,0});
    areas(solo,1.f);
    assert(solo.incoming>0&&solo.lastHit==type);
    return solo.incoming;
}
static void monsterDamage(){
    static_assert(ordinaryMonster(0,11)&&!ordinaryMonster(2,11));
    const float boss=damage(1,15);
    assert(boss>0&&std::abs(damage(1,20)/boss-1.10f)<.0001f);
    assert(std::abs(damage(1,2)/boss-1.10f)<.0001f);
    const float warden=witchContact(2,-1);
    for(int elite:{-1,1})assert(std::abs(witchContact(0,elite)/warden-1.10f)<.0001f);
    for(int kind:{Blast,Mine,Beam,Drain}){
        const float trap=zoneDamage(kind,11,false);
        assert(std::abs(zoneDamage(kind,11,true)/trap-1.10f)<.0001f);
        assert(zoneDamage(kind,15,true)==trap);
    }
    start(solo,{},662,0);beginAct(solo);
    Enemy witch{};witch.type=11;witch.dir={1,0};witch.p=solo.p;
    wardenHex(solo,witch);++witch.action;wardenHex(solo,witch);
    assert(solo.nZones==6);
    for(int i=0;i<solo.nZones;++i)assert(!solo.zones[i].byMonster);
    std::puts("PASS +10% monster attacks, +10% king, unchanged warden and traps");
}
int main(){
    monsterHealth();
    monsterDamage();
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
