// Compare the same inputs on two builds with -Source and -ArgsTest report.
#include "Flight.cpp"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace flight;
static Team team;
static Run view;
static int crossing(int pilot,bool manual,int sign){
    start(view,{},11213,pilot);beginAct(view);
    view.p=SitesAct[1].p;
    view.waiting=1;
    spawn(view,9,view.p+V{7.75f,0});
    auto& target=view.enemies[0];
    target.uid=sign>0?1:2;
    target.clock=9;
    Input in;in.manual=manual;in.aim={1,0};
    fire(view,in);
    for(int j=0;j<40;++j){
        foes(view,Dt);projectiles(view,Dt);
        if(target.hp<target.maxHp)return 1;
    }
    return 0;
}
static void contracts(){
    const int ids[]={5,8,6,4};
    for(int n=1;n<=4;++n){
        team.begin(4252,ids);team.enterAct();
        for(auto& h:team.heroes)h.p=SitesAct[1].p;
        team.world.p=SitesAct[1].p;
        const int mask=(1<<n)-1;
        team.tick(mask);
        auto& w=team.world;
        assert(w.act.live[1]==(n==1?5:4+2*n));
        auto& e=w.enemies[0];
        const float full=e.maxHp;
        e.hp=full*.45f;
        team.tick(1);
        assert(std::abs(e.hp/e.maxHp-.45f)<.0001f);
        team.tick(mask);
        assert(std::abs(e.hp/full-.45f)<.0001f&&std::abs(e.maxHp-full)<.001f);
    }
    for(int site:{5,8})for(int n=2;n<=4;++n){
        team.begin(54321,ids);team.enterAct();
        team.world.p=team.heroes[0].p=land(team.world.act).sites[site].p;
        const int mask=(1<<n)-1;
        team.tick(mask);
        const auto& mini=team.world.enemies[0];
        const float scaled=mini.maxHp;
        assert(scaled>1480&&guardianShot(team.world)<0);
        team.tick(1);
        assert(std::abs(mini.maxHp-1480)<.01f);
        team.tick(mask);
        assert(std::abs(mini.maxHp-scaled)<.01f);
    }
    puts("OK both mini-bosses scale at 2/3/4 and restore HP capacity across reconnect");
    start(view,{},54321,0);beginAct(view);
    view.p=SitesAct[6].p;
    step(view,{});
    assert((view.act.taken&64)&&view.shield>0);
    view.shield=0;
    step(view,{});
    assert(view.shield==0);
    start(view,{},54321,0);beginAct(view);
    view.act.done=view.act.started=view.act.taken=14;
    view.p=SitesAct[4].p;
    step(view,{});
    assert(view.act.live[4]==1&&guardianShot(view)>=0&&view.nZones==0);
    const float full=view.enemies[0].hp;
    for(int j=0;j<160;++j){
        hit(view,view.enemies[0],999);hurt(view,999,20);
        step(view,{});
        assert(view.nZones==0&&view.hp==view.maxHp&&view.enemies[0].hp==full);
    }
    for(int j=0;j<40;++j)step(view,{});
    assert(guardianShot(view)<0&&view.nZones>=3);
    for(int id:{5,8}){
        for(int wave:{1,4}){
            start(view,{},3012031168u,7);beginAct(view);
            view.p=land(view.act).sites[id].p;view.wave=wave;
            step(view,{});
            assert(guardianShot(view)<0&&view.act.live[id]==1&&view.enemies[0].maxHp>=1480);
            const float hp=view.enemies[0].maxHp;
            int frames=0;
            for(;frames<2400&&view.act.live[id]&&!view.dead;++frames){
                Input in=autopilot(view);in.move=normal(side(view.p-land(view.act).sites[id].p)+V{.1f,.05f});
                if(len2(view.p-land(view.act).sites[id].p)>25)in.move=normal(land(view.act).sites[id].p-view.p);
                step(view,in);
            }
            printf("mini site=%d wave=%d hp=%.0f duration=%.2f heroAlive=%d defeated=%d\n",id,wave,hp,frames*Dt,!view.dead,!view.act.live[id]);
            assert(frames>120);
        }
    }
    printf("OK opening density 5/8/10/12, reconnect HP, single pickup, guardian opening\n");
}
static bool journey(int n,int id,int seed){
    int heroes[]={id,8,6,4};
    team.begin(seed,heroes);team.enterAct();
    int mask=(1<<n)-1;
    auto& r=team.world;
    int active=0,empty=0,total=0,peak=0,guardian=0,begin=0;
    for(int frame=0;frame<60*610&&!r.route.ending;++frame){
        bool up=false;
        for(int i=0;i<n;++i){
            team.view(i,view);
            if(!view.dead)up=true;
            if(view.reward&&!view.dead)assert(team.pick(i,view.act.offered,0,true));
            team.controls[i]=autopilot(view,i);
        }
        if(!up)break;
        team.tick(mask);
        if(frame%120==0){team.view(0,view);assert(valid(view));}
        if((r.act.started&~r.act.done)&14){
            ++active;int alive=r.act.live[1]+r.act.live[2]+r.act.live[3];
            total+=alive;if(!alive)++empty;
            if(peak<alive)peak=alive;
        }
        if(r.act.started&16){if(!guardian)begin=frame;++guardian;}
    }
    printf("team=%d pilot=%d seed=%d win=%d kills=%d level=%d seconds=%d active=%d empty=%.1f%% density=%.2f peak=%d boss=%.2f arrival=%d\n",
        n,id,seed,int(r.act.won()),r.kills,r.level,r.seconds,active/60,100.*empty/(active+1),double(total)/(active+1),peak,guardian/60.,begin/60);
    return r.act.won();
}
int main(int argc,char** argv){
    bool report=argc>1&&std::strcmp(argv[1],"report")==0;
    int predicted=0,manual=0;
    for(int sign:{-1,1})for(int pilot:{0,2,5,6}){
        predicted+=crossing(pilot,false,sign);
        manual+=crossing(pilot,true,sign);
    }
    printf("lateral hits %d/8, fixed manual aim %d/8\n",predicted,manual);
    if(!report){assert(predicted==8&&manual==4);contracts();}
    for(int n=1;n<=4;++n){
        journey(n,5,24918+n);
        journey(n,2,24918+n);
        journey(n,0,24918+n);
    }
}
