// Fixed seed cohorts. No XP, perk, enemy, time or position injection.
#include "Flight.cpp"
#include <cassert>
#include <cstdio>
using namespace flight;
#include "StylePlans.inl"
#include "Detour.inl"
static Team party;
static Run view;
struct RoutePicks {
    int first=-1,plan=-1,change=-1,early=0,handCount=0,bonus=0;
    int kept=0,novel=0,arts=0,started=0,hybrid=0,rare=0;
};
static int decide(Run& h,RoutePicks& j,int seat,bool use){
    if(h.gift!=Normal||overdrive(h))return (seat+h.level)%3;
    ++j.handCount;
    j.bonus+=discovery(h.act)!=Discovery::None;
    if(j.plan<0)j.first=j.plan=h.pilot*6+int((h.seed+seat)%6);
    // Pivot towards an adjacent style once the hero sees level four.
    // Keep the first style's arts. Never change plans to match future cards.
    if(j.change<0&&h.act.offered>=4){
        j.change=h.act.offered;j.plan=h.pilot*6+(j.first%6+1)%6;
    }
    const auto plan=plans[j.plan];
    auto pick=[&]{
        int selected=0,best=-1;
        for(int i=0;i<3;++i){
            const int id=h.choice[i];int pointsHere=priority(id,plan)*8;
            if(classArt(id)){
                if(linkedOwned(h,id-NPerks)>=0)pointsHere+=5;
                if(!h.stack(id))pointsHere+=3;
            }
            if(pointsHere>best){best=pointsHere;selected=i;}
        }
        return selected;
    };
    int slot=pick();
    if(use&&j.change>=0&&!priority(h.choice[slot],plan)&&!online(h,plan)&&!redrawn(h.act)){
        const int before=h.choice[slot];
        if(seat<0)assert(redraw(h,slot));
        else assert(party.pick(seat,handNumber(h.act),slot+3,true));
        assert(before==h.choice[slot]);
        slot=pick();j.kept=h.choice[slot]==before?1:2;
    }
    const int id=h.choice[slot];
    if(classArt(id)){
        ++j.arts;j.novel+=!h.stack(id);
        j.rare+=powerRarity(Normal,id)==2;
    }
    return slot;
}
static void observe(const Run& h,RoutePicks& j){
    if(j.plan<0)return;
    if(j.change<0&&h.art(plans[j.first].core))j.early=1;
    if(j.change>=0&&online(h,plans[j.plan])){
        if(!j.started)j.started=h.act.offered;
        if(j.early&&h.art(plans[j.first].core))j.hybrid=1;
    }
}
static void match(int hero,int size,int seedIndex,int variant){
    const unsigned seed=48267+1549*seedIndex;
    const int ids[]={hero,hero==8?6:hero==6?8:(hero+4)%NPilots,0,0};
    const bool gear=variant==2,explore=variant==3;
    RoutePicks info[2]{};
    if(size==1){start(view,{},seed,hero);beginAct(view);}
    else{party.begin(seed,ids);party.enterAct();}
    Run& w=size==1?view:party.world;
    if(gear)for(int i=0;i<size;++i){
        Run& h=size==1?view:party.heroes[i];
        // Simulate wearing a previous guardian drop, fixed before movement.
        int index=0;const auto item=actPiece(seed+51,4,i,index,0,3);
        h.gear.pieces[gearSlotOf(index)]=item;assert(valid(h.gear));
        if(!i)w.gear=h.gear;
    }
    int frame=0,guardian=0,fuses=0,lag=0;
    for(;frame<60*720&&!w.route.ending;++frame){
        bool alive=false;
        for(int i=0;i<size;++i){
            if(size>1)party.view(i,view);
            if(!(frame%120))assert(valid(view));
            if(view.dead)continue;
            alive=true;
            Run& h=size==1?view:party.heroes[i];
            if(h.reward){
                const int slot=decide(h,info[i],size==1?-1:i,variant!=0);
                if(size==1)choose(h,slot);
                else assert(party.pick(i,handNumber(h.act),slot,true));
                observe(h,info[i]);
            }
            Input in=autopilot(view,i);
            // Seek the first hunt after the watch, then return to the route.
            // Give up after 90 s of travel, never fabricate a completed stop.
            if(explore&&(view.act.taken&2)&&!(view.act.taken&32)&&lag<90*60){
                if(!i)++lag;
                in=detour(view,5,frame,i);
            }
            if(size==1)step(view,in);else party.controls[i]=in;
        }
        if(!alive)break;
        if(size>1)party.tick(3);
        if(!guardian&&(w.act.started&16))guardian=frame;
        for(int k=0;k<w.nFx;++k)fuses+=w.fx[k].kind>=SteamBurst&&w.fx[k].kind<=SoulFire;
    }
    const auto& j=info[0];
    const auto& h=size==1?view:party.heroes[0];
    int styles=0,mask=0,linked=0;
    for(int i=0;i<6;++i)if(online(h,plans[hero*6+i]))styles|=1<<i;
    for(int i=0;i<ClassCards;++i)if(h.art(i)){
        mask|=1<<i;
        for(int a=0;a<i;++a)linked+=h.art(a)&&linkedArts(hero,i,a);
    }
    std::printf("%d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d\n",
        size,variant,hero,seedIndex,int(w.act.won()),frame/60,w.level,guardian?(frame-guardian)/60:-1,
        w.kills,fuses,j.handCount,j.bonus,j.arts,j.novel,j.rare,j.early,j.change,j.kept,
        j.started,j.hybrid,styles,mask,linked,frame>=720*60,int(gear));
}
int main(){
    std::puts("size variant hero seedIndex win seconds level bossSeconds kills fusions hands bonus arts distinct epic firstCore pivot redraw online hybrid styles mask links timeout gear");
    for(int size:{1,2})for(int hero=0;hero<NPilots;++hero){
        for(int seed=0;seed<6;++seed)for(int v=0;v<4;++v)match(hero,size,seed,v);
        std::fflush(stdout);
    }
}
