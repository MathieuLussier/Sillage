// Read the draft's real filters and affinities. The SourceProof, OmegaCommon,
// OmegaEquipment and OmegaRules suites separately verify combat effects.
#include "Flight.cpp"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace flight;

static Run r,other;
static int hands=0,proofs=0;
static void reset(int h){
    start(r,{},78431,h);
    beginAct(r);
    r.hp-=12;
    assert(wideFen(r.act));
}
static bool usable(int id,int team=0){
    ++hands;
    const bool admitted=readyForHand(r,r,id,elements(r),team);
    if(!team&&id>=0&&id<NPerks)assert(admitted==soloCandidate(r,id));
    return admitted;
}
static void pairs(){
    int links=0;
    for(int h=0;h<NPilots;++h){
        reset(h);
        for(int a=0;a<ClassCards;++a){
            assert(!connects(r,NPerks+a)&&linkedOwned(r,a)==-1&&!linkedArts(h,a,a));
            const int main=partnerArt(h,a);
            assert(main!=a&&linkedArts(h,a,main));
            for(int b=0;b<ClassCards;++b){
                assert(linkedArts(h,a,b)==linkedArts(h,b,a));
                links+=(a<b&&linkedArts(h,a,b));
                for(int rank=1;rank<=3;++rank){
                    r.artRank(b)=uint8_t(rank);
                    assert(connects(r,NPerks+a)==linkedArts(h,a,b));
                    assert(linkedOwned(r,a)==(linkedArts(h,a,b)?b:-1));
                    assert(usable(NPerks+a)==(b!=a||rank<3));
                    r.artRank(main)=1;
                    assert(linkedOwned(r,a)==main);
                    r.artRank(main)=r.artRank(b)=0;
                }
            }
        }
    }
    std::printf("PASS %d unordered edges; 9 x 12 x 12 x 3 ranks, both directions and 108 priorities\n",links);
}

// Neutral hero, wounded, no cards. Rows are the single item's own triggers.
// From combat (relicHit/Hurt/Kill/Dash/Cast/Shift and starfall). B C M L
// respectively mean Burn, Chill, Mark and Lightning, including combinations.
static constexpr int B=1,C=2,M=4,L=8;
static constexpr int ordinary[Slots][6]={
    {B,C,0,M,B,C},{L,0,M,0,B,C},{B,0,M,0,0,C},
    {B,C,M,0,B,0},{0,C,0,M,B,C},{0,0,L,0,B,M}};
static constexpr int stellar[Slots][3]={
    {B,M,C},{M,C,0},{0,0,0},{M,0,0},{B,0,0},{C,B,0}};
static bool wanted(int id,int own,int team){
    const int together=own|team;
    switch(id){
    case 35:return together&B;
    case 36:return together&C;
    case 37:return (together&3)==3;
    case 38:return own&L;
    case 39:return (own&B)&&(together&M);
    }
    assert(false);return false;
}
static void check(int own){
    const int got=elements(r)|(conductor(r)?8:0);
    if(own!=got)std::fprintf(stderr,"Source mismatch hero=%d expected=%d got=%d\n",r.pilot,own,got);
    assert(got==own);
    for(int ally=0;ally<8;++ally){
        for(int i=35;i<=39;++i){
            const bool ok=wanted(i,own,ally);
            assert(usable(i,ally)==ok);
            if(ok)assert(connects(r,i));
        }
        for(int i:{5,17,45})assert(usable(i,ally)==bool(own&B));
        for(int i:{6,18,31})assert(usable(i,ally)==bool(own&C));
        for(int i:{7,30,57})assert(usable(i,ally)==bool(own&L));
        ++proofs;
    }
}
static void equipment(){
    constexpr int base[]={0,0,M,L,B,0,C,M,0};
    for(int hero=0;hero<NPilots;++hero){
        reset(hero);check(base[hero]);
        for(int flag:{0,1})for(int level:{4,19})for(int oath:{0,9}){
            r.pending=oath;r.imprint.schema=flag;
            for(int slot=0;slot<Slots;++slot)for(int house=1;house<=6;++house){
                auto& piece=r.gear.pieces[slot];
                piece=makePiece(house,level);
                int add=ordinary[slot][house-1];
                if(slot==1&&house==3&&hero==4)add=0; // hammer never strikes from >7m
                if(oath&&((slot==2&&house==6)||(slot==3&&house==5)||(slot==5&&house==6)))add=0;
                int own=base[hero]|add;
                if(flag&&level==19)own|=stellar[slot][(house-1)%3];
                if(slot==5&&house==1&&(own&B))own|=M;
                check(own);
                piece=0;
            }
        }
    }
    reset(0);r.gear.pieces[5]=makePiece(1,4);
    check(0); // cannot merely borrow Burn to guarantee Sun Brand
    r.gear.pieces[1]=makePiece(1,4);
    check(L);
    r.perks[38]=1;
    check(L|B|M);
    r.gear.pieces[1]=0;
    check(0);
    r.gear.pieces[0]=makePiece(4,19);check(M);
    r.imprint.schema=1;check(M|B);
    std::printf("PASS %d combinations of source, ownership, oath, imprint, gear and teammate\n",proofs);
}

static void limits(){
    for(int h=0;h<NPilots;++h){
        reset(h);
        for(int id=0;id<CardCount;++id){
            const bool hurt=usable(id);
            const float before=r.hp;
            r.hp=r.maxHp;
            const bool recovers=id==26||id==44||id==46||id==54;
            assert(usable(id)==(hurt&&!recovers));
            if(h==4&&recovers){
                r.artRank(0)=1;assert(usable(id));r.artRank(0)=0;
            }
            r.hp=before;
            if(classArt(id))r.artRank(id-NPerks)=3;
            else if(id<NPerks)r.perks[id]=3;
            else r.rules.reserved[1]=3;
            assert(!usable(id,7));
            if(classArt(id))r.artRank(id-NPerks)=0;
            else if(id<NPerks)r.perks[id]=0;
            else r.rules.reserved[1]=0;
        }
        other=r;other.act.done=14;other.act.started=142;other.nZones=0;
        for(int i=48;i<=50;++i){
            assert(usable(i)&&!readyForHand(r,other,i,elements(r),0));
            other.nZones=1;other.zones[0].kind=Shrine;other.zones[0].time=1;
            assert(readyForHand(r,other,i,elements(r),0)==(i!=50));
            other.zones[0].time=0;
            assert(!readyForHand(r,other,i,elements(r),0));
        }
    }
    reset(6);
    for(int talent=0;talent<=1;++talent)for(int spec=0;spec<=1;++spec){
        r.talents=talent;r.spec=spec;
        r.perks[6]=0;assert(usable(6)==!(spec&&talent));
        r.perks[6]=1;assert(usable(6));
    }
    std::puts("PASS capped ranks, missing HP, Overheal, team scene, final shrines, optional Chill");
}
static int failures=0;
static void expect(bool ok,int h,int id,const char* label){
    if(ok)return;
    std::fprintf(stderr,"H%d id%d %s\n",h,id,label);
    ++failures;
}
static void gravecall(){
    for(int h:{7,8})for(int level:{4,19}){
        const int n=level==19?2:1;
        reset(h);
        r.gear.pieces[0]=makePiece(3,level);
        r.nEnemies=2;
        for(int i=0;i<2;++i){
            auto& e=r.enemies[i];e={};e.p=r.p+V{1,float(i)};
            e.hp=e.maxHp=5000;e.uid=++r.serial;e.r=.3f;
        }
        float hitDamage=12,life=r.hp;
        for(int i=0;i<6;++i)relicHit(r,r.enemies[0],hitDamage,false,true);
        assert(!legionStatus(r).active&&r.hp==life);
        if(h==8)r.artRank(1)=r.artRank(2)=r.artRank(4)=1;
        r.shield=0;
        relicHit(r,r.enemies[0],hitDamage,false,true);
        const auto army=legionStatus(r);
        if(h==8){
            assert(army.active==n&&army.bones==n&&army.expires==4);
            assert(r.shield==n*r.art(2)&&r.hp==life);
        }else{
            assert(!army.active&&r.hp==life+3*n);
            life=r.hp;
            r.tick=30;
            signatureStep(r);assert(r.hp==life);
            r.artRank(4)=1;
            for(int i=0;i<2;++i)addWounds(r,r.enemies[i].uid,2);
            r.tick=31;signatureStep(r);assert(r.hp==life);
            r.tick=0;signatureStep(r);assert(r.hp==life+n);
            assert(!legionStatus(r).active);
        }
    }
    std::puts("PASS Gravecall: seven hits, two Bleed victims but one drain, Skeletons, Bones and Shield");
}
static void affinities(){
    // Links change weight only. Check positive and negative cases for all slots.
    for(int h=0;h<NPilots;++h){
        reset(h);
        for(int slot=0;slot<Slots;++slot)for(int house=1;house<=6;++house){
            r.gear.pieces[slot]=makePiece(house,4);
            for(int a=0;a<ClassCards;++a){
                const bool bonus=(h==8&&slot==5&&house==4&&a<=1)||
                    (h==7&&slot==0&&house==3&&a==4)|| // Lifesteal from Bleed is a separate trigger
                    (h==8&&slot==0&&house==3&&(a==0||a==1||a==2||a==4))||
                    (h==2&&slot==1&&house==3&&(a==0||a==3||a==5));
                const bool match=connects(r,NPerks+a);
                expect(match==bonus,h,NPerks+a,match?"spurious equipment link":"missing equipment link");
                assert(usable(NPerks+a));
            }
            r.gear.pieces[slot]=0;
        }
    }
    reset(8);r.gear.pieces[0]=makePiece(3,4);
    for(int a:{2,4})expect(independentTrigger(r,NPerks+a,passiveSources(r)),8,NPerks+a,"Gravecall raises Skeletons without casting");
    reset(2);r.gear.pieces[1]=makePiece(3,4);
    for(int a:{3,5})expect(independentTrigger(r,NPerks+a,passiveSources(r)),2,NPerks+a,"long shots apply Mark");
    reset(3);r.gear.pieces[1]=makePiece(1,4);
    expect(independentTrigger(r,63,passiveSources(r)),3,63,"weapon critical chain");
    reset(3);
    expect(!independentTrigger(r,38,passiveSources(r)),3,38,"only manual Lightning");
    r.artRank(4)=1;
    expect(independentTrigger(r,38,passiveSources(r)),3,38,"Arc Overload");
    reset(1);r.spec=2;
    expect(!independentTrigger(r,35,passiveSources(r)),1,35,"only manual Burn");
    r.perks[5]=1;
    expect(independentTrigger(r,35,passiveSources(r)),1,35,"Dragon Blood");
    reset(2);r.path=1;
    expect(!independentTrigger(r,39,passiveSources(r)),2,39,"no autonomous Mark");
    r.artRank(4)=1;
    expect(independentTrigger(r,39,passiveSources(r)),2,39,"Stalk");
    if(!failures)std::puts("PASS equipment links, manual and automatic sources");
}

// Contexts for the internal access map. One change at a time. The grants
// below keep HP fixed to isolate changes in the source and link predicates.
// Real hands with unmodified rewards are recorded separately in OmegaRuns.
struct Snapshot {
    bool eligible,preferred,independent;
};
static Snapshot state(int id,int allies=0){
    const bool ok=usable(id,allies);
    return {ok,ok&&connects(r,id),ok&&independentTrigger(r,id,passiveSources(r))};
}
static void contexts(){
    for(int h=0;h<NPilots;++h){
        reset(h);
        Snapshot base[CardCount]{};
        const float hp=r.hp;
        for(int i=0;i<CardCount;++i){
            base[i]=state(i);
            const auto s=base[i];
            r.hp=r.maxHp;const bool full=usable(i);r.hp=hp;
            r.pending=9;const bool oath=usable(i);r.pending=0;
            std::printf("BASE %d %d %d %d %d %d %d %d\n",h,i,full,s.eligible,oath,
                        usable(i,7),s.preferred,s.independent);
        }
        auto scenario=[&](char kind,int index){
            for(int i=0;i<CardCount;++i){
                if(kind=='C'&&index==i)continue;
                const auto s=state(i),prev=base[i];
                if(s.eligible&&!prev.eligible)std::printf("OPEN %d %d %c %d\n",h,i,kind,index);
                if(s.preferred&&!prev.preferred&&prev.eligible)std::printf("BIAS %d %d %c %d\n",h,i,kind,index);
                if(s.independent&&!prev.independent&&prev.eligible)std::printf("FREE %d %d %c %d\n",h,i,kind,index);
            }
        };
        for(int i=0;i<4;++i){
            r.spec=i+1;scenario('S',i);r.spec=0;
            r.path=i+1;scenario('P',i);r.path=0;
        }
        for(int id=0;id<PieceCount;++id){
            auto& item=r.gear.pieces[gearSlotOf(id)];
            r.imprint.schema=1;
            item=makePiece(gearHouseOf(id),4);scenario('G',id);
            item=makePiece(gearHouseOf(id),19);scenario('L',id);
            item=0;r.imprint.schema=0;
        }
        for(int id=0;id<CardCount;++id)if(base[id].eligible){
            assert(usable(id));
            advanceCard(r,id);
            scenario('C',id);
            reset(h);
        }
    }
}
int main(int argc,char** argv){
    pairs();equipment();limits();gravecall();affinities();
    std::printf("Eligibility reads %d, mismatches %d\n",hands,failures);
    if(argc==2&&!failures){
        assert(std::strcmp(argv[1],"map")==0);
        contexts();
    }
    return failures?1:0;
}
