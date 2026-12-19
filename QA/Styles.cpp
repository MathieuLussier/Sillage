// Attainability through unmodified hands. A style starts with its distinctive
// action AND one of its supports, never three compulsory cards. No equipment.
#include "Flight.cpp"
#include <cassert>
#include <cstdio>
using namespace flight;
struct Plan {int core,one,two,alt;};
static constexpr Plan plans[]={
    {0,3,5,10},{1,6,7,5},{4,5,10,2},{2,8,9,10},{11,8,5,3},
    {0,5,4,2},{1,7,10,8},{2,4,7,0},{6,4,5,7},{3,8,9,11},
    {0,6,4,10},{5,4,3,11},{9,1,8,10},{2,6,10,1},{7,11,10,4},
    {0,8,3,4},{1,6,2,7},{9,8,5,1},{5,4,3,2},{10,11,6,8},
    {0,5,7,8},{3,7,6,1},{2,10,0,5},{11,5,4,2},{8,1,9,6},
    {0,3,4,1},{1,4,5,10},{2,8,5,9},{6,3,9,7},{10,11,5,7},
    {0,8,9,5},{1,5,11,10},{2,7,11,4},{6,9,4,7},{3,7,5,4},
    {4,5,10,11},{0,1,2,11},{2,6,8,3},{7,3,6,11},{9,8,0,6},
    {4,8,2,5},{11,10,5,8},{0,5,7,2},{1,6,9,5},{3,6,1,-20}
};
static_assert(sizeof(plans)/sizeof(Plan)==NPilots*5);
#include "StyleActions.inl"
static Run soloDraw;
static Team team;
static int pairCount[NPilots][12][12],opportunities[NPilots][12],pairBone,boneHands;
static int sameAction,sameRole,roleHands,repeats,deadOffers;
static int priority(int id,Plan p){
    if(p.alt<0&&id==-p.alt)return 2; // Empty army can use Wolf Step instead of an army-dependent art.
    if(!classArt(id))return 0;
    int a=id-NPerks;
    return a==p.core?3:(a==p.one||a==p.two||a==p.alt)?2:0;
}
static bool alternate(const Run& r,Plan p){
    return p.alt<0?r.stack(-p.alt)>0:r.art(p.alt)>0;
}
static bool online(const Run& r,Plan p){
    return r.art(p.core)&&(r.art(p.one)||r.art(p.two)||alternate(r,p));
}
static constexpr int trials=96;
struct Result {int early,active,late,declines,rank,master,miss,hands,first,variants;};
static void trial(int index,int policy,bool coop,unsigned seed,Result& sample,bool explore=false){
    int hero=index/5;
    const auto plan=plans[index];
    if(coop){
        const int ids[]={0,hero,0,0};
        team.begin(seed,ids);team.enterAct();team.connected=3;team.count=2;
    }else{start(soloDraw,{},seed,hero);beginAct(soloDraw);}
    Run& r=coop?team.heroes[1]:soloDraw;
    bool started=false;
    uint32_t player=seed*0x9e3779b9u;
    auto slot=[&]{
        player^=player<<13;player^=player>>17;player^=player<<5;
        return int(player%3);
    };
    for(int level=2;level<=20;++level)for(int extra=0;extra<=int(explore&&(level==3||level==5||level==8));++extra){
        if(extra)earnDiscovery(r.act,level==3?Discovery::Tale:level==5?Discovery::Hunt:Discovery::Vault);
        if(coop){team.world.level=level;team.dealPersonal(1);}
        else if(extra)draft(r);
        else{r.level=r.act.offered=level;actHand(r);}
        assert(r.reward);
        // Separate stream for the simulated player. Matched level picks
        // are unaffected by additional optional stops.
        int pick=extra?int((seed+level)%3):slot();
        if(r.gift==Normal){
            assert(!overdrive(r));
            int best=-1,ids[3]{},n=0;bool progress=false;
            for(int i=0;i<3;++i){
                int j=(int(seed%3)+level+i)%3;
                int id=r.choice[j],rank=r.stack(id);
                assert(rank<cardCap(id));
                const int priorityValue=priority(id,plan);
                progress|=priorityValue!=0;
                if(classArt(id))ids[n++]=id-NPerks;
                int score=(priorityValue?priorityValue*10+(!rank?15:0):0);
                if(policy==2&&!classArt(id))score+=level%4==0?42:9;
                if(policy&&score>best){best=score;pick=j;}
                if(!readyForHand(r,coop?team.world:r,id,elements(r),0))++deadOffers;
            }
            if(seed==1&&policy==1&&!coop&&level<=12)
                std::printf("HAND %d %d %d %d %d %d %d take=%d rank=%d\n",index,int(explore),level,extra,
                    r.choice[0],r.choice[1],r.choice[2],r.choice[pick],r.stack(r.choice[pick])+1);
            if(level<=12){
                ++sample.hands;sample.miss+=!progress;
                for(int j=0;j<3;++j)if(j!=pick&&priority(r.choice[j],plan))++sample.declines;
                if(n==2){
                    ++roleHands;
                    sameAction+=artAction(hero,ids[0])==artAction(hero,ids[1]);
                    sameRole+=cardRole(hero,NPerks+ids[0])==cardRole(hero,NPerks+ids[1]);
                    if(hero==8){++boneHands;pairBone+=ids[0]+ids[1]==1;}
                    for(int a=0;a<ClassCards;++a)if(r.art(a)){
                        ++opportunities[hero][a];
                        for(int j=0;j<n;++j)++pairCount[hero][a][ids[j]];
                    }
                }
                repeats+=r.stack(r.choice[pick])>0;
            }
        }
        if(coop)assert(team.pick(1,uint32_t(handNumber(r.act)),pick,true));else choose(r,pick);
        assert(!r.reward);
        if(!explore&&policy==1&&level<=12&&online(r,plan))prove(r,index);
        if(level==9)sample.early+=online(r,plan);
        if(level==12){
            sample.active+=started||online(r,plan);
            sample.rank+=r.artRank(plan.core)>=2;sample.master+=r.artRank(plan.core)==3;
            sample.variants+=r.art(plan.core)&&alternate(r,plan);
        }
        if(!started&&online(r,plan)){started=true;if(level<=12)sample.first+=level;}
    }
    sample.late+=started;
}
int main(){
    std::puts("seat policy hero style n L9 L12 L20 declines coreII coreIII misses hands firstSum alt");
    for(int mode=0;mode<2;++mode)for(int policy=0;policy<3;++policy)for(int i=0;i<45;++i){
        Result stats{};
        for(unsigned seed=1;seed<=trials;++seed)trial(i,policy,mode!=0,seed,stats);
        std::printf("%d %d %d %d %d %d %d %d %d %d %d %d %d %d %d\n",
            mode,policy,i/5,i%5,trials,stats.early,stats.active,stats.late,stats.declines,
            stats.rank,stats.master,stats.miss,stats.hands,stats.first,stats.variants);
        if(policy==1)assert(stats.active>0&&stats.late>0);
    }
    for(int hero:{2,7,8})for(int a:{0,1,4,5,10})for(int b:{0,1,4,5,10})
        if(a!=b)std::printf("PAIR %d %d %d %d %d\n",hero,a,b,pairCount[hero][a][b],opportunities[hero][a]);
    std::printf("PASS actions %d/%d identical\n",sameAction,roleHands);
    std::printf("PASS roles %d/%d identical, bone pair %d/%d, upgrades %d, invalid %d\n",
        sameRole,roleHands,pairBone,boneHands,repeats,deadOffers);
    assert(!deadOffers);
    if(!verifyActions())return 1;
    for(int mode=0;mode<2;++mode)for(int policy=0;policy<3;++policy)for(int i=0;i<45;++i){
        Result stats{};
        for(unsigned seed=1;seed<=trials;++seed)trial(i,policy,mode!=0,seed,stats,true);
        std::printf("BONUS %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d\n",
            mode,policy,i/5,i%5,trials,stats.early,stats.active,stats.late,stats.declines,
            stats.rank,stats.master,stats.miss,stats.hands,stats.first,stats.variants);
    }
    assert(!deadOffers);
}
