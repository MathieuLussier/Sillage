// Focused directors: count actual registered enemies, never requested pack sizes.
#include "Flight.cpp"
#include <cassert>
#include <cstdio>
using namespace flight;
static Team party;
static Run backup;
static constexpr int ids[]={7,8,2,4};

static Run& setup(int map,int seats){
    party.begin(2,ids);
    party.enterAct(map);
    party.count=seats;party.connected=(1<<seats)-1;
    group=seats>1?&party:nullptr;
    auto& r=party.world;r.act.patrol=100;
    return r;
}
static void position(Run& r,V p){
    r.p=p;
    for(int j=0;j<4;++j)party.heroes[j].p=p+V{0.f,j*.25f};
}
static void clearSite(Run& r,int site,int except=-1){
    // Splitters give birth on defeat. Count their children separately.
    for(int pass=0;pass<2;++pass){
        for(int j=0;j<r.nEnemies;++j)
            if(r.act.origins[j]==site&&r.enemies[j].type!=except)r.enemies[j].hp=0;
        defeat(r);
        r.nFx=0;
    }
}
static int countGuards(int map,int seats,int site,bool original){
    Run& r=setup(map,seats);auto& a=r.act;
    if(original)a.terrain=uint16_t(CrossingBase+map);
    const int bit=1<<site;
    int guards=0;
    for(int depth=0;depth<2;++depth){
        position(r,chamber(a,site,depth));wakeHall(r,site);
        const int n=a.live[site];guards+=n;
        assert(hallStep(a,site)==depth+1&&n>0);
        if(!original)for(int i=0;i<r.nEnemies;++i)if(a.origins[i]==site){
            assert(!nearMarch(r,r.enemies[i].p,2.8f));
            assert(onTrail(a,r.enemies[i].p,.35f));
        }
        clearSite(r,site);assert(!a.live[site]&&!(a.loot&bit));
    }
    position(r,land(a).sites[site].p);
    int peaks=0;
    for(int t=0;t<1400&&!(a.done&bit);++t){
        marchStep(r);
        guards+=a.live[site];peaks=higher(peaks,a.live[site]);
        if(a.live[site])assert(!(a.loot&bit));
        clearSite(r,site);
    }
    std::printf("map=%d seats=%d site=%d old=%d count=%d peakPulse=%d beats=%d kills=%d\n",
        map,seats,site,int(original),guards,peaks,a.beat[site],r.kills);
    assert((a.done&bit)&&(a.loot&bit)&&!a.live[site]);
    assert(a.beat[site]==(site==6?3:original?5:14));
    group=nullptr;
    return guards;
}
static void hunt(int map,int seats,int site){
    Run& r=setup(map,seats);auto& a=r.act;
    const int bit=1<<site,leader=site==5?16:18;
    auto centre=land(a).sites[site].p;
    position(r,centre);marchStep(r);assert(a.live[site]==1);
    // Independent side quest clocks must survive the reinforcement timer.
    a.next[site]=2.3f;
    for(int j=0;j<165;++j)reinforceHunt(r,site,centre,seats);
    assert(a.next[site]==2.3f&&a.live[site]>1);
    for(int j=0;j<r.nEnemies;++j)if(a.origins[j]==site&&r.enemies[j].type!=leader)
        assert(!nearMarch(r,r.enemies[j].p,3.6f));
    clearSite(r,site,leader);assert(a.live[site]==1&&!(a.done&bit));
    const float wait=a.cache[site].x;
    position(r,land(a).sites[0].p);
    for(int j=0;j<400;++j)marchStep(r);
    assert(a.live[site]==1&&a.cache[site].x==wait);
    position(r,centre);
    for(int j=0;j<450;++j)marchStep(r);
    assert(a.live[site]>1);
    for(int j=0;j<2200;++j)reinforceHunt(r,site,centre,seats);
    assert(a.live[site]<=7+3*seats);
    for(int j=0;j<r.nEnemies;++j)if(r.enemies[j].type==leader&&a.origins[j]==site)r.enemies[j].hp=0;
    defeat(r);
    const int alive=a.live[site];const V loot=a.cache[site];
    assert(alive>0&&a.progress[site]==1&&!(a.done&bit));
    for(int j=0;j<800;++j)marchStep(r);
    assert(a.live[site]==alive&&!(a.loot&bit));
    position(r,land(a).sites[0].p); // Avoid automatic chest pickup.
    clearSite(r,site);
    assert((a.done&bit)&&(a.loot&bit)&&len2(a.cache[site]-loot)<.02f);
    group=nullptr;
}
int main(){
    setvbuf(stdout,nullptr,_IONBF,0);
    int draws[4]{};
    for(unsigned seed=1;seed<=30000;++seed)++draws[rolledCrossing(seed)];
    std::printf("Draws A %d B %d C %d\n",draws[1],draws[2],draws[3]);
    for(int m=1;m<=3;++m)assert(draws[m]>9500&&draws[m]<10500);
    for(unsigned seed=1;seed<51;++seed){
        party.begin(seed,ids);party.enterAct(RandomCrossing);
        auto& r=party.world;
        const int picked=rolledCrossing(seed);
        assert(expedition(r.act)&&crossing(r.act)==picked&&r.rng==(seed|1u));
        for(int j=0;j<4;++j){
            party.view(j,backup);assert(crossing(backup.act)==picked&&valid(backup));
            assert(crossing(party.heroes[j].act)==picked);
        }
        constexpr int defaults[]={120,90,130,120,180};
        assert(!r.survey.enabled&&applyTrial(r,0,1));
        for(int k=0;k<5;++k){
            assert(r.survey.factor[k]==defaults[k]);assert(applyTrial(r,1,4+2*k));
        }
        backup=r;assert(valid(backup)&&applyTrial(r,1,2));
        for(int k=0;k<5;++k)assert(r.survey.factor[k]==defaults[k]&&backup.survey.factor[k]==defaults[k]+10);
        assert(applyTrial(r,0,3)&&applyTrial(r,0,1)&&!r.survey.enabled&&r.survey.factor[0]==120);
        assert(applyTrial(backup,0,1));
        for(int k=0;k<5;++k)assert(backup.survey.factor[k]==defaults[k]);
    }
    for(int map=1;map<=3;++map)for(int seats=1;seats<=4;++seats){
        for(int site:{6,7}){
            int before=countGuards(map,seats,site,true);
            int after=countGuards(map,seats,site,false);
            assert(2*after>=5*before&&after<=3*before);
        }
        for(int site:{5,8})hunt(map,seats,site);
    }
    std::puts("PASS expedition, shared defaults, repeat hunts, clocks, retreat, late chests and hall budgets");
}
