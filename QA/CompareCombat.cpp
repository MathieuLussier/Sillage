// Build the same pilot against each release via CombatCheck -Source.
// Compare the rows after the first line. Floating point values use hexadecimal.
#include "Flight.cpp"
#include <cstdio>
#include <cassert>
using namespace flight;
static Run view;
static Team party;
static void match(int hero,int players,int index){
    const unsigned seed=48267+1549*index;
    Training kits[4]{};
    int ids[4]{};
    for(int i=0;i<4;++i)ids[i]=(hero+2*i+index*i)%NPilots;
    if(players==1){
        startTrained(view,kits[0],seed,hero);beginAct(view);
    }else{party.begin(seed,ids,kits);party.enterAct();}
    Run& w=players==1?view:party.world;
    bool alive=true;
    int frame=0;
    for(;frame<60*240&&alive&&!w.route.ending;++frame){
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
        if(frame%60==0||!alive||w.route.ending){
            std::printf("%d,%d,%d,%u,%d,%d,%d,%d,%d,%d,%a,%a,%a,%a,%a,%a,%a,%a,%a",hero,players,frame,w.rng,w.level,w.nEnemies,w.nShots,w.nZones,w.kills,w.coins,w.hp,w.shield,w.incoming,w.blocked,w.healing,w.dealt,w.p.x,w.p.y,w.xp);
            if(players>1)for(int i=0;i<players;++i)std::printf(",%a,%a,%a",party.scores[i].damage,party.heroes[i].hp,party.heroes[i].shield);
            std::puts("");
        }
    }
}
int main(){
    std::printf("Run size=%zu; Team size=%zu; Fx size=%zu\n",sizeof(Run),sizeof(Team),sizeof(Fx));
    for(int n:{1,2,3,4})for(int c=0;c<9;c++)match(c,n,c%3);
}
