// Reproduce combat effects independently of their eligibility, even if the filter fails.
#include "Flight.cpp"
#include <cassert>
#include <cstdio>
using namespace flight;
static Team duo;
static Run solo;
static int misses;
static int partyBits;
static Run& setup(int hero,bool team){
    int ids[]={0,hero,0,0};
    if(team){duo.begin(47,ids);duo.enterAct();duo.connected=3;duo.count=2;}
    else{start(solo,{},47,hero);beginAct(solo);}
    auto& r=team?duo.heroes[1]:solo;
    partyBits=team?elements(duo.heroes[0]):0;
    assert(!partyBits&&!r.spec&&!r.path&&!r.talents&&!r.resonance.passives[0]&&wideFen(r.act));
    r.nEnemies=1;r.fire=20;r.dir={1,0};r.shield=0;
    auto& e=r.enemies[0];e={};e.uid=++r.serial;e.r=.4f;e.p=r.p+V{1,0};e.hp=e.maxHp=10000;
    return r;
}
static bool allowed(const Run& r,int id,int ally=0){
    return readyForHand(r,r,id,elements(r),ally|partyBits);
}
static void check(bool ok,const char* what,int rank,bool team){
    if(ok)return;
    if(rank==1)std::printf("MISSING %s, %s\n",what,team?"second seat":"solo");
    ++misses;
}
static void verify(int rank,bool team){
    auto& r=setup(2,team);auto& e=r.enemies[0];
    assert(!conductor(r));
    r.artRank(1)=uint8_t(rank);signatureCast(r,e.p);assert(!conductor(r)&&!allowed(r,38));
    setup(2,team);r.artRank(9)=uint8_t(rank);signatureCast(r,e.p);assert(e.hp<10000&&!e.burn);
    for(int id:{7,30,38,57})check(conductor(r)&&allowed(r,id),"Storm Hunt / lightning",rank,team);
    r.perks[38]=1;signatureCast(r,e.p);assert(e.mark>0&&e.burn>0);
    setup(5,team);assert(!allowed(r,39));r.artRank(7)=uint8_t(rank);
    r.nEnemies=2;auto& end=r.enemies[1];end=e;end.uid=++r.serial;end.p=r.p+V{7,0};
    Input in{};in.move={1,0};in.dash=true;pilot(r,in);
    assert(e.mark>0&&!end.mark);in.dash=false;
    for(int i=0;i<12;++i)pilot(r,in);
    assert(end.mark>0&&end.burn>0&&allowed(r,5));
    check((elements(r)&5)==5&&allowed(r,39),"War brand / Pyromancy",rank,team);
    setup(5,team);r.artRank(3)=uint8_t(rank);assert(!allowed(r,39)&&allowed(r,39,4));
    r.artRank(10)=uint8_t(rank);signatureShift(r);float force=1;signatureHit(r,e,force);assert(e.mark>0);
    check(allowed(r,39),"War madness / Pyromancy",rank,team);
    r.artRank(10)=0;r.artRank(11)=uint8_t(rank);assert(allowed(r,39));
    setup(1,team);assert(!allowed(r,6));r.artRank(6)=uint8_t(rank);signatureDash(r);
    assert(e.chill>0&&len2(e.vel)>0&&allowed(r,6));
    setup(8,team);r.artRank(6)=uint8_t(rank);signatureDash(r);assert(e.mark>0&&!allowed(r,39,1));
    r.artRank(9)=uint8_t(rank);r.skill.minions[0]={r.p,r.dir,8,0};signatureCast(r,e.p);
    assert(e.burn>0&&allowed(r,39));
    setup(8,team);r.artRank(3)=uint8_t(rank);shiftArts(r,{});
    assert(e.chill>0);check(allowed(r,6),"Empty legion / frost",rank,team);
    setup(2,team);beginPower(r,{});for(int i=0;i<120;++i)advancePower(r);
    assert(e.mark>0&&allowed(r,NPerks+5)&&allowed(r,NPerks+3));
    setup(2,team);r.artRank(4)=r.artRank(5)=uint8_t(rank);force=1;signatureHit(r,e,force);
    assert(e.mark>0&&force>1);
}
// Eligibility alone could pass while a tier or history filter blocks
// a card completely. Search real normal hands after a controlled pickup.
static void nextHands(){
    for(int seat:{0,1})for(int rank=1;rank<=3;++rank)for(int scenario=0;scenario<5;++scenario){
        int heroes[]={2,5,5,1,8};
        int sources[]={9,7,10,6,6};
        const int want=scenario==0?15:scenario==3?16:32;
        int seen=0;
        for(unsigned seed=1;seed<=4096&&(seen&want)!=want;++seed){
            start(solo,{},seed,heroes[scenario]);beginAct(solo,seat);
            if(scenario==2)solo.artRank(3)=1;
            if(scenario==4)solo.artRank(9)=1;
            solo.artRank(sources[scenario])=uint8_t(rank);
            solo.level=solo.act.offered=4;actHand(solo);
            for(int id:solo.choice){
                constexpr int keys[]={7,30,38,57,6,39};
                for(int j=0;j<6;++j)if(id==keys[j])seen|=1<<j;
            }
        }
        assert((seen&want)==want);
    }
    std::puts("PASS all expected general cards appeared in actual next hands at three ranks on both seat seeds");
}
int main(){
    for(int rank=1;rank<=3;++rank)for(bool team:{false,true})verify(rank,team);
    auto& r=setup(0,false);
    // Saturating an eligible pool is the Act I route into a wind oath.
    r.level=r.act.offered=24;actHand(r);assert(!overdrive(r));
    for(int i=0;i<NPerks;++i)r.perks[i]=3;
    for(int j=0;j<ClassCards;++j)r.artRank(j)=3;
    actHand(r);assert(overdrive(r));
    for(int k=0;k<NPilots;++k){
        setup(k,false);r.pending=9;protect(r,6);assert(!r.shield);
        constexpr int noGuard[]={4,7,-1,10,0,0,2,8,0};
        if(noGuard[k]>=0)check(!allowed(r,NPerks+noGuard[k]),"shield-only under oath",1,false);
        if(k==1)check(!allowed(r,NPerks+10),"iron core under oath",1,false);
        if(k==0)check(allowed(r,NPerks+6),"mixed knockback under oath",1,false);
    }
    std::printf("%s source and eligibility probes, misses=%d\n",misses?"FAIL":"PASS",misses);
    if(!misses)nextHands();
    return misses!=0;
}
