// Reproduce combat effects independently of their eligibility, even if the filter fails.
#include "Flight.cpp"
#include <cassert>
#include <cstdio>
using namespace flight;
static Team duo;
static Run solo,receipt;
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
    setup(2,team);r.artRank(9)=uint8_t(rank);signatureCast(r,e.p);
    assert(r.nShots==r.art(9)&&e.hp==10000);
    for(int id:{7,30,38,57})check(!conductor(r)&&!allowed(r,id),"Thorn Ring is not lightning",rank,team);
    setup(5,team);assert(!allowed(r,39));r.artRank(7)=uint8_t(rank);
    r.nEnemies=2;auto& end=r.enemies[1];end=e;end.uid=++r.serial;end.p=r.p+V{7,0};
    Input in{};in.move={1,0};in.dash=true;pilot(r,in);
    assert(!e.mark&&!end.mark);in.dash=false;
    for(int i=0;i<12;++i)pilot(r,in);
    assert(end.hp<10000&&!end.mark&&!end.burn&&!allowed(r,5));
    check(!elements(r)&&!allowed(r,39),"Hard Landing cannot open Pyromancy",rank,team);
    setup(1,team);assert(!allowed(r,6));r.artRank(6)=uint8_t(rank);
    assert(!allowed(r,6));r.path=1;beginPower(r,{});advancePower(r);
    assert(e.chill>0&&allowed(r,6));
    setup(8,team);r.artRank(6)=uint8_t(rank);signatureDash(r);assert(!e.mark&&!allowed(r,39,1));
    r.artRank(9)=uint8_t(rank);r.skill.minions[0]={r.p,r.dir,8,0};signatureCast(r,e.p);
    assert(e.hp<10000&&!e.burn&&!allowed(r,39));
    setup(8,team);r.artRank(3)=uint8_t(rank);shiftArts(r,{});
    assert(!e.chill&&r.nShots==r.art(3));check(!allowed(r,6),"Empty legion cannot open frost",rank,team);
    setup(2,team);beginPower(r,{});for(int i=0;i<120;++i)advancePower(r);
    assert(e.mark>0&&allowed(r,NPerks+5)&&allowed(r,NPerks+3));
    setup(2,team);r.artRank(4)=r.artRank(5)=uint8_t(rank);
    Shot arrow{};arrow.dmg=1;arrow.source=-1;
    impactShot(r,arrow,e);assert(e.mark>0&&!r.nShots);
    impactShot(r,arrow,e);assert(r.nShots==2);
    impactShot(r,arrow,e);assert(r.nShots==2);
    setup(3,team);r.perks[38]=rank;lightning(r,r.p,1,18);
    check(e.burn==r.rankValue(38)&&!e.mark&&allowed(r,35)&&!allowed(r,39)&&allowed(r,39,4),
        "Conductor supplies only personal Burn",rank,team);
    setup(0,team);r.artRank(3)=uint8_t(rank);parryArts(r);
    swing(r,r.dir,{2,1},false);assert(e.hp<10000&&conductor(r)&&allowed(r,38));
    setup(6,team);assert(allowed(r,37,1)&&!allowed(r,39,5));
}
// Eligibility alone could pass while a tier or history filter blocks
// a card completely. Search real normal hands after a controlled pickup.
static void nextHands(){
    for(int seat:{0,1})for(int rank=1;rank<=3;++rank)for(int scenario=0;scenario<5;++scenario){
        int heroes[]={0,4,7,1,8};
        int sources[]={3,7,10,6,6};
        const int want=scenario==0?15:scenario==3?16:32;
        int seen=0;
        for(unsigned seed=1;seed<=4096&&(seen&want)!=want;++seed){
            start(solo,{},seed,heroes[scenario]);beginAct(solo,seat);
            if(scenario==1)solo.gear.pieces[2]=makePiece(3,4);
            if(scenario==2)solo.gear.pieces[0]=makePiece(1,4);
            if(scenario==3)solo.path=1;
            if(scenario==4){solo.gear.pieces[0]=makePiece(1,4);solo.gear.pieces[3]=makePiece(3,4);}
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
// A discovery is recorded once per common card at the end of a run.
// No higher rank, class art or one-use reserve counts a second time.
static void records(){
    for(int hero=0;hero<NPilots;++hero){
        Profile book{};
        for(int n:{0,19,20,49,50,NPerks}){
            auto& h=setup(hero,false);
            for(int j=0;j<ClassCards;++j)h.artRank(j)=3;
            for(int j=0;j<n;++j)h.perks[j]=uint8_t(1+j%3);
            h.rules.reserved[1]|=3;
            finish(book,h);
            assert(book.found==((uint64_t(1)<<n)-1));
            assert(bool(book.goals&(1u<<17))==(n>=20));
            assert(bool(book.goals&(1u<<18))==(n>=50));
            assert(valid(book));
        }
    }
    std::puts("PASS Chronicles: common cards only, one per ID, achievements at 20 and 50");
}
// A saturated Act I hand is unusual. Force its pool closed without setting
// the overdrive flag by hand. Both the host and guest keep personal gains.
static void oaths(){
    int cases=0;
    for(int seat=0;seat<=1;++seat)for(int slot=0;slot<3;++slot)for(int level:{4,6}){
        setup(0,true);
        auto& h=duo.heroes[seat];
        h.shield=12;h.hp=5;
        h.pending=2;h.act.offered=level-1;duo.world.level=level;
        h.shards.collected=7;duo.world.coins=13;
        for(int j=0;j<NPerks;++j)h.perks[j]=3;
        for(int j=0;j<ClassCards;++j)h.artRank(j)=3;
        if(seat==0)personal(duo.world,h);
        duo.dealPersonal(seat);
        assert(h.reward&&overdrive(h)&&h.premium==(level==6));
        const int wind=h.choice[slot]+1;
        const auto token=uint32_t(handNumber(h.act));
        assert(wind!=2&&duo.pick(seat,token,slot,false));
        duo.view(seat,solo);
        assert(solo.pending==2&&solo.hp==5&&solo.shield==12&&solo.coins==20);
        const auto seed=solo.rng;
        const auto preview=previewOath(solo,slot,receipt);
        assert(solo.rng==seed&&solo.reward&&solo.hp==5&&solo.pending==2&&solo.coins==20);
        assert(preview.card==-1&&preview.coins==(level==6?10:0)&&preview.shield==(wind==9?-12:0));
        assert(duo.pick(seat,token,slot,true));
        assert(!duo.pick(seat,token,slot,true));
        duo.view(seat,solo);
        assert(!solo.reward&&solo.pending==wind&&solo.hp==5+(level==6?18:0)+h.rankValue(54));
        assert(solo.shield==(wind==9?0:12));
        assert(solo.hp==5+preview.hp&&solo.coins==20+preview.coins);
        assert(h.shards.collected==7+(level==6?10:0)&&!h.coins);
        assert(!duo.pick(seat,token,slot,true));
        duo.view(seat,solo);assert(solo.coins==20+preview.coins);
        duo.view(1-seat,solo);
        assert(!solo.pending&&solo.coins==13);
        ++cases;
    }
    std::printf("PASS %d personal oath payments, preview, confirmation, repeated commands and other seat\n",cases);
    int tests=0;
    for(int hero=0;hero<NPilots;++hero)for(int wind=1;wind<=WindCount;++wind)
    for(int missing:{0,1,2,3})for(bool full:{false,true})for(bool reserve:{false,true}){
        auto& h=setup(hero,false);
        h.shield=15;h.hp=full?h.maxHp:5;
        if(reserve)h.rules.reserved[1]|=1;
        for(int j=0;j<NPerks;++j)h.perks[j]=3;
        for(int j=0;j<ClassCards;++j)h.artRank(j)=3;
        constexpr int universal[]={8,9,11};
        for(int j=0;j<missing;++j)h.perks[universal[j]]=2;
        h.reward=true;h.heat=1;h.gift=Normal;h.choice[0]=wind-1;
        h.premium=true;h.coins=7;
        const auto rng=h.rng;
        const auto proof=previewOath(h,0,receipt);
        assert(h.rng==rng&&h.coins==7&&h.shield==15&&h.reward&&h.pending==0&&h.hp==(full?h.maxHp:5));
        assert(proof.card==(missing==1||missing==2?8:-1));
        assert(proof.card<0||proof.rank==3);
        const float gain=18.f+h.rankValue(54);
        const float guard=wind==9?-15.f:full&&hero==4?(reserve?55.f:45.f):0.f;
        if(proof.coins!=10||proof.hp!=(full?0.f:gain)||std::abs(proof.shield-guard)>=.001f){
            std::fprintf(stderr,"hero=%d wind=%d missing=%d full=%d max=%g cap=%g coins=%d hp=%g/%g shield=%g/%g\n",
                hero,wind,missing,int(full),h.maxHp,h.shieldCap(),proof.coins,proof.hp,gain,proof.shield,guard);
            assert(false);
        }
        choose(h,0);
        assert(!h.reward&&h.pending==wind&&h.coins==17&&h.hp==receipt.hp&&h.shield==receipt.shield);
        for(int j=0;j<ArtEnd;++j)assert(h.stack(j)==receipt.stack(j));
        ++tests;
    }
    std::printf("PASS %d oath projections, optional last rank, full and low health, both Shield caps, all heroes\n",tests);
    for(int rank=1;rank<=3;++rank)for(int offer:{Normal,Attunement,Calling,Evolution}){
        auto& h=setup(0,false);
        h.perks[54]=uint8_t(rank);h.hp=1;h.reward=true;
        h.gift=offer;h.choice[0]=offer==Attunement?int(Tempo):0;
        choose(h,0);
        assert(!h.reward&&h.hp==1+(offer==Normal?h.rankValue(54):0));
    }
}

// The last free rank must still have a use on the party's map. A hero's
// personal Act has only their rewards. The world owns all sites and zones.
static void lastRank(){
    int cases=0,mismatch=0;
    for(int seat:{0,1})for(int card:{48,49,50})for(int stage:{0,1,2})for(int slot=0;slot<3;++slot){
        setup(0,true);
        auto& h=duo.heroes[seat];
        auto& w=duo.world;
        h.act.offered=5;w.level=6;
        for(int j=0;j<NPerks;++j)h.perks[j]=3;
        for(int j=0;j<ClassCards;++j)h.artRank(j)=3;
        h.rules.reserved[1]=3;h.perks[card]=2;
        if(stage){
            w.act.started|=142;
            if(stage==1){
                auto& z=w.zones[w.nZones++];z={};z.kind=Shrine;z.time=1;
            }else w.act.done|=14;
        }
        if(seat==0)personal(w,h);
        duo.dealPersonal(seat);
        assert(h.reward&&overdrive(h)&&h.premium);
        const bool granted=stage!=2&&!(card==50&&h.choice[slot]+1==9);
        duo.view(seat,solo);
        const auto preview=previewOath(solo,slot,receipt);
        assert(preview.card==(granted?card:-1));
        assert(duo.pick(seat,handNumber(h.act),slot,true));
        duo.view(seat,solo);
        if(solo.stack(card)!=2+int(granted)||solo.stack(card)!=receipt.stack(card))++mismatch;
        ++cases;
    }
    std::fprintf(stderr,"Last rank: %d party previews, %d mismatches with confirmation\n",cases,mismatch);
    assert(!mismatch);
}
int main(){
    records();oaths();lastRank();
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
