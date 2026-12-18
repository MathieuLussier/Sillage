// All plans, including the legacy map. Verify real collision, not just graph connectivity.
#include "Flight.cpp"
#include <cassert>
#include <cstdio>
using namespace flight;
static Run r{},view{};
static Team team{};
static Profile profile{};
int main(){
    int variations[4]{},seen[256]{},routes=0;
    for(unsigned seed=1;seed<4096;++seed){
        start(r,profile,seed,6);beginAct(r);
        assert(r.act.plan==fenPlan(seed)&&r.act.plan&&valid(r));
        ++seen[r.act.plan];
        actHand(r,0,3);
        for(int id:r.choice)assert(id!=TwinSouls);
    }
    for(int k=0;k<=255;++k){
        assert(!k||seen[k]);r.act.plan=uint8_t(k);
        int danger=0;
        for(int i=0;i<supplyCount(r.act);++i){
            assert(onTrail(r.act,supplyAt(r.act,i),.45f));
            danger+=haunted(r.act,i);
        }
        if(k)assert(danger>=1&&danger<=3);
        ++variations[int(cryptKeeper(r.act))*2+int(drownedVault(r.act))];
        r.act.done=14;r.act.next[3]=0;
        for(int site=1;site<SiteCount;++site)for(int i=0;i<SiteCount;++i){
            auto p=land(r.act).sites[i].p;
            const auto target=land(r.act).sites[site].p;
            for(int j=0;j<510&&len2(p-target)>sq(fenRadius(r.act,site));++j){
                auto dir=normal(marchWaypoint(r.act,p,site)-p);
                p=walkRoom(r,p,p+dir*.45f,.4f);
            }
            if(len2(p-target)>sq(fenRadius(r.act,site))){
                std::printf("blocked plan=%d %d -> %d at %.2f %.2f\n",k,i,site,p.x,p.y);
                return 1;
            }
            ++routes;
        }
    }
    for(int n:variations)assert(n==64);
    // Isolate the encounter director. Clear each pack instantly to ensure
    // that the final kill, not a timeout, releases the correct treasure.
    for(int k=1;k<=4;++k){
        int guardians=0,locks=0;
        for(int site:{5,6,7,8}){
            start(r,profile,21,6);beginAct(r);r.act.plan=uint8_t(k);
            r.p=land(r.act).sites[site].p;r.act.patrol=55;
            const int bit=1<<site;
            for(int n=0;n<900&&!(r.act.done&bit);++n){
                r.invuln=2;r.p=land(r.act).sites[site].p;
                step(r,{});
                assert(guardianShot(r)<0&&valid(r));
                if(r.reward)choose(r,0);
                for(int j=0;j<r.nEnemies;++j){
                    if(r.act.origins[j]==site&&r.enemies[j].type>=15)++guardians;
                    r.enemies[j].hp=0;
                }
            }
            if(site==6)locks=r.act.beat[6];
            if((r.act.done&bit)&&!(r.act.taken&bit)){
                r.p=r.act.cache[site];collectMarch(r);
            }
            if(!(r.act.done&bit))std::fprintf(stderr,"plan %d site %d started %d progress %.3f live %d beat %d\n",k,site,r.act.started,r.act.progress[site],r.act.live[site],r.act.beat[site]);
            assert((r.act.done&bit)&&(r.act.taken&bit)&&!r.act.live[site]);
        }
        assert(guardians==2+int(cryptKeeper(r.act)));
        assert(locks==(drownedVault(r.act)?3:0));
    }
    std::puts("PASS four encounter variants, 2/3 mini-bosses without cutscenes, 1/2 dungeons, lock and reward release");
    int ids[]={6,1,7,8};
    for(int size=2;size<=4;++size){
        team.begin(5294,ids);team.enterAct();
        team.connected=(1<<size)-1;team.count=size;
        const auto& a=team.world.act;
        int slot=0;while(!haunted(a,slot))++slot;
        for(int seat=0;seat<size;++seat){
            team.heroes[seat].p=supplyAt(a,slot);
            if(!seat)team.world.p=team.heroes[seat].p;
            team.tick(team.connected);
            for(int j=0;j<size;++j){
                team.view(j,view);
                assert(view.act.plan==a.plan&&valid(view));
                assert(bool(view.act.beat[0]&(1<<slot))==(j<=seat));
            }
            assert(team.world.nEnemies==2);
        }
        team.tick(1);team.tick((1<<size)-1);
        team.view(1,view);
        assert(view.act.plan==a.plan&&(view.act.beat[0]&(1<<slot))&&team.world.nEnemies==2);
    }
    start(r,profile,9,6);beginAct(r);
    auto& guard=r.enemies[0];
    guard={};guard.uid=1;guard.type=5;guard.hp=guard.maxHp=500;guard.p=r.p+V{1,0};guard.dir={-1,0};
    r.nEnemies=1;hit(r,guard,100,false,true);
    assert(guard.hp==452);
    guard.dir={1,0};hit(r,guard,100,false,true);assert(guard.hp==352);
    guard.chill=1;guard.dir={-1,0};hit(r,guard,100,false,true);assert(guard.hp==252);
    guard.hp=3;hit(r,guard,50,false,true);
    assert(r.dealt==251&&r.fx[r.nFx-1].value==3);
    start(r,profile,9,6);beginAct(r);
    r.act.done=r.act.started=14;r.p=land(r.act).sites[4].p;r.act.patrol=45;
    marchStep(r);assert(r.act.live[4]==1);
    r.act.next[4]=Dt;marchStep(r);assert(r.act.beat[4]==1&&r.nZones>=3&&r.nEnemies==1);
    r.act.next[4]=Dt;marchStep(r);assert(r.act.live[4]==1&&r.nEnemies==4);
    r.enemies[0].hp=0;step(r,{});assert(r.act.won()&&r.route.ending&&valid(r));
    std::puts("PASS guard angle, chilled guard, effective damage, burial warning, summons and immediate victory");
    std::puts("PASS personal supply, one shared ambush, reconnect 2/3/4");
    std::printf("PASS 4095 seeds, 255 new plans + legacy, 4 encounter combinations, %d routes\n",routes);
}
