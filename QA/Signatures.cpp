// Standalone regression suite. No player files, graphics, or external services.
#include "Flight.cpp"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace flight;
static Team seats,restored;
static Run r;
static void trees(){
    for(int k=0;k<NPilots;++k){
        Profile profile{};profile.pilots=511;profile.mastery[k]=6000;
        assert(points(profile,k)==10);
        for(int id:{2,14,20,1,13,16,0,3})assert(train(profile,k,id));
        assert(!points(profile,k)&&!train(profile,k,6));
        auto kit=training(profile,k);
        assert(validTraining(kit)&&kit.rank==10&&kit.learned()==10&&(kit.talents&(1<<20)));
        uint32_t wire[2]{};static_assert(sizeof(wire)==sizeof(kit));std::memcpy(wire,&kit,sizeof(wire));
        assert(wire[1]==(kit.talents|(10u<<27)));
        startTrained(r,kit,145,k);beginAct(r);
        for(int n:{14,20,13,16})assert(r.artRank(seedArt(n))==1);
        assert(valid(r));
        for(int a=0;a<ClassCards;++a){
            const auto& def=Arts[k][a];assert(*def.card.name&&std::strstr(def.card.desc,"{n}"));
            assert(def.amount[0]>0&&def.amount[0]<def.amount[1]&&def.amount[1]<def.amount[2]);
            for(int rank=1;rank<=3;++rank){
                r.artRank(a)=uint8_t(rank);assert(r.art(a)==def.amount[rank-1]&&r.stack(a+NPerks)==rank);
            }
        }
        r.signature.ranks[7]=4;assert(!valid(r));r.signature.ranks[7]=3;
        assert(valid(r));
    }
    std::puts("PASS 9 trees, 108 arts, 324 rank totals, high-bit network kit and caps");
}
static void triggers(){
    // At each rank, supply a living pair, marks, chill, missing health and
    // active companions. Exclude bookkeeping (strike count, ranks, timers
    // for queued bursts) from the evidence of a gameplay consequence.
    for(int hero=0;hero<NPilots;++hero)for(int art=4;art<ClassCards;++art)for(int level=1;level<=3;++level){
        start(r,{},712,hero);beginAct(r);r.artRank(art)=uint8_t(level);
        r.hp=30;r.shield=3;r.dashCD=r.skill.cooldown=5;
        for(int j=0;j<2;++j){
            auto& e=r.enemies[j];e.uid=++r.serial;e.p=r.p+V{1.f+.5f*j,0};
            e.hp=3000;e.maxHp=10000;e.mark=e.chill=e.burn=.1f;e.r=.5f;
        }
        r.nEnemies=2;
        for(int j=0;j<2;++j)r.skill.minions[j]={r.p,{1,0},3,0};
        float damage=100;
        if(art<6)for(int j=0;j<3;++j)signatureHit(r,r.enemies[0],damage);
        else if(art<8)signatureDash(r);
        else if(art<10)signatureCast(r,r.p+V{1,0});
        else signatureShift(r);
        for(int j=0;j<46;++j){r.tick=j;signatureStep(r);}
        bool effect=damage!=100||r.hp>30||r.shield>3||r.skill.cooldown<5||r.dashCD<5||r.nShots||
            r.signature.surge>0||r.skill.minions[0].life>3||r.skill.minions[2].life>0;
        for(int j=0;j<2;++j){
            auto& e=r.enemies[j];effect|=e.hp<3000||e.mark>.1f||e.chill>.1f||e.burn>.1f||len2(e.vel)>0;
        }
        if(!effect)std::fprintf(stderr,"No effect for hero %d art %d rank %d\\n",hero,art,level);
        assert(effect);
    }
    std::puts("PASS 72 new arts triggered individually at ranks I, II, III (216 behavioural cases)");
}
static void vault(){
    Arsenal bag{};int funds=39;
    assert(!bag.manage(1,0,funds)&&bag.capacity()==16&&funds==39);
    funds=120;assert(bag.manage(1,0,funds)&&!bag.manage(1,0,funds)&&funds==80);
    assert(bag.manage(2,0,funds)&&!bag.manage(3,0,funds)&&!funds);
    assert(!bag.store(0,makePiece(1,3))&&!bag.store(0,makePiece(1,7)));
    assert(roll(bag.vault[0])==7&&roll(bag.reserve[0].piece)==3);
    for(int i=1;i<48;++i)assert(!bag.store(0,makePiece(1,6)));
    assert(bag.store(0,makePiece(1,5))==5&&bag.sound());
    assert(!bag.manage(0,1,funds)&&bag.change(0,Salvage,funds));
    assert(bag.manage(0,1,funds)&&bag.worn[0]&&roll(bag.vault[0])==3);
    assert(bag.manage(23,2,funds)&&!bag.manage(23,2,funds)&&bag.sound());
    bag.pages=1;assert(!bag.sound());
    Profile profile{};Collection book{};int receipt=0;
    start(r,{},99,7);beginAct(r);r.act.taken=510;
    assert(!bankAct(r,book,profile,receipt)&&!receipt);
    r.act.done=30;r.route.ending=1;
    assert(bankAct(r,book,profile,receipt)&&receipt==510);
    auto copy=book;const auto coins=profile.coins;
    assert(!bankAct(r,book,profile,receipt)&&coins==profile.coins&&!std::memcmp(&copy,&book,sizeof(book)));
    std::puts("PASS gear on victory only, replay-safe receipt, 24 reserve slots, spend once, restore and dismantle");
}
static void wounds(){
    const int ids[]={7,7,8,8};
    seats.begin(656,ids);seats.enterAct();seats.connected=15;seats.count=4;
    auto& w=seats.world;
    auto& foe=w.enemies[0];foe={};foe.uid=28;foe.hp=foe.maxHp=10000;foe.p=w.p;w.nEnemies=1;
    seats.select(1);w.artRank(4)=2;w.hp=20;w.gear.pieces[0]=makePiece(3,18);
    for(int i=0;i<7;++i){float force=10;signatureHit(w,foe,force);}
    assert(woundCount(w,28)==5);seats.select(0);assert(!woundCount(w,28));
    restored=seats;
    restored.view(1,r);assert(woundCount(r,28)==5&&r.art(4)==7);
    r.tick=30;signatureStep(r);assert(r.enemies[0].hp<10000&&r.hp>20);
    auto hp=r.hp;auto life=r.enemies[0].hp;r.enemies[0].uid=29;
    for(int i=0;i<180;++i)signatureStep(r);
    assert(r.hp==hp&&life==r.enemies[0].hp&&!woundCount(r,28));
    start(r,{},733,8);beginAct(r);r.artRank(8)=3;r.path=1;
    beginPower(r,{});assert(r.skill.minions[0].life==18&&valid(r));
    r.skill.minions[0].life=18.1f;assert(!valid(r));
    std::puts("PASS seat isolation, wound cap and expiry, no transfer after UID swap, lifesteal and 18s summons");
}
static void army(){
    start(r,{},662,1);beginAct(r);r.p=land(r.act).sites[4].p;
    r.act.terrain=0x6fea;r.p=land(r.act).sites[4].p; // Pre-legion saves retain their old guard.
    Enemy king{};king.p=r.p;king.phase=1;king.dir={1,0};
    for(int i=0;i<5;++i)wakeGuard(r,king);
    assert(r.nEnemies>=7&&r.nEnemies<=13&&r.act.live[4]==0);
    V at=r.enemies[0].p;
    for(int i=0;i<39;++i)foes(r,Dt);
    assert(len2(r.enemies[0].p-at)==0);
    for(int i=0;i<35;++i)foes(r,Dt);
    assert(len2(r.enemies[0].p-at)>0);
    std::puts("PASS bounded reinforcements, emergence lockout and live objective isolation");
}
int main(){trees();triggers();vault();wounds();army();}
