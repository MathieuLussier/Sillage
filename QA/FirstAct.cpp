// Fixed-step play-throughs without modifying health, positions, clocks or enemies.
#include "Flight.cpp"
#include <cassert>
#include <cstdio>
using namespace flight;
static Team test;
static Run view;
static bool play(int count,int pilot,unsigned seed){
    int ids[]={pilot,8,6,4};
    test.begin(seed,ids);
    test.enterAct();
    const int mask=(1<<count)-1;
    for(int frame=0;frame<60*600;++frame){
        bool alive=false;
        for(int i=0;i<count;++i){
            test.view(i,view);
            if(frame%17==0&&!valid(view)){
                printf("INVALID frame=%d seat=%d pilot=%d level=%d act=%d wave=%d\n",frame,i,pilot,view.level,view.act.done,view.wave);
                assert(false);
            }
            if(!view.dead)alive=true;
            if(view.reward&&!view.dead)assert(test.pick(i,view.act.offered,0,true));
            test.controls[i]=autopilot(view,i);
        }
        if(!alive||test.world.route.ending)break;
        test.tick(mask);
    }
    const auto& w=test.world;
    if(w.seconds>=598){
        printf("stalled at %f,%f %.2f left %d live %d\n",w.p.x,w.p.y,w.act.progress[3],w.nEnemies,w.act.live[3]);
        for(int i=0;i<w.nEnemies&&i<10;++i)printf("enemy %d site %d hp %.1f pos %.1f %.1f\n",w.enemies[i].type,int(w.act.origins[i]),w.enemies[i].hp,w.enemies[i].p.x,w.enemies[i].p.y);
    }
    printf("players=%d first=%d seconds=%d kills=%d level=%d done=%d won=%d\n",count,pilot,w.seconds,w.kills,w.level,w.act.done,int(w.act.won()));
    for(int i=0;i<count;++i){
        test.view(i,view);
        assert(valid(view));
        Collection book;
        Profile profile;
        int receipt=0;
        assert(bankAct(view,book,profile,receipt)==w.act.won());
        if(w.act.won())assert(receipt==30&&book.rack.sound()&&book.blade==-1&&book.cloak==-1);
        int coins=profile.coins;
        assert(!bankAct(view,book,profile,receipt)&&coins==profile.coins);
    }
    return w.act.won();
}
static bool solo(int pilot,bool explore){
    start(view,{},11367+pilot,pilot);beginAct(view);
    constexpr int stops[]={1,5,1,6,2,7,3,8,3,4};
    int index=0,ford=0;
    for(int frame=0;frame<60*750&&!view.dead&&!view.route.ending;++frame){
        if(view.reward)choose(view,0);
        Input in=autopilot(view);
        if(explore){
            int site=stops[index];
            V delta=land(view.act).sites[site].p-view.p;
            if(index<9&&(view.act.taken&(1<<site))&&len2(delta)<36){
                site=stops[++index];delta=land(view.act).sites[site].p-view.p;
            }
            if(site!=4){
                V target=marchWaypoint(view.act,view.p,site);
                const float phase=frame*Dt*1.32f;
                if((view.act.loot&(1<<site))!=0)target=view.act.cache[site];
                else if((view.act.started&(1<<site))&&!(view.act.done&(1<<site))){
                    target=target+angle(phase)*4.1f;
                    if(view.act.progress[site]>=1&&in.hasTarget)target=in.target;
                }
                // Walk the uncharted bend both ways. No test-only teleport.
                if(index==3||index==4){
                    const int offset=index==3?0:3;
                    if(ford<offset+3){
                        target=Backwater[index==3?ford:5-ford];
                        if(len2(target-view.p)<.64f)++ford;
                    }
                    in.dash=false;
                }
                in.move=normal(target-view.p);
                if(len2(delta)<196)in.dash=false;
            }
        }
        step(view,in);
        if(frame%41==0)assert(valid(view));
    }
    printf("solo pilot=%d detours=%d seconds=%d level=%d kills=%d done=%d bag=%d won=%d\n",pilot,int(explore),view.seconds,view.level,view.kills,view.act.done,view.act.taken,int(view.act.won()));
    assert(valid(view));
    Collection book;Profile profile;int receipt=0;
    if(!view.act.won()){
        assert(!bankAct(view,book,profile,receipt)&&!receipt&&book.rack.last==0&&profile.coins==0);
        return false;
    }
    assert(bankAct(view,book,profile,receipt));
    const int coins=profile.coins;
    assert(!bankAct(view,book,profile,receipt)&&coins==profile.coins&&book.rack.sound());
    finish(profile,view);assert(valid(profile));
    return !explore||receipt==510;
}
int main(){
    int wins=0;
    for(int pilot=0;pilot<NPilots;++pilot)wins+=play(1,pilot,24915+pilot);
    printf("solo team model wins=%d/9\n",wins);
    for(int n=2;n<=4;++n)assert(play(n,5,24918+n));
    int direct=0,complete=0;
    for(int i=0;i<NPilots;++i)direct+=solo(i,false);
    for(int i:{5,4,8,0})complete+=solo(i,true);
    printf("solo %d/9 direct and %d/4 with every detour\n",direct,complete);
    return !wins||!direct||!complete?1:0;
}
