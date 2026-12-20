// Standalone regression suite. No player files, graphics, or external services.
#include "Flight.cpp"
#include <cassert>
#include <cstdio>
#include <cstdlib>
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
static float trial(int hero,int art,int level){
    start(r,{},712,hero);beginAct(r);r.artRank(art)=uint8_t(level);
    r.hp=30;r.shield=3;r.dashCD=r.skill.cooldown=5;r.dir=r.dashDir={1,0};r.pulse=40;
    for(int j=0;j<2;++j){
        auto& e=r.enemies[j];e.uid=++r.serial;e.p=r.p+V{1.5f+2.f*j,0};
        e.hp=3000;e.maxHp=10000;e.r=.4f;e.age=4;
    }
    r.nEnemies=2;
    auto& e=r.enemies[0];
    auto cast=[&]{Input f{};f.hasTarget=true;f.target=e.p;beginPower(r,f);advancePower(r);};
    auto hitTarget=[&](int style=CoreShot){
        Shot s{};s.source=-1;s.dmg=100;s.style=style;s.vel={1,0};impactShot(r,s,e);
    };
    auto stepOut=[&]{
        Input f{};f.dash=true;f.move=r.dir;
        r.fire=100;r.dashCD=0;e.p=r.p+V{6,0};
        pilot(r,f);for(int i=0;i<13;++i)pilot(r,{});
    };
    auto delay=[&]{for(int j=0;j<52;++j)advanceArts(r);};
    auto attack=[&]{swing(r,r.dir,attackProfile(r).arc,false);};
    auto prepare=[&]{for(int j=0;j<2;++j)r.skill.minions[j]={r.p,{1,0},3,.6f};};
    auto dash=[&]{dashArts(r);};
    auto skill=[&]{shiftArts(r,{});};
    switch(hero*8+art-4){
    case 0:attack();return r.dealt;
    case 1:attack();attack();attack();return r.shield;
    case 2:dash();return r.shield;
    case 3:dash();return float(r.nShots);
    case 4:cast();r.p.x+=10;while(r.power.ticks)advancePower(r);return r.dealt;
    case 5:cast();return 5-r.skill.cooldown;
    case 6:skill();return r.dealt;
    case 7:skill();fire(r,{});return float(r.nShots);
    case 8:attack();return r.dealt;
    case 9:hitTarget(CoreShot|Tempered);return float(r.nShots);
    case 10:stepOut();return r.dealt;
    case 11:dash();return r.shield;
    case 12:signatureCast(r,r.p);return -e.vel.x;
    case 13:cast();while(r.power.ticks)advancePower(r);return float(r.nShots);
    case 14:skill();return r.shield;
    case 15:skill();return r.dealt;
    case 16:hitTarget();return e.mark;
    case 17:e.mark=3;hitTarget();return float(r.nShots);
    case 18:dash();return e.vel.x;
    case 19:dash();hitTarget();return r.dealt;
    case 20:cast();e.p.x+=2;for(int t=0;t<25;++t)advancePower(r);return -e.vel.x;
    case 21:cast();return float(r.nShots);
    case 22:skill();return 5-r.dashCD;
    case 23:skill();return e.mark;
    case 24:hitTarget();hitTarget();return r.dealt;
    case 25:fire(r,{});return float(r.nShots);
    case 26:dash();return -e.vel.x;
    case 27:dash();return float(r.nShots);
    case 28:signatureCast(r,r.p);return -e.vel.x;
    case 29:cast();return r.dealt;
    case 30:skill();return r.shield;
    case 31:skill();delay();return r.dealt;
    case 32:e.burn=1;attack();return r.dealt;
    case 33:e.burn=1;attack();return r.hp;
    case 34:stepOut();return r.dealt;
    case 35:dash();return r.shield;
    case 36:cast();return -e.vel.x;
    case 37:cast();return float(r.nShots);
    case 38:r.power.cooldown=4;skill();attack();return 4-r.power.cooldown;
    case 39:skill();return r.dealt;
    case 40:e.p.x-=3;r.signature.strikes=1;attack();return r.dealt;
    case 41:r.signature.strikes=1;attack();return r.hp;
    case 42:dash();return e.vel.x;
    case 43:stepOut();return r.dealt;
    case 44:cast();while(r.power.ticks)advancePower(r);return r.hp;
    case 45:cast();return float(r.nShots);
    case 46:case 47:skill();r.skill.active=3;e.hp=0;defeat(r);
        return art==10?r.skill.active:r.dealt;
    case 48:e.chill=1;hitTarget();return r.dealt;
    case 49:e.chill=1;hitTarget();return float(r.nShots);
    case 50:dash();return -e.vel.x;
    case 51:dash();return r.shield;
    case 52:signatureCast(r,r.p);return -e.vel.x;
    case 53:cast();delay();return r.dealt;
    case 54:skill();return float(r.nShots);
    case 55:skill();hitTarget();return r.enemies[1].chill;
    case 56:attack();return float(woundCount(r,e.uid));
    case 57:hitTarget(CoreShot|Returning);return r.dealt;
    case 58:dash();return e.mark;
    case 59:dash();return r.dealt;
    case 60:cast();return r.shield;
    case 61:e.mark=1;cast();return r.dealt;
    case 62:addWounds(r,e.uid,3);skill();return r.dealt;
    case 63:skill();attack();return r.hp;
    case 64:prepare();hitTarget();return r.dealt;
    case 65:hitTarget();hitTarget();hitTarget();return r.skill.minions[0].life;
    case 66:dash();return -e.vel.x;
    case 67:dash();return r.shield;
    case 68:cast();return r.skill.minions[0].life;
    case 69:cast();return r.dealt;
    case 70:{
        prepare();r.skill.cooldown=0;Input f{};f.skill=true;technique(r,f);delay();
        return r.skill.minions[0].life;
    }
    case 71:prepare();skill();return r.shield;
    default:assert(false);return 0;
    }
}
static void triggers(){
    for(int hero=0;hero<NPilots;++hero)for(int art=4;art<ClassCards;++art){
        const float control=trial(hero,art,0);
        for(int level=1;level<=3;++level){
            const float result=trial(hero,art,level);
            if(!(result>control+.001f)){
                std::fprintf(stderr,"No change H%d art %d rank %d, %.2f vs %.2f\n",hero,art,level,result,control);
                std::exit(1);
            }
        }
    }
    std::puts("PASS 72 arts x 3 ranks against the same input without the acquisition");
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
    seats.select(1);foe.p=w.p+V{1,0};foe.r=.42f;w.artRank(4)=2;w.hp=20;w.gear.pieces[0]=makePiece(3,18);
    for(int i=0;i<7;++i){
        swing(w,{1,0},{2,1},false);
        assert(woundCount(w,28)==lower(5,i+1));
    }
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
