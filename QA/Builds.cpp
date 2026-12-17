// Same count of picks, no forge, talents or gear. Styles 5-7 compare twin parties. Styles 8-10 add one trophy to the mixed build.
#include "Flight.cpp"
#include <iostream>
#include <cassert>
using namespace flight;
static Team party;
static Run solo,view;
constexpr int builds[][9]={{0,8,13,2,7,3,11,4,55},{27,25,30,26,31,32,33,34,56},{47,22,45,20,46,48,21,44,42},{5,6,37,35,9,39,36,7,38},{0,27,45,13,26,9,7,5,31}};
static void sample(int seed,int hero,int style,int picks,bool boss){
    int classes[]={hero,hero,hero,hero};
    const bool pair=style>=5&&style<=7;
    if(pair)party.begin(seed,classes);else start(solo,{},seed,hero);
    Run& w=pair?party.world:solo;
    w.wave=picks==3?2:picks==6?6:12;w.waveTime=.1f;w.stage=2;w.need=999999;w.level=picks+1;
    for(int i=0;i<=int(pair);++i){
        auto& h=pair?party.heroes[i]:w;
        int path=pair?(style==6&&i?1:0):style>=8?4:style;
        if(style>=8)h.charm=style-2;
        h.spec=picks>=6?1:0;h.path=picks>=6?1:0;
        for(int j=0;j<picks;++j){
            int card=builds[path][j];
#ifdef SILLAGE_PATHS
            if(style==7)card=j<2?60+j:j==5?62:j==8?63:builds[4][j];
#endif
            h.reward=true;h.choice[0]=card;choose(h,0);h.invuln=0;
        }
    }
    if(pair){personal(w,party.heroes[0]);party.connected=3;party.count=2;group=&party;}
    w.waiting=boss?1:24;
    if(boss)spawn(w,20+seed%5,{8,0});
    else for(int i=0;i<24;++i)spawn(w,i%7,angle(Tau*i/24)*float(8+i%5));
    assert(w.nEnemies==(boss?1:24)&&w.waiting==0);
    group=nullptr;
    int tick=0,control=0;bool dead=false;
    for(;tick<2700&&!w.rest&&!dead;++tick){
        for(int i=0;i<=int(pair);++i){
            if(pair)party.view(i,view);
            const Run& a=pair?view:w;
            Input in=autopilot(a,i);
            if(a.skill.cooldown<=0&&a.nEnemies)in.skill=a.pilot!=8||(a.skill.minions[0].life>0&&a.skill.minions[0].life<6);
            if(pair)party.controls[i]=in;else step(w,in);
        }
        if(pair)party.tick(3);
        for(int i=0;i<w.nEnemies;++i)control+=w.enemies[i].chill>0;
        dead=pair?party.heroes[0].dead&&party.heroes[1].dead:w.dead;
    }
    std::cout<<seed<<','<<hero<<','<<style<<','<<picks<<','<<boss<<','<<tick/60.f<<','<<(w.rest>0)<<','<<dead<<','<<w.kills<<','<<w.incoming<<','<<w.blocked<<','<<w.healing<<','<<w.dealt<<','<<control/60.f<<','<<(pair?party.scores[1].damage:0)<<'\n';
}
int main(){
    std::cout<<"seed,hero,style,picks,boss,seconds,clear,dead,kills,incoming,blocked,healed,damage,chill,partner\n";
#ifdef SILLAGE_PATHS
    constexpr int styles=11;
#else
    constexpr int styles=8;
#endif
    for(int hero=0;hero<9;++hero)for(int seed:{11,22,33,44,55})for(int cards:{3,6,9})for(bool boss:{false,true})
        for(int path=0;path<styles;++path)sample(seed,hero,path,cards,boss);
}
