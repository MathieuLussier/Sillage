// Compare only the leader's decisions. Keep seed and loadout constant across builds.
#include "Flight.cpp"
#include <cstdio>
using namespace flight;
static Run r;
static Team t;
static void hands(){
 int rare[14]{},rep[14]{},cards[14]{},common=0,previousChoice=-1,growth=0,declined=0;
 for(int k=0;k<9;++k)for(int seed=1;seed<=128;++seed){
    start(r,{},seed,k);beginAct(r);int prev[3]={-1,-1,-1};previousChoice=-1;
    for(int lvl=2;lvl<=12;++lvl){
        r.level=r.act.offered=lvl;actHand(r);
        if(r.gift==Normal){
         for(auto a:r.choice){common+=!classArt(a);++cards[lvl];rare[lvl]+=rareCard(a);for(int p:prev)if(p==a){
             ++rep[lvl];if(p==previousChoice)++growth;else ++declined;
         }}
         for(int j=0;j<3;++j)prev[j]=r.choice[j];
         previousChoice=r.choice[(lvl+seed)%3];
        }
        choose(r,(lvl+seed)%3);
    }
 }
 printf("Returning last pick %d, returning declined %d across consecutive regular hands\n",growth,declined);
 for(int i=2;i<=12;++i)if(cards[i])printf("DEALS %d %d %d %d %d\n",i,cards[i],rare[i],rep[i],common);
}
static void bench(int size,int id,int seed){
 int ids[]={id,(id+2)%9,(id+4)%9,(id+6)%9};
 if(size==1){start(r,{},seed,id);beginAct(r);}else{t.begin(seed,ids);t.enterAct();}
 auto& w=size==1?r:t.world;
 int boss=0,early=0,after=0,bossLevel=0,frame=0,choices=0,rares=0,commons=0;bool alive=true;
 for(;frame<36000&&alive&&!w.route.ending;++frame){
    if(size>1)t.view(0,r);
    if(!boss&&(w.act.started&16)){boss=frame;bossLevel=w.level;early=choices;after=rares;}
    if(!r.dead&&r.reward){
      if(r.gift==Normal){
        ++choices;
        for(int card:r.choice){rares+=rareCard(card);commons+=!classArt(card);}
      }
      if(id==8&&size==1&&seed<48270)printf("SAMPLE %d lvl%d %d %d %d %d\n",frame/60,r.level,int(r.gift),r.choice[0],r.choice[1],r.choice[2]);
    }
    if(size==1){if(r.reward)choose(r,0);step(r,autopilot(r));alive=!r.dead;}
    else{
        alive=false;
        for(int j=0;j<size;++j){
            t.view(j,r);if(!r.dead)alive=true;
            if(!r.dead&&r.reward)t.pick(j,handNumber(r.act),0,true);
            t.controls[j]=autopilot(r,j);
        }
        t.tick((1<<size)-1);
    }
 }
 printf("ACT %d %d %d %d %d %d %d %d %d %d %d %d\n",size,id,seed,boss/60,bossLevel,early,after,choices,rares,commons,int(w.act.won()),frame/60);
}
int main(){hands();fflush(stdout);
 for(int n:{1,2,4})for(int k=0;k<9;++k)for(int a=0;a<6;++a)bench(n,k,48267+1549*a);
}
