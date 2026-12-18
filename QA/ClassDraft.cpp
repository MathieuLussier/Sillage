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
        assert(id>=0&&id<CardCount&&hero.stack(id)<MaxRank);
        for(int i=0;i<j;++i)assert(hero.choice[i]!=id);
        if(id>=NPerks)slot=slot<0?j:3;
    }
    return slot;
}
static void measureHands(){
    int dealt=0,balanced=0,withArt=0,repeat=0,placement[3]{};
    auto& r=draftRun;
    for(int p=0;p<NPilots;++p)for(unsigned seed=1;seed<=128;++seed){
        start(r,{},seed,p);beginAct(r);
        int last[2]={-1,-1};
        for(int level=2;level<=12;++level){
            r.level=r.act.offered=level;
            actHand(r);
            if(level==3||level==7||level==5||level==9){
                assert(r.gift==(level==5?Calling:level==9?Evolution:Attunement));
                choose(r,0);continue;
            }
            const int slot=artSlot(r);
            ++dealt;
            if(slot>=0)++withArt;
            if(slot>=0&&slot<3){
                ++balanced;
                ++placement[slot];
                const int art=r.choice[slot];
                int& prior=last[r.premium];
                if(art==prior)++repeat;
                assert(art!=prior||r.stack(NPerks+((art-NPerks)^1))==MaxRank);
                prior=art;
            }else assert(false);
            choose(r,(level+int(seed))%3);
        }
    }
    std::printf("Act I: %d hands, %d with arts, %d with one art plus two shared, same-tier repeats %d. Positions %d %d %d\n",
        dealt,withArt,balanced,repeat,placement[0],placement[1],placement[2]);
}

static void depletedDecks(){
    auto& r=draftRun;
    for(int p=0;p<NPilots;++p)for(int rare=0;rare<2;++rare){
        start(r,{},733,p);beginAct(r);
        r.level=rare?6:4;
        r.line.ranks[rare*2]=MaxRank;
        actHand(r);
        int slot=artSlot(r);
        assert(slot>=0&&slot<3&&r.choice[slot]==NPerks+rare*2+1);
        r.line.ranks[rare*2+1]=MaxRank;
        actHand(r);
        assert(artSlot(r)==-1);
        for(auto& level:r.perks)level=MaxRank;
        r.perks[10]=0;
        actHand(r);
        assert(!overdrive(r)&&artSlot(r)==3);
        r.perks[10]=MaxRank;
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
            const int at=artSlot(h);
            assert(at>=0&&at<3);
            const int id=h.choice[at];
            assert(t.pick(i,2,at,true)&&h.stack(id)==1);
            assert(!t.pick(i,2,at,true));
            assert(t.pick(i,3,0,true));
            const int next=artSlot(h);
            assert(next>=0&&next<3&&h.choice[next]!=id&&h.act.offered==4);
        }
        t.dealPersonal(3);
        assert(t.heroes[3].rng==saved&&t.heroes[3].choice[0]==waiting&&t.heroes[3].act.offered==2);
    }
}
static void signatures(){
    auto& r=draftRun;
    constexpr int aspects[]={4,1,2,6,4,1,6,6,2};
    constexpr int fusion[]={SoulFire,SteamBurst,StarPrison,StarPrison,SoulFire,SteamBurst,StarPrison,StarPrison,SteamBurst};
    for(int p=0;p<NPilots;++p)for(int rank=1;rank<=MaxRank;++rank){
        start(r,{},113,p);
        r.line.ranks[3]=uint8_t(rank);
        assert((elements(r)&aspects[p])==aspects[p]);
        r.waiting=4;
        r.dashDir={1,0};
        spawn(r,0,{1,0});
        auto& foe=r.enemies[0];
        foe.maxHp=foe.hp=10000;
        if(p==0||p==4||p==8)foe.burn=2;
        if(p==1||p==5)foe.chill=2;
        if(p==2)foe.mark=2;
        Input in{};
        switch(p){
        case 0:case 1:case 8:shiftArts(r,in);break;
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
        assert(r.resonance.fusion==1+fusion[p]-SteamBurst);
        assert(pairing(foe)==fusion[p]);
        const float before=foe.hp;
        fuse(r,foe);assert(before==foe.hp);
    }
}
int main(){
    measureHands();
    depletedDecks();
    parties();
    signatures();
    std::puts("PASS 9 heroes, depleted tiers, four independent drafts and 27 signature fusions.");
}
