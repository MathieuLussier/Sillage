// The same harness also compiles against the 1.10 simulation.
#include "Flight.cpp"
#include <cassert>
#include <iostream>
#include <cstring>
using namespace flight;
static Team t;
int main(int argc,char** argv){
    const bool detail=argc>1&&std::strcmp(argv[1],"trace")==0;
    for(int rare=0;rare<2;++rare)for(int wave=0;wave<2;++wave){
        int hands=0,repeats=0,declined=0,different=0,shared=0,equal=0,acquired=0,realRare=0;
        for(int seed=1;seed<=100;++seed)for(int hero=0;hero<9;++hero){
            int ids[]={hero,hero,hero,hero};
            t.begin(seed,ids);t.connected=3;t.count=2;
            int last[2][3]={{-1,-1,-1},{-1,-1,-1}},pick[2]={-1,-1};
            bool seen[2][64]={};
            for(int j=0;j<10+wave*90;++j){
                t.world.level=j+2;t.world.reward=true;t.world.premium=rare&&j>=wave*90;
                t.deal(false);
                for(int i=0;i<2;++i){
                    auto& h=t.heroes[i];
                    int slot=(seed+j)%3;
                    if(j>=wave*90&&!overdrive(h)){
                        ++hands;
                        int previous[3]={},index=0;
                        for(int a:h.choice){
                            assert(a>=0&&a<64);
#ifdef SILLAGE_PATHS
                            int rank=h.stack(a);realRare+=rareCard(a);
#else
                            int rank=h.perks[a];realRare+=a>=55;
#endif
                            assert(rank<3);
                            previous[index++]=rank;
                            acquired+=rank>0;
                            if(!seen[i][a])++different;
                            seen[i][a]=true;
                            for(int b:last[i])if(a==b){++repeats;declined+=a!=pick[i];}
                            if(!i)for(int b:t.heroes[1].choice)shared+=a==b;
                        }
                        if(!i)equal+=h.choice[slot]==t.heroes[1].choice[slot];
                        if(detail||(seed==1&&hero==8&&!wave))
                            std::cout<<"Trace premium="<<rare<<" hero="<<hero<<" seed="<<seed<<" seat="<<i<<" level="<<j+2<<" offer="<<h.choice[0]<<","<<h.choice[1]<<","<<h.choice[2]<<" rankBefore="<<previous[0]<<","<<previous[1]<<","<<previous[2]<<" pick="<<h.choice[slot]<<"\n";
                        for(int k=0;k<3;++k)last[i][k]=h.choice[k];
                        pick[i]=h.choice[slot];
                    }
                    assert(t.pick(i,t.turn,slot,true));
                }
                t.resolve();
            }
        }
        std::cout<<"Hands premium="<<rare<<" prior="<<wave*90<<" hands="<<hands<<" uniquePerPlayer="<<different/1800.f
            <<" repeatPct="<<100.*repeats/(3*hands)<<" declinedPct="<<100.*declined/(3*hands)<<" upgradePct="<<100.*acquired/(3*hands)
            <<" sharedPct="<<200.*shared/(3*hands)<<" samePickPct="<<200.*equal/hands<<" actualRarePct="<<100.*realRare/(3*hands)<<"\n";
    }
    int countRare=0,first=0;
    for(int seed=1;seed<=2000;++seed)for(int n=1;n<=20;++n){
        int index=0;
        if(grade(spoils(seed,n,0,index))||grade(treasure(seed,n,0))){
            countRare+=n==1;first+=n;break;
        }
    }
    std::cout<<"Rare or better from either equipment roll, 2000 seeds. First reward="<<countRare/20.f<<"% mean reward index="<<first/2000.f<<"\n";
}
