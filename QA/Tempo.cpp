#include "Flight.cpp"
#include <cstdio>
#include <cassert>
#include <cstring>
using namespace flight;
static Team t;
static Run single,view;
int main(int argc,char** argv){
    const bool equipped=argc>1&&std::strcmp(argv[1],"geared")==0;
    const int samples=equipped?NPilots:4;
    std::printf("Survival, fully trained, gear=%d, maximum 360s per run. Gap is combat time between ordinary level drafts only.\n",equipped?17:0);
    for(int challenge=0;challenge<4;++challenge){
#ifndef SILLAGE_RANKS
        if(challenge)break;
#endif
        for(int players:{1,2,4}){
            int intervals=0,levels=0,choices=0,combat=0,total=0,deaths=0,waves=0;
            for(int seed=0;seed<samples;++seed){
                int roles[]={(seed+1)%NPilots,5,8,3};
                Training kits[4]{};
                for(auto& k:kits)k={(1u<<NMeta)-1,45,4};
                if(players==1)startTrained(single,kits[0],seed+172,roles[0]);
                else t.begin(seed+172,roles,kits);
                Run& r=players==1?single:t.world;
#ifdef SILLAGE_RANKS
                r.rules.challenge=challenge;
#endif
                if(equipped){
                    for(int i=0;i<Slots;++i)r.gear.pieces[i]=makePiece(1+i/4,17);
                    if(players>1)for(auto& h:t.heroes)h.gear=r.gear;
                }
                assert(valid(r));
                int fight=0,last=-1;
                for(int frame=0;frame<360*60;++frame){
                    if(r.reward){
                        ++choices;
                        if(r.gift==Normal){
                            if(last>=0){++intervals;total+=fight-last;}
                            last=fight;++levels;
                        }
                        if(players>1)t.resolve();else choose(r,0);
                    }
                    if(!r.rest&&!r.vault.entrance)++fight;
                    if(players==1){
                        Input a=autopilot(r);a.skill=r.nEnemies&&r.skill.cooldown<=0;
                        step(r,a);
                        if(r.dead){++deaths;break;}
                    }else{
                        for(int i=0;i<players;++i){
                            t.view(i,view);t.controls[i]=autopilot(view,i);t.controls[i].skill=r.nEnemies&&view.skill.cooldown<=0;
                        }
                        t.tick((1<<players)-1);
                        bool alive=false;
                        for(int i=0;i<players;++i)alive|=!t.heroes[i].dead;
                        if(!alive){++deaths;break;}
                    }
                }
                // The shared world holds a multi-seat powerHit mask. Only recipient views
                // have a single hit bit per enemy and are valid network or save snapshots.
                if(players==1)assert(valid(r));
                else for(int i=0;i<players;++i){t.view(i,view);assert(valid(view));}
                waves+=r.wave;combat+=fight;
            }
            printf("difficulty=%d seats=%d runs=%d combat=%.0fs upgrades=%d all_choices=%d intervals=%d mean_gap=%.1fs mean_wave=%.2f deaths=%d\n",challenge,players,samples,combat/60.,levels,choices,intervals,total/60./std::max(1,intervals),double(waves)/samples,deaths);
            fflush(stdout);
        }
    }
}
