// Two-source cases rarely available on a fresh, unarmed solo profile.
// Stock is purchased from the actual merchant in an isolated QA wardrobe.
// No card grants, enemy placement, clock advance or XP edits. Each branch
// runs until defeat or completion. The witness never votes or controls play.
#include "Flight.cpp"
#include <cassert>
#include <cstdio>
#include <cstdlib>
using namespace flight;
#include "Footwork.inl"

static Team party,without;
static Run view;
static void purchase(Run& r,int target){
    Arsenal chest;chest.prepare();
    unsigned hour=1024;
    const int house=target==37?2:4;
    for(;hour<1200;++hour){
        auto it=Arsenal::stock(hour,0);
        if(it.index==gearIndex(0,house)&&grade(it.piece)==0)break;
    }
    int budget=1000;
    assert(hour<1200&&chest.shop(hour,0,budget)&&budget<1000&&chest.assign(r.pilot,0,0)&&chest.sound());
    r.gear=chest.kit(r.pilot);r.imprint=chest.imprint(r.pilot);
    assert(design(r.gear.pieces[0])==house&&valid(r));
}
static int slotFor(const Run& h,int target){
    if(h.gift==Normal&&!overdrive(h)){
        for(int slot=0;slot<3;++slot)if(h.choice[slot]==target)return slot;
        for(int slot=0;slot<3;++slot)if(h.choice[slot]>=NPerks&&h.choice[slot]<ArtEnd)return slot;
    }
    return 0;
}
struct Results {int offers=0,acquired=0,changed=0,won=0,pairedWins=0,timeout=0;};
// Only accept a change to an enemy still alive in the control arm.
// A different total damage rounding after overkill is not evidence.
static float remainingDifference(const Run& with,const Run& control){
    for(int i=0;i<control.nEnemies;++i){
        const auto& e=control.enemies[i];
        if(i<with.nEnemies&&with.enemies[i].uid==e.uid){
            if(e.hp-with.enemies[i].hp>.01f)return e.hp-with.enemies[i].hp;
            continue;
        }
        float life=0;
        for(int j=0;j<with.nEnemies;++j)if(with.enemies[j].uid==e.uid){life=with.enemies[j].hp;break;}
        if(e.hp-life>.01f)return e.hp-life;
    }
    return 0;
}
static void play(Results& totals,int target,int seat,int countSeats,unsigned seed){
    int ids[4]={4,4,0,0};
    ids[1-seat]=target==37?6:7;
    party.begin(seed,ids);party.enterAct();
    auto& h=party.heroes[seat];
    if(countSeats==1){purchase(h,target);party.world.gear=h.gear;party.world.imprint=h.imprint;}
    const int ours=elements(h),ally=countSeats==1?0:elements(party.heroes[1-seat]);
    assert(hasCardSource(h,target,ours,ally));
    if(countSeats==2){
        assert(!hasCardSource(h,target,ours,0));
        if(target==39)assert(!hasCardSource(party.heroes[1-seat],target,ally,ours));
    }
    int found=0,at=0;float difference=0;
    int mask=(1<<countSeats)-1;
    bool measuring=false;
    V last[2]{};
    for(int frame=0;frame<60*960&&!party.world.route.ending;++frame){
        bool choice=false,alive=false;
        for(int i=0;i<countSeats;++i){
            party.view(i,view);
            if(!view.dead)alive=true;
            if(view.reward&&!view.dead){
                choice=true;
                int slot=slotFor(view,target);
                if(i==seat&&view.gift==Normal&&!overdrive(view)){
                    if(view.choice[slot]!=target&&!redrawn(view.act)&&!view.perks[target]){
                        assert(party.pick(i,handNumber(view.act),slot+3,true));
                        party.view(i,view);slot=slotFor(view,target);
                    }
                    if(view.choice[slot]==target){
                        ++totals.offers;
                        if(!found)found=frame+1;
                    }
                }
                assert(party.pick(i,handNumber(view.act),slot,true));
                party.view(i,view);
            }
            auto in=autopilot(view,i);
            if(frame%15==0)last[i]=footwork(view,in.move,last[i]);
            in.move=last[i];party.controls[i]=in;
        }
        if(!alive)break;
        if(choice&&h.perks[target]&&!at){
            without=party;
            without.heroes[seat].perks[target]=0;
            if(without.current==seat)without.world.perks[target]=0;
            measuring=true;
        }
        if(measuring)for(int i=0;i<countSeats;++i)without.controls[i]=party.controls[i];
        party.tick(mask);
        if(measuring){
            without.tick(mask);
            difference=remainingDifference(party.world,without.world);
            if(difference>0){at=frame+1;measuring=false;}
            else if(without.world.rng!=party.world.rng||without.world.nEnemies!=party.world.nEnemies){
                // Credit can change when an attack resolves before a teammate.
                // Restart on the untouched next tick instead of claiming it as damage.
                without=party;
                without.heroes[seat].perks[target]=0;
                if(without.current==seat)without.world.perks[target]=0;
            }
        }
        if(!(frame%121))for(int i=0;i<countSeats;++i){party.view(i,view);assert(valid(view));}
        if(frame==60*960-1&&!party.world.route.ending)++totals.timeout;
    }
    assert((found>0)==(h.perks[target]>0)&&(!at||at>=found));
    bool won=party.world.act.won();
    totals.acquired+=found>0;totals.changed+=at>0;totals.won+=won;totals.pairedWins+=won&&at;
    if(at)std::printf("CROSS %d %d %d %u %d %d %.3f %d\n",target,countSeats,seat,seed,found,at,difference,int(won));
}
int main(int argc,char** argv){
    const int samples=argc>1?std::atoi(argv[1]):48;
    for(int target:{37,39})for(int countSeats:{1,2})for(int seat=0;seat<countSeats;++seat){
        Results totals;
        for(int i=0;i<samples;++i)play(totals,target,seat,countSeats,48267+1549*i);
        std::printf("CASE %d party %d seat %d sample %d offers %d acquired %d changed %d won %d changed-and-won %d timeouts %d\n",
            target,countSeats,seat,samples,totals.offers,totals.acquired,totals.changed,totals.won,totals.pairedWins,totals.timeout);
        std::fflush(stdout);
        assert(!totals.timeout);
        if(samples>=48)assert(totals.changed&&totals.pairedWins);
    }
}
