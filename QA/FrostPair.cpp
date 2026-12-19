// Paired seeds with both seat orders. No fabricated health or skill events.
#include "Flight.cpp"
#include <cassert>
#include <cstdio>
using namespace flight;
static Team team;
static Run view;
int main(int argc,char**){
    const unsigned trials=argc>1?30u:6u;
    double dealt[2]={},active[2]={};
    int down[2]={},won=0;
    for(unsigned trial=0;trial<trials;++trial)for(int swap:{0,1}){
        int ids[]={6+swap,7-swap,0,1};
        team.begin(492+trial*351,ids);team.enterAct();
        for(int frame=0;frame<60*500&&!team.world.route.ending;++frame){
            bool alive=false,up[2]{};
            for(int i:{0,1}){
                team.view(i,view);
                if(frame%120==0)assert(valid(view));
                if(!view.dead){up[i]=true;alive=true;active[i^swap]+=Dt;}
                if(view.reward&&!view.dead)assert(team.pick(i,handNumber(view.act),0,true));
                team.controls[i]=autopilot(view,i);
            }
            if(!alive)break;
            team.tick(3);
            for(int i:{0,1})if(up[i]&&team.heroes[i].dead)++down[i^swap];
        }
        won+=team.world.act.won();
        for(int i:{0,1})dealt[i^swap]+=team.scores[i].damage;
    }
    for(int i:{0,1})std::printf("pilot %d avg damage %.0f, %.1f DPS awake, knockdowns %d\n",6+i,dealt[i]/(trials*2),dealt[i]/active[i],down[i]);
    std::printf("Oracle and Reaper cleared %d/%u, both seat orders\n",won,trials*2);
    assert(won&&dealt[0]>0&&dealt[1]>0);
}
