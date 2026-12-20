// Reproducible samples. Every choice goes through the real game logic.
#include "Flight.cpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <set>
using namespace flight;
static Run r,copyRun;
static Team party;
static int signature(const Run& h){
    return (h.choice[0]*100+h.choice[1])*100+h.choice[2];
}
static void sample(bool trace){
    int actual[3]{},normal[3]{},slots[3][3]{},hands=0;
    for(int p=0;p<NPilots;++p){
        int mask[2]{},seen=0;
        std::set<int> sets[13];
        for(unsigned seed=1;seed<=255;++seed){
            start(r,{},seed,p);beginAct(r);
            int passive[3]{};
            for(int l=2;l<=12;++l){
                r.level=r.act.offered=l;
                copyRun=r;
                auto combat=r.rng;const int before=r.rules.reserved[1]>>2;
                actHand(r);
                assert(r.rng==combat);
                if(trace)std::printf("HAND %u %d %d %d %d %d %d %d %u\n",
                    seed,p,l,int(r.gift),r.choice[0],r.choice[1],r.choice[2],int(r.rules.reserved[1]),r.rng);
                for(int j=0;j<17;++j)draw(copyRun);
                actHand(copyRun);
                assert(signature(r)==signature(copyRun)&&copyRun.rules.reserved[1]==r.rules.reserved[1]);
                assert(valid(r)&&r.reward);
                int ids[3]{},classes=0,rares=0;
                for(int j=0;j<3;++j){
                    const int id=r.choice[j],tier=powerRarity(r.gift,id);
                    assert(tier>=0&&tier<3);
                    ++actual[tier];++slots[j][tier];
                    rares+=tier==2;
                    ids[j]=id;
                    for(int k=0;k<j;++k)assert(id!=ids[k]);
                    if(r.gift==Normal){
                        assert(r.stack(id)<cardCap(id));
                        if(classArt(id)){++classes;seen|=1<<(id-NPerks);}
                        else if(id<NPerks)assert(readyForHand(r,r,id,elements(r),0));
                        ++normal[tier];
                    }else if(l==3)passive[j]=id;
                    else if(l==7){for(int prev:passive)assert(prev!=id);}
                    else {assert(id>=0&&id<=3);mask[l==9]|=1<<(3-id);}
                }
                // Presentation order is shuffled after the last logOffer.
                if(rares)assert((r.rules.reserved[1]>>2)<=3-rares);
                else assert((r.rules.reserved[1]>>2)==lower(63,before+3));
                if(r.gift==Normal)assert(classes==2);
                std::sort(ids,ids+3);
                sets[l].insert((ids[0]*100+ids[1])*100+ids[2]);
                int pick=(p+l+seed)%3,id=r.choice[pick];
                choose(r,pick);
                assert(!r.reward&&valid(r));
                if(l==5)assert(r.spec==id+1);
                if(l==9)assert(r.path==id+1);
                ++hands;
            }
        }
        assert(seen==(1<<ClassCards)-1&&mask[0]==15&&mask[1]==15);
        std::printf("hero %d unique unordered sets L2-12:",p);
        for(int l=2;l<=12;++l){
            std::printf(" %zu",sets[l].size());
            assert(sets[l].size()>1);
            if(l==5||l==9)assert(sets[l].size()==4);
        }
        std::puts("");
        start(r,{},57,p);beginAct(r);r.spec=r.path=4;
        Input input{};input.skill=true;
        beginPower(r,input);technique(r,input);
        assert(r.casts==1&&r.skill.uses==1&&valid(r));
    }
    for(auto& slot:slots)for(int n:slot)assert(n>0);
    std::printf("PASS %d hands / common uncommon rare: all %d %d %d / ordinary %d %d %d\n",
        hands,actual[0],actual[1],actual[2],normal[0],normal[1],normal[2]);
}
static void multiplayer(){
    const int pilots[]={8,8,8,8};
    party.begin(753,pilots);party.enterAct();party.connected=15;party.count=4;party.world.level=2;
    std::set<int> hands;
    for(int seat=0;seat<4;++seat){
        party.dealPersonal(seat);
        party.view(seat,r);hands.insert(signature(r));
        assert(valid(r));
        party.connected&=~(1<<seat);
        party.connected|=1<<seat;
        party.dealPersonal(seat);
        party.view(seat,copyRun);
        assert(signature(r)==signature(copyRun)&&r.rules.reserved[1]==copyRun.rules.reserved[1]);
        assert(party.pick(seat,2,0,false)&&party.pick(seat,2,-1,false));
        assert(party.pick(seat,2,1,true)&&!party.pick(seat,2,1,true));
    }
    assert(hands.size()==4);
    std::puts("PASS four identical heroes: independent hands, resume, cancel, confirm, replay rejected");
}
int main(int argc,char** argv){
    assert(argc==1||(argc==2&&!std::strcmp(argv[1],"trace")));
    start(r,{},77,1);beginAct(r);
    r.rules.reserved[1]=3;
    for(int i=0;i<72;++i)logOffer(r,0);
    assert(r.rules.reserved[1]==255);
    logOffer(r,55);assert(r.rules.reserved[1]==3);
    sample(argc==2);multiplayer();
}
