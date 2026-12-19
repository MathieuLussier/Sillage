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
static void match(Stats& stats,int hero,int players,int index,bool trained,bool frostLegion=false){
    const unsigned seed=48267+1549*index;
    const int lane=index%3;
    const int tree=9<<lane|1<<((index%2?9:6)+lane)|1<<((lane+1)%3);
    Training kits[4]{};
    int ids[4]{};
    for(int i=0;i<4;++i){
        if(trained)kits[i]={0,uint32_t(tree),5};
        ids[i]=(hero+2*i+index*i)%NPilots;
    }
    if(frostLegion)ids[1]=hero==8?6:8;
    if(players==1){
        startTrained(view,kits[0],seed,hero);beginAct(view);
    }else{party.begin(seed,ids,kits);party.enterAct();}
    Run& w=players==1?view:party.world;
    bool alive=true;
    int frame=0,first=0;
    for(;frame<60*600&&alive&&!w.route.ending;++frame){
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
        if(frame%120==0)assert(valid(view));
        if((w.act.started&16)&&!first)first=frame;
        for(int j=0;j<w.nFx;++j)stats.fusions+=w.fx[j].kind>=SteamBurst;
    }
    stats.stalled+=frame>=60*600;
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
    assert(!s.stalled);
}
int main(int argc,char** argv){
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
