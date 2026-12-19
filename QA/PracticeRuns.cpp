// Single-threaded deterministic balance sample. Matched maps and routes.
// Paired new/experienced profiles. First card, same seed, no equipment.
#include "Flight.cpp"
#include <cstdio>
#include <cstring>
#include <cassert>
using namespace flight;
static Run view;
static Team party;
struct Stats {int wins=0,stalled=0,fusions=0,seconds=0,deaths=0,rounds=0,clearTime=0,bossTime=0;};
// Separate from the standard benchmark. Track only observed events.
// A nearest target change is not evidence of a deliberate player decision.
struct Reading{
    int frames=0,changes=0,silent=0,parries=0,attacked=0,casts=0,exposed=0;
    float incoming=0,metres=0;
};
static void match(Stats& stats,int hero,int players,int index,bool trained,bool frostLegion=false,Reading* read=nullptr,int limit=600){
    const unsigned seed=48267+1549*index;
    const int lane=index%3;
    const int tree=9<<lane|1<<((index%2?9:6)+lane)|1<<((lane+1)%3);
    Training kits[4]{};
    int ids[4]{};
    for(int i=0;i<4;++i){
        if(trained)kits[i]={0,uint32_t(tree),5};
        ids[i]=read?hero:(hero+2*i+index*i)%NPilots;
    }
    if(frostLegion)ids[1]=hero==8?6:8;
    if(players==1){
        startTrained(view,kits[0],seed,hero);beginAct(view);
    }else{party.begin(seed,ids,kits);party.enterAct();}
    Run& w=players==1?view:party.world;
    bool alive=true;
    int frame=0,first=0,last=0;
    int struck[4]{},exposed[4]{};
    for(;frame<60*limit&&alive&&!w.route.ending;++frame){
        V previous{};
        if(read){
            previous=w.p;
            if(players==1){
                auto* target=nearest(w,w.p,-1,13);
                if(target){
                    ++read->frames;
                    read->silent+=w.event==SilenceEvent;
                    read->changes+=last&&last!=target->uid;
                }
                last=target?target->uid:0;
            }
            for(int j=0;j<players;++j){
                const auto& h=players==1?w:party.heroes[j];
                for(int i=0;i<w.nEnemies;++i)if(drawnBows(w.act,w.enemies[i])&&len2(w.enemies[i].p-h.p)<sq(13)&&!h.dead){
                    exposed[j]=1;break;
                }
            }
        }
        if(players==1){
            if(view.reward)choose(view,0);
            step(view,autopilot(view));alive=!view.dead;
        }else{
            alive=false;
            for(int i=0;i<players;++i){
                party.view(i,view);
                if(!view.dead)alive=true;
                if(view.reward&&!view.dead)assert(party.pick(i,handNumber(view.act),0,true));
                party.controls[i]=autopilot(view,i);
            }
            if(!alive)break;
            party.tick((1<<players)-1);
        }
        if(read&&players==1&&last)read->metres+=std::sqrt(len2(w.p-previous));
        if(read)for(int j=0;j<players;++j)if(players==1?w.dealt>0:party.scores[j].damage>0)struck[j]=1;
        if(frame%120==0)assert(valid(view));
        if((w.act.started&16)&&!first)first=frame;
        for(int j=0;j<w.nFx;++j)stats.fusions+=w.fx[j].kind>=SteamBurst&&w.fx[j].kind<=SoulFire;
    }
    if(frame>=60*limit){
        std::printf(" Hero %d, party %d, trained %d\n",hero,players,int(trained));
        std::printf("  time limit seed %u done %d started %d level %d n=%d first %.1fs distance to gate %.1f\n",
            seed,w.act.done,w.act.started,w.level,w.nEnemies,first*Dt,std::sqrt(len2(land(w.act).sites[4].p-w.p)));
        for(int j=0;j<lower(5,w.nEnemies);++j){
            auto& e=w.enemies[j];
            std::printf("  foe %d uid %d origin %d hp %.0f/%.0f pos %.1f %.1f\n",int(e.type),e.uid,int(w.act.origins[j]),e.hp,e.maxHp,e.p.x,e.p.y);
        }
        for(int j=0;j<players;++j){
            const auto& h=players==1?w:party.heroes[j];
            std::printf("  hero %d hp %.1f pos %.1f %.1f\n",j,h.hp,h.p.x,h.p.y);
        }
    }
    if(read){
        read->incoming+=w.incoming;read->parries+=w.parries;read->casts+=w.casts;
        for(int i=0;i<players;++i){read->attacked+=struck[i];read->exposed+=exposed[i];}
    }
    stats.stalled+=frame>=60*limit;
    stats.deaths+=!alive;
    stats.seconds+=frame/60;
    stats.wins+=int(w.act.won());
    if(w.act.won()){
        stats.clearTime+=frame;
        stats.bossTime+=frame-first;
    }
    ++stats.rounds;
}
static void report(const Stats& s){
    std::printf("wins %d/%d wipes %d timeouts %d fusions %d mean %.1fs on-win %.1fs guardian-on-win %.1fs\n",
        s.wins,s.rounds,s.deaths,s.stalled,s.fusions,double(s.seconds)/s.rounds,
        s.wins?s.clearTime*Dt/s.wins:0,s.wins?s.bossTime*Dt/s.wins:0);
    std::fflush(stdout);
    assert(!s.stalled);
}
int main(int argc,char** argv){
    if(argc==2&&std::strcmp(argv[1],"siege")==0){
        Stats sample;Reading read;
        for(int n=0;n<3;++n){
            const int seconds=sample.seconds;
            match(sample,4,4,n,false,false,&read,1200);
            std::printf("Four paladins seed %d ended at %ds\n",48267+1549*n,sample.seconds-seconds);
        }
        report(sample);
        return 0;
    }
    if(argc==2&&std::strcmp(argv[1],"tactics")==0){
        for(int size:{1,2,4})for(int hero=0;hero<NPilots;++hero){
            Stats sample;Reading read;
            for(int n=0;n<3;++n)match(sample,hero,size,n,false,false,&read);
            std::printf("seats %d hero %d won %d/3 damage seats %d/%d near tells %d/%d",
                size,hero,sample.wins,read.attacked,size*3,read.exposed,size*3);
            if(size==1)std::printf(" mean in range %.1fs movement %.1fm nearest swaps %.1f incoming %.1f parries %.1f casts %.1f silence %.1fs",
                read.frames*Dt/3,read.metres/3,read.changes/3.,read.incoming/3,read.parries/3.,read.casts/3.,read.silent*Dt/3);
            std::printf(" timeouts %d\n",sample.stalled);std::fflush(stdout);
            assert(read.attacked==size*3);
            if(size!=4||hero!=4)assert(!sample.stalled);
        }
        return 0;
    }
    if(argc==2&&(std::strcmp(argv[1],"ranger")==0||std::strcmp(argv[1],"legion")==0)){
        const bool legionRun=std::strcmp(argv[1],"legion")==0;
        for(bool trained:{false,true}){
            Stats sample;
            for(int n=0;n<54;++n)match(sample,legionRun?8:2,1,n,trained);
            std::printf("%s mastery %d ",legionRun?"Necromancer":"Ranger",trained?5:0);
            report(sample);
        }
        return 0;
    }
    for(int players:{1,2,3,4})for(bool trained:{false,true}){
        Stats all;
        for(int hero=0;hero<NPilots;++hero){
            const int before=all.wins;
            for(int i=0;i<6;++i)match(all,hero,players,i,trained);
            std::printf(" %d:%d",hero,all.wins-before);
            std::fflush(stdout);
        }
        std::printf(" | party %d mastery %d ",players,trained?5:0);
        report(all);
    }
    Stats duo;
    for(int i=0;i<6;++i)for(int id:{6,8})match(duo,id,2,i,false,true);
    std::printf("Oracle and Necromancer, both seat orders | party 2 mastery 0 ");
    report(duo);
}
