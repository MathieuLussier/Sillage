// Fixed-step play-throughs without modifying health, positions, clocks or enemies.
#include "Flight.cpp"
#include <cassert>
#include <cstdio>
using namespace flight;
static Team test;
static Run view;
// Follow the geography from the starting bank. A personal reward on the far
// side of a chamber has to be reached, even by the second visitor.
static Input detour(const Run& h,int site,int frame,int seat){
    auto in=autopilot(h,seat);
    const V centre=land(h.act).sites[site].p;
    const float d2=len2(centre-h.p);
    V target=d2<sq(12.f)?centre:marchWaypoint(h.act,h.p,site);
    if(dungeon(h.act,site)&&hallStep(h.act,site)<2&&len2(chamber(h.act,site,0)-h.p)<sq(40.f))
        target=chamber(h.act,site,hallStep(h.act,site));
    const float phase=frame*Dt*1.32f+seat*1.57f;
    if((h.act.loot&(1<<site))!=0&&d2<sq(19.f))target=h.act.cache[site];
    else if(d2<sq(15.f)&&(h.act.started&(1<<site))&&!(h.act.done&(1<<site))){
        target=centre+angle(phase)*4.1f;
        if(h.act.progress[site]>=1&&in.hasTarget)target=in.target;
    }
    in.move=normal(target-h.p);
    if(d2<196||len2(target-h.p)<64)in.dash=false;
    return in;
}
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
            if(view.reward&&!view.dead)assert(test.pick(i,handNumber(view.act),0,true));
            test.controls[i]=autopilot(view,i);
        }
        if(!alive||test.world.route.ending)break;
        test.tick(mask);
    }
    const auto& w=test.world;
    assert(w.seconds<600);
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
static bool solo(int pilot,bool explore,bool reverse=false){
    start(view,{},11367+pilot,pilot);beginAct(view);
    constexpr int stops[]={1,5,1,6,2,7,3,8,3,4};
    int index=0;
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
                in=detour(view,site,frame,0);
            }
        }
        if(reverse&&!(view.act.done&4))in=detour(view,2,frame,0);
        if(reverse&&!(view.act.done&6))assert(!(view.act.started&2));
        step(view,in);
        if(reverse&&((view.act.done&6)==2))assert(false);
        if(reverse&&(view.act.done&6)!=6)assert(!(view.act.started&8));
        if(frame%41==0)assert(valid(view));
    }
    if(reverse)std::printf("Crossroads first: ");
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
static bool raid(unsigned seed,int swap){
    const int ids[]={swap?6:8,swap?8:6,0,0};
    test.begin(seed,ids);test.enterAct();
    const auto& act=test.world.act;
    int picked[2]{},tick=0,first=0;
    for(;tick<240*60;++tick){
        int alive=0;
        for(int i=0;i<2;++i){
            test.view(i,view);
            if(!(tick%60))assert(valid(view));
            if(view.dead)continue;
            ++alive;
            if(view.reward)assert(test.pick(i,handNumber(view.act),0,true));
            if(view.act.taken&128){
                if(!picked[i])picked[i]=tick;
                test.controls[i]={};
            }else test.controls[i]=detour(view,7,tick,i);
        }
        if(!alive||(picked[0]&&picked[1])||
           (first&&(test.heroes[0].dead||test.heroes[1].dead)&&
            (picked[0]||picked[1])))break;
        test.tick(3);
        if((act.done&128)&&!first)first=tick;
    }
    if(first)assert(hallStep(act,7)==2);
    for(int i=0;i<2;++i)if(picked[i]){
        // A dungeon drop is provisional until the act has actually ended.
        assert(first>0&&picked[i]>=first);
        test.view(i,view);
        Collection book;Profile profile;int receipt=0;
        assert(!bankAct(view,book,profile,receipt)&&receipt==0);
    }
    printf("duo 8+6 seed=%u swap=%d keeper=%d halls=%d finish=%.1fs claim=%.1fs,%.1fs elapsed=%ds down=%d\n",
        seed,swap,int(cryptKeeper(act)),hallStep(act,7),first*Dt,picked[0]*Dt,picked[1]*Dt,tick/60,
        int(test.heroes[0].dead)+int(test.heroes[1].dead));
    assert(tick<240*60);
    return picked[0]&&picked[1];
}
int main(){
    setvbuf(stdout,nullptr,_IONBF,0);
    int wins=0;
    for(int pilot=0;pilot<NPilots;++pilot)wins+=play(1,pilot,24915+pilot);
    printf("solo team model wins=%d/9\n",wins);
    // The harder act can wipe a party. Exercise each composition, including
    // the original berserker run. Every party size must still seal the act.
    for(int n=2;n<=4;++n){
        int clears=0;
        for(int hero:{5,2,0})clears+=play(n,hero,24918+n);
        assert(clears>0);
    }
    int direct=0,complete=0;
    for(int i=0;i<NPilots;++i)direct+=solo(i,false);
    for(int i:{5,4,8,0})complete+=solo(i,true);
    printf("solo %d/9 direct and %d/4 with every detour\n",direct,complete);
    int reverse=0;
    for(int i:{5,4,8,0})reverse+=solo(i,false,true);
    std::printf("PASS order Crossroads, Watch, Gate, guardian: %d/4 victories\n",reverse);
    assert(reverse>0);
    int chests=0;
    for(unsigned seed:{141u,582u,619u,912u})for(int swap:{0,1})chests+=raid(seed,swap);
    printf("duo both heroes collected the dungeon chest in %d/8 trials\n",chests);
    return !wins||!direct||!complete||!chests?1:0;
}
