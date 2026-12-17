#include "Flight.cpp"
#include <cassert>
#include <iostream>
using namespace flight;
static Team t,clone;
int main(){
    int shared=0,duplicate=0,same=0,distinct=0,total=0,conflict=0,intentional=0;
    for(int seed=1;seed<=400;++seed){
        int ids[]={8,6,1,2};
        t.begin(seed,ids);t.connected=3;t.count=2;
        for(int level=2;level<=9;++level){
            t.world.reward=true;t.world.premium=level==4;t.world.level=level;t.deal(false);
            auto& a=t.heroes[0];auto& b=t.heroes[1];
            int n=0,weapon=-1,power=-1;
            for(int j=0;j<3;++j){
                int c=a.choice[j],d=b.choice[j];
                assert(c!=a.choice[(j+1)%3]&&d!=b.choice[(j+1)%3]&&a.perks[c]<MaxRank&&b.perks[d]<MaxRank);
                for(int other:b.choice)n+=other==c;
                conflict+=c==29;
                if(c<15||c==55)weapon=j;
                if((d>=25&&d<=34)||d==56)power=j;
            }
            shared+=n;duplicate+=n>0;++total;
            int c=a.choice[weapon<0?0:weapon],d=b.choice[power<0?0:power];
            // Resolve a copy with two identical choices on every eligible hand.
            if(n){
                clone=t;
                int common=-1;
                for(int i=0;i<3&&common<0;++i)for(int j=0;j<3;++j)if(a.choice[i]==b.choice[j]){
                    common=a.choice[i];
                    assert(clone.vote(0,clone.turn,i)&&clone.vote(1,clone.turn,j));
                    clone.resolve();
                    assert(clone.heroes[0].perks[common]&&clone.heroes[1].perks[common]);
                    ++intentional;
                }
            }
            distinct+=c!=d;
            assert(t.vote(0,t.turn,weapon<0?0:weapon)&&t.vote(1,t.turn,power<0?0:power));
            t.resolve();
            assert(a.perks[c]&&b.perks[d]);
        }
        for(int j=0;j<NPerks;++j)same+=t.heroes[0].perks[j]&&t.heroes[1].perks[j];
    }
    assert(shared>0&&intentional==duplicate);
    std::cout<<"Trials="<<total<<" hands with overlap="<<duplicate<<" common options="<<shared<<" different picks="<<distinct<<" final shared picks per pair="<<same/400.f<<" invalid intercepts="<<conflict<<" mirrored picks confirmed="<<intentional<<"\n";
}
