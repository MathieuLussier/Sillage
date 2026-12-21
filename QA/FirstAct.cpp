// Fixed-step play-throughs without modifying health, positions, clocks or enemies.
#include "Flight.cpp"
#include "RoutePilot.h"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace flight;
static Team test;
static Run view;
#include "Detour.inl"
enum class Walk { Legacy, Road, Arena, Whole, Company, Pursuit };
struct Coverage {
    int steps=0,useful=0,melee=0,following=0;
    Input approach(const Run& h,int seat,const journeytest::Rescues& allies){
        auto action=journeytest::walk(h,seat,&allies);
        if(h.dead||h.reward||guardianShot(h)>=0)return action;
        const Enemy* target=nullptr;
        for(int i=0;i<h.nEnemies;++i)if(h.enemies[i].type==20&&h.enemies[i].hp>0)target=&h.enemies[i];
        if(!target)return action;
        const auto w=attackProfile(h);
        const V toward=target->p-h.p;
        const float d2=len2(toward);
        ++steps;
        if(d2<=sq(autoReach(h,w)+target->r))++useful;
        if(w.arc.x&&d2<=sq(w.arc.x+target->r))++melee;
        // The centre of the clearing is not the target. Follow the moving
        // opponent between warnings, stopping within weapon reach. Give
        // up pursuit for a downed player, the body or an incoming attack.
        for(int j=0;j<4;++j)if(j!=seat&&allies.marker[j].time>=2.f&&
            len2(h.p-allies.positions[j])<sq(7.5f))return action;
        if(action.dash||!action.hasTarget)return action;
        for(int j=0;j<h.nEnemies;++j)if(&h.enemies[j]!=target&&h.enemies[j].hp>0&&
            len2(h.p-h.enemies[j].p)<sq(h.enemies[j].r+2.f))return action;
        for(int j=0;j<h.nShots;++j)if(h.shots[j].hostile&&len2(h.p-h.shots[j].p)<sq(6.f))return action;
        const float range=target->r+(w.arc.x?std::max(w.arc.x-.7f,1.f):4.5f);
        const float dist=std::sqrt(d2);
        if(dist<target->r+1.1f)return action;
        const V aim=normal(toward);
        const V preferred=dist>range?aim:side(aim)*(seat%2?-1.f:1.f);
        const auto next=walkRoom(h,h.p,h.p+preferred*stride(h)*.35f,.4f);
        for(int i=0;i<h.nZones;++i){
            const auto& z=h.zones[i];
            if(!timedDamage(z)&&z.kind!=Drain)continue;
            if((z.kind==Drain?drainDelay(z):z.time)<.76f&&
               (journeytest::boundary(z,h.p)<2.f||journeytest::boundary(z,next)<1.4f))return action;
        }
        ++following;
        action.move=preferred;
        return action;
    }
};
static bool play(int count,int pilot,unsigned seed,int study=0,int column=0,bool selectCards=false,Walk approach=Walk::Legacy){
    int ids[]={pilot,8,6,4};
    test.begin(seed,ids);
    test.enterAct(study);
    const int mask=(1<<count)-1;
    int down[4]{},began=0;
    Coverage usage[4]{};
    float entering[4]{};
    float kingHP=0;

    for(int frame=0;frame<60*600;++frame){
        bool alive=false;
        journeytest::Rescues allies{};
        if(approach==Walk::Company||approach==Walk::Pursuit)for(int i=0;i<count;++i){
            allies.positions[i]=test.heroes[i].p;
            allies.marker[i]=test.rescues[i];
        }
        for(int i=0;i<count;++i){
            test.view(i,view);
            if(frame%17==0&&!valid(view)){
                printf("INVALID frame=%d seat=%d pilot=%d level=%d act=%d wave=%d\n",frame,i,pilot,view.level,view.act.done,view.wave);
                assert(false);
            }
            if(!view.dead)alive=true;
            if(view.reward&&!view.dead){
                const int preferred=selectCards?journeytest::pick(view):column;
                const int slot=preferred<test.options(i)?preferred:0;
                assert(test.pick(i,handNumber(view.act),slot,true));
            }
            const bool arena=(view.act.started&16)!=0;
            const bool steer=approach==Walk::Whole||(arena?approach==Walk::Arena:approach==Walk::Road);
            if(approach==Walk::Pursuit&&arena)test.controls[i]=usage[i].approach(view,i,allies);
            else if(approach==Walk::Company)test.controls[i]=journeytest::walk(view,i,&allies);
            else test.controls[i]=steer?journeytest::walk(view,i):autopilot(view,i);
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
    if(approach==Walk::Pursuit)for(int i=0;i<count;++i){
        const auto& c=usage[i];
        std::printf("RANGE seat=%d live=%d reach=%d arc=%d tracking=%d\n",i,c.steps,c.useful,c.melee,c.following);
    }
    if(w.seconds>=598){
        std::printf("seed=%u players=%d first=%d control=%d started=%d done=%d boss_left=%.1f%%\n",
            seed,count,pilot,int(approach),w.act.started,w.act.done,kingHP);
        for(int i=0;i<count;++i){
            const auto& h=test.heroes[i];
            std::printf("  seat=%d x=%.2f y=%.2f hp=%.1f down=%ds\n",i,h.p.x,h.p.y,h.hp,down[i]);
        }
        printf("stalled at %f,%f %.2f left %d live %d\n",w.p.x,w.p.y,w.act.progress[3],w.nEnemies,w.act.live[3]);
        for(int i=0;i<w.nEnemies&&i<10;++i)printf("enemy %d site %d hp %.1f pos %.1f %.1f\n",w.enemies[i].type,int(w.act.origins[i]),w.enemies[i].hp,w.enemies[i].p.x,w.enemies[i].p.y);
    }
    assert(w.seconds<600);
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
    if(argc==2&&!std::strcmp(argv[1],"historic3")){
        // The original three teams, seed, equipment and success condition.
        // Cross choice and movement independently. No result in columns
        // 1..3 can compensate for a failure in the historical control.
        int original=0;
        for(int policy=0;policy<4;++policy){
            const bool cards=(policy&1)!=0,avoid=(policy&2)!=0;
            int clears=0;
            for(int hero:{5,2,0})clears+=play(3,hero,24921,0,0,cards,avoid?Walk::Whole:Walk::Legacy);
            std::printf("HISTORIC3 seed=24921 choices=%d movement=%d clears=%d/3\n",int(cards),int(avoid),clears);
            if(!policy)original=clears;
        }
        return original>0?0:1;
    }
    if(argc==2&&!std::strcmp(argv[1],"historic4")){
        int original=0;
        for(int hero:{5,2,0})original+=play(4,hero,24922);
        std::printf("HISTORIC4 seed=24922 clears=%d/3\n",original);
        return original>0?0:1;
    }
    if(argc==2&&(!std::strcmp(argv[1],"company")||!std::strcmp(argv[1],"pursuit"))){
        const bool pursuit=!std::strcmp(argv[1],"pursuit");
        // Same route, time budget, parties and first slot as the witness.
        // Move and rescue using the same public state as the Journey pilot.
        for(int n=4;n>=2;--n){
            int clears=0;
            for(int hero:{5,2,0})clears+=play(n,hero,24918+n,0,0,false,pursuit?Walk::Pursuit:Walk::Company);
            std::printf("%s players=%d seed=%d clears=%d/3\n",pursuit?"PURSUIT":"COMPANY",n,24918+n,clears);
            if(!clears)return 1;
        }
        return 0;
    }
    if(argc==2&&!std::strcmp(argv[1],"outside4")){
        // Same chapter, seed, four slots, first card and time budget as the
        // failed control. The only independent variable is when steering
        // honours marked dangers. Do not fold results into the control.
        int whole=0;
        for(Walk approach:{Walk::Arena,Walk::Road,Walk::Whole}){
            int clears=0;
            for(int hero:{5,2,0})clears+=play(4,hero,24922,0,0,false,approach);
            std::printf("STEP4 seed=24922 road=%d arena=%d clears=%d/3\n",
                int(approach!=Walk::Arena),int(approach!=Walk::Road),clears);
            if(approach==Walk::Whole)whole=clears;
        }
        return whole>0?0:1;
    }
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
    // Additional fixed-route diagnostic. Never use other heroes as substitutes.
    if(argc==2&&!std::strcmp(argv[1],"groups")){
        for(int n=2;n<=4;++n){
            int wins=0;
            for(int pilot=0;pilot<NPilots;++pilot)wins+=play(n,pilot,24918+n);
            std::printf("GROUP %d players, all first heroes, fixed route %d/%d\n",n,wins,NPilots);
        }
        return 0;
    }
    // Run only the remaining independent controls when a group assertion
    // aborted the standard suite. Never qualify this subset as a full run.
    const bool tailOnly=argc==2&&!std::strcmp(argv[1],"aftergroups");
    if(tailOnly)std::puts("SUBSET solo and raid only");
    if(!tailOnly){
        int wins=0;
        for(int pilot=0;pilot<NPilots;++pilot)wins+=play(1,pilot,24915+pilot);
        printf("solo team model wins=%d/9\n",wins);
        if(!wins)return 1;
        // The harder act can wipe a party. Exercise each composition, including
        // the original berserker run. Every party size must still seal the act.
        for(int n=2;n<=4;++n){
            int clears=0;
            // The quartet adds the hammer. Its melee range follows the
            // moving opponent, not the centre of an empty clearing. Leave the
            // duo and historic trio untouched. "historic4" retains the old
            // control at the same threshold for independent reporting.
            const auto movement=n==4?Walk::Pursuit:Walk::Legacy;
            for(int hero:{5,2,0})clears+=play(n,hero,24918+n,0,0,false,movement);
            std::printf("GATE players=%d tracking=%d clears=%d/3\n",n,int(movement==Walk::Pursuit),clears);
            assert(clears>0);
        }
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
    return !direct||!complete||!chests?1:0;
}
