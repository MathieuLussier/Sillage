#include "Flight.cpp"
#include <cassert>
#include <cstdio>
using namespace flight;
static Run r;
static Team party;
int main(){
    for(int mode=0;mode<=3;++mode){
        start(r,{},2,7);beginAct(r,0,mode);
        const auto& a=r.act;
        assert(crossing(a)==mode&&a.plan==101);
        int dry=0,free=0,diagonal=0;
        for(int x=-193;x<32;++x)for(int y=-121;y<=121;++y){
            V p{float(x),float(y)};
            if(!onTrail(a,p,.4f))continue;
            ++dry;
            bool clear=true;
            for(int d=0;d<8;++d){
                const V dest=p+angle(Tau*d/8)*6;
                if(len2(walkRoom(r,p,dest,.4f)-dest)>.0001f){clear=false;continue;}
                if(d%2)++diagonal;
            }
            free+=clear;
        }
        int kinds[6]{};
        for(auto& prop:groveObjects(a)){
            ++kinds[int(prop.kind)];
            assert(!onTrail(a,prop.box.p,0));
            assert(onTrail(a,constrainRoom(r,prop.box.p,.4f),.4f));
            auto axis=prop.box.axis;
            const V from=prop.box.p-axis*(prop.box.half.x+1),to=prop.box.p+axis*(prop.box.half.x+1);
            assert(crossesWall(a,from,to,.1f)&&crossesWall(a,to,from,.1f));
            if(onTrail(a,from,.4f))assert(dot(walkRoom(r,from,to,.4f)-prop.box.p,axis)<0);
        }
        printf("map %d dry %d m2, open %d, diagonals %d, solids %zu (cedar %d willow %d snag %d lodge %d grave %d wall %d)\n",
            mode,dry,free,diagonal,groveObjects(a).size(),kinds[0],kinds[1],kinds[2],kinds[3],kinds[4],kinds[5]);
        fflush(stdout);
        for(int i=0;i<SiteCount;++i)assert(onTrail(a,land(a).sites[i].p,.45f));
        for(int i=0;i<encounterCount(a);++i)assert(onTrail(a,encounterPoint(a,i),.45f));
        if(mode){
            assert(dry>38000&&free>12500&&diagonal>120000);
            assert(!a.won()&&valid(r));
            if(mode==3)assert(kinds[3]>=4&&kinds[4]>=6&&kinds[5]>=4);
            if(mode==2)for(auto island:{V{-150,5},V{-80,17},V{-46,79}}){
                auto pos=land(a).sites[0].p;
                for(int n=0;n<1300&&len2(pos-island)>1;++n)
                    pos=walkRoom(r,pos,pos+normal(crossingGuide(a,pos,island)-pos)*.42f,.4f);
                assert(len2(pos-island)<1.01f);
            }
            for(int goal=0;goal<SiteCount;++goal)for(int startSite=0;startSite<SiteCount;++startSite){
                r.act.done=14;
                V pos=land(a).sites[startSite].p;
                const V dest=land(a).sites[goal].p;
                for(int time=0;time<1550&&len2(pos-dest)>1;++time){
                    const auto target=marchWaypoint(a,pos,goal);
                    pos=walkRoom(r,pos,pos+normal(target-pos)*.42f,.4f);
                    assert(onTrail(a,pos,.399f));
                }
                if(len2(pos-dest)>1){printf("stuck %d -> %d at %.2f %.2f\n",startSite,goal,pos.x,pos.y);fflush(stdout);return 2;}
            }
            r.act.done=0;
        }
        const int heroes[]={7,8,1,2};
        party.begin(2222,heroes);party.enterAct(mode);
        assert(crossing(party.world.act)==mode);
        for(int j=0;j<4;++j)assert(crossing(party.heroes[j].act)==mode&&onTrail(party.world.act,party.heroes[j].p,.4f));
        if(mode){
            party.heroes[1].p=land(a).sites[2].p;
            party.tick(3);
            for(int mask:{1,3,15}){
                party.tick(mask);
                for(int j=0;j<4;++j)if(mask&(1<<j)){
                    static Run view;party.view(j,view);
                    assert(crossing(view.act)==mode&&valid(view)&&view.survey.knows(land(a).sites[2].p));
                    assert(!view.survey.knows(land(a).sites[4].p));
                }
            }
            for(int id=0;id<9;++id){
                static Run hero;start(hero,{},111,id);beginAct(hero,0,mode);
                for(int k=0;k<300;++k){
                    Input in{};in.move=normal(V{1,.21f});in.dash=k==26;in.cast=k==122;
                    step(hero,in);assert(valid(hero)&&onTrail(hero.act,hero.p,.399f));
                }
                if(id==8)for(const auto& pet:hero.skill.minions)if(pet.life>0)assert(onTrail(hero.act,pet.p,.299f));
            }
        }
        assert(!gateOpen(a)&&crossesWall(a,{38,-2},{40,-2},.4f));
    }
}
