// Compile with QA/CombatCheck.ps1 -Suite Marches. Does not open a profile.
#include "Flight.cpp"
#include <cassert>
#include <cstdio>
using namespace flight;
static Team team,restored;
static Run view;
static void foundation(int seats){
    const int mask=(1<<seats)-1;
    const int pilots[]={5,8,6,0};
    team.begin(782,pilots);team.enterAct();
    team.tick(mask);
    team.world.xp=team.world.need;
    team.tick(mask);
    assert(!team.world.reward&&team.heroes[0].reward&&team.heroes[1].reward);
    const int saved=team.heroes[1].choice[0];
    assert(team.pick(0,2,1,false)&&team.pick(0,2,-1,false)&&team.pick(0,2,2,true));
    assert(!team.pick(0,2,0,true)&&!team.pick(0,2,3,true));
    team.controls[0].move={1,0};
    for(int i=0;i<48;++i)team.tick(mask);
    assert(team.heroes[0].p.x>-53.f);
    team.world.xp=team.world.need;
    team.tick(mask);
    assert(team.heroes[0].gift==Attunement&&team.heroes[1].choice[0]==saved);
    team.tick(mask&~2);
    assert(!team.pick(1,2,0,true));
    restored=team;
    restored.tick(mask);
    restored.view(1,view);
    assert(view.reward&&view.choice[0]==saved&&valid(view));
    assert(restored.pick(1,2,0,true)&&restored.heroes[1].gift==Attunement);
    assert(!restored.pick(1,2,0,true)&&restored.pick(1,3,2,true));
    assert(restored.heroes[1].resonance.passives[0]);
    for(int i=0;i<seats;++i){restored.view(i,view);assert(valid(view));}
    printf("phase1 %d players: move during draft, queue, stale/replay, drop and resume OK\n",seats);
}
static void rewardsAndChoices(){
    const int ids[]={5,8,4,3};
    team.begin(2149,ids);
    team.enterAct();
    team.world.p=team.heroes[0].p=SitesAct[6].p;
    team.tick(15);
    assert(team.heroes[0].act.taken==64);
    for(int i=1;i<4;++i)assert(team.heroes[i].act.taken==0);
    Collection book;Profile p;int receipt=0;
    team.view(0,view);
    assert(!bankAct(view,book,p,receipt)&&!receipt&&!book.rack.last);
    team.world.xp=team.world.need;
    team.tick(15);
    const int held=team.heroes[3].choice[1];
    assert(team.pick(3,2,1,false));
    assert(team.pick(1,2,0,true));
    for(int n=0;n<46*60;++n){
        for(int i=0;i<4;++i){
            team.view(i,view);
            team.controls[i]=autopilot(view,i);
        }
        team.tick(15);
    }
    team.view(3,view);
    assert(view.seconds>=46&&view.reward&&view.choice[1]==held&&view.stack(held)==0);
    restored=team;
    restored.tick(7);
    restored.tick(15);
    restored.view(3,view);
    assert(view.choice[1]==held&&view.reward);
    assert(restored.pick(3,2,1,true)&&!restored.pick(3,2,1,true));
    restored.view(0,view);
    assert(view.act.taken&64);
    assert(!bankAct(view,book,p,receipt)&&!receipt&&!p.coins);
    puts("phase3: personal pickup, pending gear and 46s unconfirmed hand survive drop and restore, duplicate refused");
}
int main(){
    rewardsAndChoices();
    for(int n=2;n<=4;++n)foundation(n);
    start(view,{},43,0);beginAct(view);
    assert(valid(view)&&!onTrail({80,0}));
    for(auto road:PathsAct){
        auto p=SitesAct[road.a].p,q=SitesAct[road.b].p;
        for(int j=0;j<=100;++j){
            V at=p+(q-p)*(.01f*j);
            assert(onTrail(at,.4f)&&len2(constrainRoom(view,at,.4f)-at)<.001f);
        }
    }
    for(int i=-80;i<=80;++i)for(int j=-48;j<=48;++j){
        V at=constrainRoom(view,{float(i),float(j)},.4f);
        assert(onTrail(at,.399f));
    }
    const int pilots[]={5,8,6,0};
    team.begin(1,pilots);team.enterAct();
    team.heroes[0].p=team.world.p=SitesAct[1].p;
    team.heroes[1].p=SitesAct[5].p;
    team.tick(3);
    assert((team.world.act.started&34)==34);
    assert(team.world.act.live[1]&&team.world.act.live[5]);
    printf("phase2: 12 roads, 15617 projections, simultaneous separated encounters OK\n");
}
