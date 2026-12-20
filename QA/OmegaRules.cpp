// Black-box inputs where possible. The fixtures do not use the draft's
// link table or translated text as an oracle for combat.
#include "Flight.cpp"
#include <array>
#include <cassert>
#include <cstdio>
#include <cstdlib>
using namespace flight;
static Team squad;
static Run run,restored;
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"line %d, H%d: %s\n",__LINE__,run.pilot,#x);std::exit(1);}}while(false)
static Run& fresh(int hero){
    group=nullptr;
    start(run,{},47,hero);beginAct(run);
    run.dir=run.dashDir={1,0};run.pulse=100;
    run.shield=0;run.hp=run.maxHp*.4f;
    return run;
}
static Enemy& dummy(float x,float y=0,float hp=10000){
    auto& e=run.enemies[run.nEnemies++];e={};
    e.p=run.p+V{x,y};e.r=.38f;e.hp=e.maxHp=hp;e.uid=++run.serial;e.age=10;
    return e;
}
static void volley(int frames=1){
    run.fire=0;
    fire(run,{});
    for(int j=0;j<frames;++j)projectiles(run,Dt);
}
static int active(const Run& r){
    int n=0;for(auto& pet:r.skill.minions)n+=pet.life>0;return n;
}
static void weapons(int rank){
    auto& r=run;
    const auto n=uint8_t(rank);
    fresh(0);auto& knight=dummy(1);dummy(1,1);dummy(1,-1);r.artRank(5)=r.artRank(4)=n;
    volley();volley();CHECK(r.shield==0&&attackProfile(r).arc.x>3);
    volley();CHECK(knight.hp<knight.maxHp&&r.shield==r.art(5)&&attackProfile(r).arc.y>1.6f);
    CHECK(knight.mark==0&&knight.chill==0);
    fresh(1);dummy(1);r.artRank(5)=n;
    volley(4);CHECK(r.signature.strikes==1);
    r.nShots=0;volley();CHECK(r.shots[2].style&Tempered);
    for(int i=0;i<4;++i)projectiles(r,Dt);
    int splinters=0;for(int i=0;i<r.nShots;++i)splinters+=!weaponShot(r.shots[i]);
    CHECK(splinters==r.art(5));
    fresh(2);auto& deer=dummy(2);r.artRank(4)=r.artRank(5)=n;
    volley(3);CHECK(deer.mark>0&&r.nShots==1);
    volley(3);CHECK(r.nShots==4);
    fresh(3);dummy(3);auto& second=dummy(5,2);r.artRank(4)=r.artRank(5)=n;
    volley();CHECK(r.nShots==3&&(r.shots[0].p.y-r.p.y)*(r.shots[1].p.y-r.p.y)<0);
    for(int i=0;i<9;++i)projectiles(r,Dt);
    CHECK(second.hp<second.maxHp);
    fresh(4);auto& tinder=dummy(2);auto& behind=dummy(4);r.artRank(4)=r.artRank(5)=n;
    const float life=r.hp;
    volley();CHECK(tinder.burn>0&&!behind.burn&&r.hp==life);
    volley();CHECK(behind.burn>0&&r.hp>life);
    fresh(5);auto& duel=dummy(1);dummy(1,1);auto& rear=dummy(-1);
    duel.hp=4000;r.artRank(4)=r.artRank(5)=r.artRank(1)=n;
    const float wounded=r.hp;
    volley();CHECK(rear.hp==rear.maxHp&&r.hp==wounded);
    volley();CHECK(rear.hp<rear.maxHp&&r.hp>wounded&&r.line.streak==1&&r.line.target==duel.uid);
    volley();CHECK(r.line.streak==2);r.dashDir={-1,0};dashArts(r);
    CHECK(!r.line.streak&&r.line.ember==0);
    fresh(6);auto& shard=dummy(2);r.artRank(5)=n;
    volley(4);CHECK(shard.chill>0);r.nShots=0;
    volley(4);
    int fragments=0;for(int i=0;i<r.nShots;++i)fragments+=(r.shots[i].style&ColdShot)!=0;
    CHECK(fragments==r.art(5));
    fresh(7);auto& harvest=dummy(2);r.artRank(4)=r.artRank(5)=n;
    volley(8);CHECK(woundCount(r,harvest.uid)==2);
    restored=r;
    for(int i=0;i<56;++i){projectiles(r,Dt);projectiles(restored,Dt);}
    CHECK(woundCount(r,harvest.uid)==3&&r.nShots==0);
    CHECK(restored.enemies[0].hp==harvest.hp&&woundCount(restored,harvest.uid)==3);
    fresh(8);auto& prey=dummy(2);r.artRank(4)=r.artRank(5)=n;
    volley(6);volley(6);CHECK(active(r)==0);
    volley(6);CHECK(active(r)==r.art(5)&&r.line.target==prey.uid&&r.line.ember>0);
    CHECK(!r.casts&&!r.skill.uses&&!r.dashTime);
}
// Split Shot grants two more projectiles per rank, including the first
// pair for the Paladin whose regular attack in Act I is melee only.
// In assisted aim one of this pair travels straight ahead. Do not count
// side angles to derive the player's number of extra shots.
static void splitShot(){
    constexpr int count[]={1,5,1,2,0,2,3,1,1};
    constexpr float shot[]={23,12,51,14,24,16,19,24,32};
    for(int k=0;k<9;++k)for(int rank=0;rank<=3;++rank)for(bool manual:{false,true}){
        auto& r=fresh(k);
        dummy(2);
        CHECK(wildFen(r.act));
        r.perks[0]=uint8_t(rank);
        Input in{};in.manual=manual;in.aim={1,0};
        r.fire=0;fire(r,in);
        CHECK(r.nShots==count[k]+2*rank);
        int central=0;
        for(int i=0;i<r.nShots;++i){
            const auto& s=r.shots[i];
            const bool added=i<rank||i>=rank+count[k];
            // The Act I solo bonus belongs to the existing core only.
            // The Paladin gains a core here, but has no such bonus.
            const float core=k==2?1.23f*1.16f:k==3||k==6?1.15f:1.f;
            const float base=added?.65f:i==r.nShots/2?core:1.f;
            const float expected=shot[k]*base*(s.crit?2.1f:1.f);
            CHECK(weaponShot(s)&&std::abs(s.dmg-expected)<.001f);
            central+=std::abs(s.vel.y)<.0001f;
            CHECK(bool(s.style&CoreShot)==(i==r.nShots/2));
        }
        if(k==4)CHECK(central==int(!manual&&rank>0));
    }
    std::puts("PASS Split Shot, 9 weapons x ranks 0..3 x assisted and manual aim, spread and damage");
}
static void sources(){
    auto& r=run;
    for(int k=0;k<9;++k){
        fresh(k);auto& e=dummy(1);r.artRank(5)=3;
        for(int i=0;i<15;++i)shoot(r,r.p,{36,0},20,1,-1,Secondary);
        for(int i=0;i<4;++i)projectiles(r,Dt);
        CHECK(!r.criticals&&!r.signature.strikes&&!active(r)&&!woundCount(r,e.uid)&&!r.shield);
        CHECK(!e.mark&&!e.burn&&!e.chill);
        raiseEchoes(r,r.p,3);
        CHECK(active(r)==(k==8?3:0));
        fresh(k);dummy(2);
        for(int j=0;j<360;++j){r.nFx=0;pilot(r,{});projectiles(r,Dt);}
        CHECK(r.dealt>0&&!r.casts&&!r.skill.uses&&!r.dashCD);
    }
    fresh(3);auto& startFoe=dummy(1);auto& endFoe=dummy(8);r.artRank(9)=1;
    Input key{};key.hasTarget=true;key.target=endFoe.p;
    beginPower(r,key);
    CHECK(startFoe.hp==startFoe.maxHp-r.art(9)&&startFoe.hp==endFoe.hp);
    fresh(7);auto& marked=dummy(2);marked.mark=3;
    key={};key.skill=true;technique(r,key);
    CHECK(r.shield==5&&marked.hp==marked.maxHp-297);
    fresh(7);dummy(2).mark=3;r.artRank(9)=3;beginPower(r,{});
    CHECK(!active(r));
    fresh(5);r.artRank(10)=1;technique(r,key);dummy(1).hp=0;
    defeat(r);CHECK(r.skill.active>4&&routeValid(r));
    r.skill.active=4.f+r.art(10)+.1f;CHECK(!routeValid(r));
    r.artRank(10)=255;CHECK(!routeValid(r));
    fresh(4);dummy(1);
    r.imprint.schema=1;r.imprint.slots[0].lines[0]=uint16_t((56<<8)|25);
    volley();CHECK(r.modLock>0&&r.shield==5);
    fresh(0);dummy(2);r.perks[58]=1;
    shoot(r,r.p,{1,0},99,1);shoot(r,r.p,{1,0},99,1,0);
    hurt(r,999,0);
    CHECK(r.hp>0&&r.nShots==1&&!r.shots[0].hostile);
}
static void forgeAndSchools(){
    for(int enabled=0;enabled<=1;++enabled){
        fresh(8);
        run.meta[18]=uint8_t(enabled);
        shoot(run,run.p+V{3.9f,0},{},10,1,0);
        shoot(run,run.p+V{5,0},{},10,1,0);
        Input key{};key.hasTarget=true;key.target=run.p+V{5,0};
        beginPower(run,key);advancePower(run);
        CHECK(run.nShots==2-enabled&&active(run)==3);
        shoot(run,run.p+V{1,0},{},10,1,0);
        advancePower(run);CHECK(run.nShots==3-enabled);
    }
    for(int mask=1;mask<=3;++mask){
        const int heroes[]={0,8,2,3};
        Training kits[4]{};kits[1].forge=kits[3].forge=1u<<7;
        squad.begin(47,heroes,kits);squad.enterAct();
        const float needed=squad.heroes[mask&2?1:0].need;
        CHECK(squad.heroes[1].need<squad.heroes[0].need);
        squad.tick(mask);CHECK(squad.world.need==needed);
        CHECK(group==nullptr);
    }
}
// The co-op fixture also exercises an otherwise silent removal. The first
// gust of Long Winter is no longer a source of Mark. Only a prior Shield
// and the actual amulet allow the ally's Chill to complete the pair.
static void linkedShield(){
    for(int owner=0;owner<=1;++owner)for(int conditions=0;conditions<8;++conditions){
        const bool equipped=conditions&1,protectedAtStart=conditions&2,late=conditions&4;
        const bool marked=equipped&&protectedAtStart;
        const int guest=1-owner;
        int pilots[]={8,8,0,0};pilots[guest]=6;
        Training kits[4]{};
        kits[owner]={(1u<<0)|(1u<<12),1042,4};
        kits[guest]={(1u<<1)|(1u<<5)|(1u<<19),2084,4};
        CHECK(validTraining(kits[0])&&validTraining(kits[1]));
        squad.begin(47,pilots,kits);
        auto& h=squad.heroes[owner];auto& ice=squad.heroes[guest];
        h.fire=ice.fire=30;h.p={};h.spec=2;h.shield=protectedAtStart?4.f:0.f;
        if(equipped)h.gear.pieces[5]=makePiece(6,3);
        for(int i=0;i<3;++i)h.skill.minions[i]={{4.f,float(i-1)},{1,0},8,.95f};
        ice.p={-3,0};ice.perks[30]=1;ice.perks[45]=3;ice.artRank(3)=2;ice.charm=7;
        auto& w=squad.world;w=squad.heroes[0];
        w.waveTime=1;w.spawn=30;w.stage=2;w.nEnemies=w.serial=3;w.waiting=uint16_t(waveSize(w)-3);
        for(int i=0;i<3;++i) {
            auto& e=w.enemies[i];e={};e.uid=i+1;
            e.p=i==2?V{-8,1}:V{4,i==1?7.f:0.f};e.hp=e.maxHp=5000;e.warn=15;
        }
        int shots=0,chain=0,prisons=0;
        for(int t=0;t<360;++t){
            squad.controls[owner].skill=t==32;
            auto& cold=squad.controls[guest];
            cold.cast=t==(late?240:120);cold.hasTarget=true;cold.target={4,0};
            squad.tick(3);
            if(t==32){
                CHECK(w.enemies[0].maxHp-w.enemies[0].hp==(marked?1170:780));
                CHECK((w.enemies[0].mark>0)==marked);
                CHECK(!w.enemies[1].mark&&!w.enemies[2].mark);
                CHECK(h.shield==(protectedAtStart?4.f:equipped?7.f:0.f));
            }
            for(int j=0;j<w.nFx;++j){
                const auto& f=w.fx[j];
                if(f.kind==BoneBurst){CHECK(int(f.owner)==owner);++shots;}
                if(f.kind==Chain&&f.value>0){CHECK(f.c.x==chain);++chain;}
                if(f.kind==StarPrison){
                    CHECK(int(f.owner)==guest&&f.value==3&&std::abs(f.p.x-4)<.25f);
                    ++prisons;
                }
            }
        }
        CHECK(shots==3&&chain==3&&prisons==int(marked&&!late));
        CHECK(squad.scores[owner].damage==(marked?1170:780)&&squad.scores[guest].damage>0);
        CHECK(!group);
    }
    std::puts("PASS Silent Watch and Long Winter in both seat orders, with and without item, Shield and remaining Mark");
}

#include "OmegaSchools.inl"
#include "OmegaBranches.inl"
#include "OmegaMilestones.inl"
#include "OmegaOaths.inl"
int main(){
    oaths();
    linkedShield();
    swordCycle();
    splitShot();
    for(int rank=1;rank<=3;++rank){weapons(rank);branches(rank);}
    std::puts("PASS Shatter and Glacier Heart, 96 cases at 0..7 chilled targets, shield blocked or available, range and caps");
    std::puts("PASS 11 linked + 3 independent pairs x 4 isolation cases x 3 ranks, 0..5 Skeletons, kept and spent, guard cap, stopped and piercing centre shard");
    sources();forgeAndSchools();lessons();pathsOfStudy();lessonPairs();firstPower();afterimage();powerReadouts();milestones();
    std::puts("Nine weapon loops x three ranks, innate attacks, exclusions, return resume, twin centres, forge and revival OK");
}
