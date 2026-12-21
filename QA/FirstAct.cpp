// Fixed-step play-throughs without modifying health, positions, clocks or enemies.
#include "Flight.cpp"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace flight;
static Team test;
static Run view;
#include "Detour.inl"
static bool play(int count,int pilot,unsigned seed,int study=0,int column=0){
    int ids[]={pilot,8,6,4};
    test.begin(seed,ids);
    test.enterAct(study);
    const int mask=(1<<count)-1;
    int down[4]{},began=0;
    float entering[4]{};
    float kingHP=0;

    for(int frame=0;frame<60*600;++frame){
        bool alive=false;
        for(int i=0;i<count;++i){
            test.view(i,view);
            if(frame%17==0&&!valid(view)){
                printf("INVALID frame=%d seat=%d pilot=%d level=%d act=%d wave=%d\n",frame,i,pilot,view.level,view.act.done,view.wave);
                assert(false);
            }
            if(!view.dead)alive=true;
            if(view.reward&&!view.dead){
                const int slot=column<test.options(i)?column:0;
                assert(test.pick(i,handNumber(view.act),slot,true));
            }
            test.controls[i]=autopilot(view,i);
        }
        if(!alive||test.world.route.ending)break;
        test.tick(mask);
        if((test.world.act.started&16)&&!began){
            began=frame/60;
            for(int i=0;i<count;++i)entering[i]=test.heroes[i].hp+test.heroes[i].shield;
        }
        for(int i=0;i<count;++i)if(test.heroes[i].dead&&!down[i])down[i]=frame/60;
        for(int j=0;j<test.world.nEnemies;++j){
            const auto& foe=test.world.enemies[j];if(foe.type==20)kingHP=100*foe.hp/foe.maxHp;
        }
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
        if(!w.act.won()&&began)std::printf("  hero=%d boss=%ds life+shield=%.0f down=%ds dealt=%.0f healing=%.0f boss_left=%.1f%%\n",
            view.pilot,began,entering[i],down[i],test.scores[i].damage,test.scores[i].heals,kingHP);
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
static bool solo(int pilot,bool explore,bool reverse=false,int trial=0,int column=0,int budget=750){
    const unsigned seed=11367+pilot+trial*1009;
    start(view,{},seed,pilot);beginAct(view);
    constexpr int stops[]={1,5,1,6,2,7,3,8,3,4};
    int index=0;
    float guardianLife=0,entry=0;
    for(int frame=0;frame<60*budget&&!view.dead&&!view.route.ending;++frame){
        if(frame==60*750)std::printf(" overtime(%d,%d,%.1f,%.1f,%.1f)",index,view.kills,view.p.x,view.p.y,guardianLife);
        if(view.reward){
            const int pick=view.gift==Normal?column:0;
            if(reverse||explore)std::printf(" %d:%d",view.gift,view.choice[pick]);
            choose(view,pick);
            assert(!view.reward);
        }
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
        for(int j=0;j<view.nEnemies;++j)if(view.enemies[j].type==20){
            if(!entry)entry=view.hp+view.shield;
            guardianLife=100*view.enemies[j].hp/view.enemies[j].maxHp;
        }
        if(reverse&&((view.act.done&6)==2))assert(false);
        if(reverse&&(view.act.done&6)!=6)assert(!(view.act.started&8));
        if(frame%41==0)assert(valid(view));
    }
    if(reverse||explore)std::printf(" entry %.0f left %.1f%% parry=%d in=%.0f healed=%.0f blocked=%.0f hits=%d critical=%d ",
        entry,guardianLife,view.parries,view.incoming,view.healing,view.blocked,view.lastHit,view.criticals);
    std::printf("seed=%u column=%d ",seed,column);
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
// Repeat the historical test with the same map sequence and no redraws.
// Each column policy affects ordinary offers only. The first trial in
// column zero contains the original solo controls, with no hand selection.
static int routes(){
    int expired=0;
    for(int i=0;i<NPilots;++i)for(int route=0;route<3;++route)for(int column=0;column<3;++column){
        int victories=0,boss=0,stalled=0;
        for(int trial=0;trial<16;++trial){
            victories+=solo(i,route==1,route==2,trial,column,1500);
            boss+=bool(view.act.started&16);
            stalled+=!view.dead&&!view.route.ending;
        }
        std::printf("ROUTE %d %d %d %d %d %d %d\n",i,route,column,16,boss,victories,stalled);
        expired+=stalled;
    }
    std::printf("Completed 1296 trials, %d timeouts\n",expired);
    return expired?1:0;
}
int main(int argc,char** argv){
    setvbuf(stdout,nullptr,_IONBF,0);
    if(argc==2&&!std::strcmp(argv[1],"crossings")){
        bool allReachable=true;
        for(int map=1;map<=3;++map){
            int clears=0;
            for(unsigned seed:{2u,24920u}){
                std::printf("Terrain %c, seed=%u, solo then pairs with Necromancer\n",'A'+map-1,seed);
                int soloWins=0;
                for(int pilot=0;pilot<NPilots;++pilot)soloWins+=play(1,pilot,seed,map);
                std::printf("Terrain %c, seed=%u, single clears %d/%d\n",'A'+map-1,seed,soloWins,NPilots);
                int wins=0;
                for(int pilot=0;pilot<NPilots;++pilot)if(pilot!=8)wins+=play(2,pilot,seed,map);
                std::printf("Terrain %c, seed=%u, pair clears %d/%d\n",'A'+map-1,seed,wins,NPilots-1);
                clears+=wins;
            }
            // Retain the original first-card sample as a separate measurement.
            // Compare every other fixed selection on exactly the same pairs.
            std::printf("Terrain %c, column=1, pair clears %d/16\n",'A'+map-1,clears);
            for(int column:{1,2}){
                int other=0;
                for(unsigned seed:{2u,24920u})for(int pilot=0;pilot<NPilots;++pilot)
                    if(pilot!=8)other+=play(2,pilot,seed,map,column);
                std::printf("Terrain %c, column=%d, pair clears %d/16\n",'A'+map-1,column+1,other);
                clears+=other;
            }
            allReachable&=clears>0;
        }
        assert(allReachable);
        return 0;
    }
    if(argc==2&&!std::strcmp(argv[1],"routes"))return routes();
    // Additional diagnostic. Keep the original three-party gate below.
    if(argc==2&&!std::strcmp(argv[1],"groups")){
        for(int n=2;n<=4;++n){
            int wins=0;
            for(int pilot=0;pilot<NPilots;++pilot)wins+=play(n,pilot,24918+n);
            std::printf("GROUP %d players, all first heroes, fixed route %d/%d\n",n,wins,NPilots);
        }
        return 0;
    }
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
    std::printf("Order Crossroads, Watch, Gate, guardian: %d/4 victories\n",reverse);
    assert(reverse>0);
    int chests=0;
    for(unsigned seed:{141u,582u,619u,912u})for(int swap:{0,1})chests+=raid(seed,swap);
    printf("duo both heroes collected the dungeon chest in %d/8 trials\n",chests);
    return !wins||!direct||!complete||!chests?1:0;
}
