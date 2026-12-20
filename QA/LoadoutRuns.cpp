// Matched first-act runs, one process. No UI, profile or game network.
#include "Flight.cpp"
#include <cassert>
#include <cstdio>
#include <chrono>
using namespace flight;
int main(){
    for(int scenario=0;scenario<4;++scenario){
        int wins=0,downs=0,limit=0,ticks=0,winTicks=0,procs=0;
        float damage=0,heals=0;
        auto startTime=std::chrono::steady_clock::now();
        for(int hero=0;hero<NPilots;++hero)for(int seed=0;seed<2;++seed){
            Run r;
            start(r,Profile{},48267+1549*seed,hero);
            beginAct(r);
            r.imprint.schema=1;
            if(scenario)for(int j=0;j<6;++j){
                r.gear.pieces[j]=packGear(1+(j+hero)%3,scenario==1?4:scenario==2?16:22);
                if(scenario==2)r.imprint.slots[j]=rollMods(j,3,78+hero*6+j);
                if(scenario==3){
                    auto& list=r.imprint.slots[j];
                    for(int n=0;n<12;++n)if(allowsMod(j,n*10)&&(n==5||n==6||n==9||n==11)){
                        const int pos=list.lines[0]?1:0;
                        list.lines[pos]=uint16_t(((1+n*10)<<8)|32);
                        list.lines[pos+3]=uint16_t(((6+j%5+n*10)<<8)|32);
                        if(pos)break;
                    }
                }
            }
            assert(valid(r));
            int t=0;
            while(!r.dead&&!r.route.ending&&t<36000){
                if(r.reward)choose(r,0);
                const float prior=r.modLock;
                step(r,autopilot(r));
                procs+=r.modLock>prior;
                ++t;
                if(t%300==0)assert(valid(r));
            }
            if(r.act.won()){++wins;winTicks+=t;}
            else if(r.dead)++downs;
            else ++limit;
            damage+=r.dealt;heals+=r.healing;ticks+=t;
        }
        double cost=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-startTime).count();
        std::printf("kit %d wins %d down %d timeout %d mean s %.1f victory s %.1f dps %.2f heal/s %.2f suffixes %d ticks %d us/tick %.2f\n",
            scenario,wins,downs,limit,ticks/1080.,winTicks/(60.*(wins?wins:1)),damage*60/ticks,heals*60/ticks,procs,ticks,cost/ticks);
        std::fflush(stdout);
    }
}
