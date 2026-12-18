#include "Flight.cpp"
#include <cassert>
#include <cstdio>
using namespace flight;
static Team party{};
static Run view{};
static Profile profile{};
int main(){
    assert(Survey::cell({-208,-224})==0 && Survey::cell({112,224})==-1);
    assert(Survey::cell({111.99999f,223.99998f})==2239);
    for(unsigned seed=1;seed<=4096;++seed){
        start(view,profile,seed,6);beginAct(view);
        const auto& map=land(view.act);
        for(auto& node:map.node)assert(Survey::cell(node)>=0);
        assert(view.survey.knows(view.p)&&!view.survey.knows(map.sites[4].p));
        for(int j=0;j<SiteCount;++j)view.survey.reveal(map.sites[j].p);
        for(int j=0;j<SiteCount;++j)assert(view.survey.knows(map.sites[j].p));
    }
    std::puts("PASS 4096 seeds, survey bounds, hidden guardian and persistent sites");
    int walked=0;
    for(unsigned seed=1;seed<=255;++seed){
        for(int first=1;first<=2;++first){
            start(view,profile,seed,6);beginAct(view);view.act.plan=uint8_t(seed);
            const auto& map=land(view.act);view.p=map.node[0];view.survey=Survey{};
            const auto one=normal(marchWaypoint(view.act,view.p,1)-view.p);
            const auto two=normal(marchWaypoint(view.act,view.p,2)-view.p);
            assert(one.y*two.y<0);
            assert(objectiveOpen(view.act,first)&&!objectiveOpen(view.act,3));
            V origin=view.p;
            for(int j=0;j<1800&&!(view.act.started&(1<<first));++j){
                Input go{};go.move=normal(marchWaypoint(view.act,view.p,first)-view.p);
                step(view,go);
                if(view.dead)break;
            }
            if(!(view.act.started&(1<<first))||!view.survey.knows(map.node[first])||
                 view.survey.knows(map.node[3-first])||!view.survey.knows(origin)){
                std::printf("blocked hero seed=%d first=%d at=%.1f,%.1f flag=%d hp=%.1f\n",
                    seed,first,view.p.x,view.p.y,view.act.started,view.hp);
                return 1;
            }
            ++walked;
            view.act.done=1<<first;
            assert(nearestObjective(view.act,view.p)==3-first&&!objectiveOpen(view.act,3));
            view.act.done=6;assert(objectiveOpen(view.act,3)&&!objectiveOpen(view.act,4));
        }
    }
    std::printf("PASS %d walks with real movement, opposite exits, both orders, other bank hidden\n",walked);
    int ids[]={0,8,6,2};
    party.begin(91321,ids);party.enterAct();party.count=2;
    for(int j=0;j<2;++j)party.heroes[j].p=land(party.world.act).node[j+1];
    party.world.p=party.heroes[0].p;
    party.tick(3);
    assert((party.world.act.started&6)==6&&!(party.world.act.started&8));
    for(int j=0;j<2;++j){
        party.view(j,view);
        assert(view.survey.knows(land(view.act).node[1])&&view.survey.knows(land(view.act).node[2]));
    }
    std::puts("PASS simultaneous fronts, two players and two banks");
    for(int n=2;n<=4;++n){
        party.begin(91321,ids);party.enterAct();party.count=n;
        auto& w=party.world;int mask=(1<<n)-1;
        V a=land(w.act).sites[5].p,b=land(w.act).sites[4].p;
        party.heroes[1].p=a;party.tick(mask);
        for(int j=0;j<n;++j){party.view(j,view);assert(view.survey.knows(a)&&!view.survey.knows(b)&&valid(view));}
        party.heroes[1].p=b;party.tick(mask&~2);
        assert(w.survey.knows(a)&&!w.survey.knows(b));
        party.tick(mask);party.view(1,view);
        assert(view.survey.knows(a)&&view.survey.knows(b));
        assert(!adjustTrial(w,n-1,1)&&!adjustTrial(w,0,2)&&!adjustTrial(w,1,4));
        assert(adjustTrial(w,0,1)&&!adjustTrial(w,4,4)&&!adjustTrial(w,2,13));
        w.nEnemies=2;
        for(int j=0;j<2;++j){auto& e=w.enemies[j];e.type=j?20:2;e.hp=50;e.maxHp=125;}
        for(int j=0;j<5;++j){
            for(int k=0;k<15;++k)assert(adjustTrial(w,n-1,4+j*2));
            assert(w.survey.factor[j]==250&&!adjustTrial(w,0,4+j*2));
            if(!j)assert(w.enemies[1].hp==50);
            party.view(n-1,view);assert(view.survey.factor[j]==250&&view.survey.actor==n-1);
        }
        for(int j=0;j<2;++j)assert(std::abs(w.enemies[j].hp-125)<.01&&std::abs(w.enemies[j].maxHp-312.5f)<.01);
        assert(adjustTrial(w,1,2));
        for(int k=0;k<5;++k)assert(adjustTrial(w,n-1,3));
        assert(!adjustTrial(w,n-1,3)&&adjustTrial(w,0,1));
        for(auto f:w.survey.factor)assert(f==100);
        assert(!w.survey.enabled&&w.survey.knows(a)&&w.survey.sound());
        w.survey.factor[1]=87;assert(!w.survey.sound());
    }
    std::puts("PASS 2/3/4 seats, connected-only reveal, reunion, tuning permission, ratios, bounds and reset");
}
