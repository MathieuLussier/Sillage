// End-to-end act sample. No editing hero or enemy state, position, clock,
// loadout or grants. Fixed seeds and movement common to all 54 policies.
// Separate "acquired" from "won" and from the controlled on/off in Styles.
#include "Flight.cpp"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace flight;
#include "StylePlans.inl"
#include "Footwork.inl"
#include "HandsFree.inl"
#include "OmegaWitness.inl"
#include "OmegaOffers.inl"
#include "OmegaLate.inl"

static Run r;
static bool original=false,trace=false,risk=false,tape=false;
static int kept=-1;
static Plan evaluated(int index){return original?originalPlan(index):plans[index];}
static int preference(int id,int index){
    const int prio=priority(id,evaluated(index));
    if(index%6==5){
        const int immediate=freeScore(r,id);
        // Keep an option that works now. A pending interaction may
        // outrank another pending interaction, never a working option.
        return immediate?20+immediate+prio*12+(r.stack(id)?0:8):prio*4;
    }
    if(prio)return prio*10+(r.stack(id)?0:14);
    if(id==47||id==46||id==54||id==58)return 10;
    return int(classArt(id))+int(cardRole(r.pilot,id)==CardRole::Defense);
}
static int selectCard(int index){
    kept=-1;
    const auto best=[&]{
        int slot=0;
        for(int i=1;i<3;++i)if(preference(r.choice[i],index)>preference(r.choice[slot],index))slot=i;
        return slot;
    };
    if(r.gift==Normal){
        int slot=best();
        if(!redrawn(r.act)&&!r.art(evaluated(index).core)&&priority(r.choice[slot],evaluated(index))<3&&redraw(r,slot)){kept=slot;slot=best();}
        return slot;
    }
    if(index%6==5){
        const int pick=freeBest(r);
        if(freeScore(r,r.choice[pick]))return pick;
    }
    return (index+int(r.seed%3))%3;
}
static void play(int index,unsigned seed,int cadence){
    const bool automatic=index%6==5;
    const auto plan=evaluated(index);
    start(r,{},seed,index/6);beginAct(r);
    if(Witness::enabled)Witness::clear(plan);
    if(Offers::enabled)Offers::clear();
    int onlineAt=0,kills=0,startAt=0,actions=0,dashes=0,boss=0;
    float damage=0;
    int startCasts=0,startSkills=0,startDodge=0,totalDodge=0,chosen=0;
    int ids[32]{};
    V last{};
    int frame=0,lowFrames=0,lowSwings=0,lowContact=0;
    for(;frame<60*960&&!r.dead&&!r.route.ending;++frame){
        if(r.reward){
            if(Late::enabled)Late::close(index,seed,frame,last);
            int first[3]={r.choice[0],r.choice[1],r.choice[2]};
            const int pick=selectCard(index);
            if(tape)std::printf("H %d %d %d %d %d %d %d %d %d\n",frame,first[0],first[1],first[2],
                kept,r.choice[0],r.choice[1],r.choice[2],pick);
            // These identifiers overlap. Save the family and ranks outside
            // the command stream so the review cannot mistake a passive for
            // a normal card, nor a specialization for an evolution.
            if(tape){
                const char* family=r.gift==Normal?(overdrive(r)?"oath":"card"):
                    r.gift==Attunement?"passive":r.gift==Calling?"calling":r.gift==Evolution?"path":"unknown";
                const auto rank=[&](int slot){return r.gift==Normal&&!overdrive(r)?r.stack(r.choice[slot])+1:1;};
                std::printf("F %d %d %d %s %d %d %d\n",frame,r.act.offered,int(discovery(r.act)),
                            family,rank(0),rank(1),rank(2));
            }
            if(Offers::enabled){
                Offers::record(r,index,first,pick);
                Offers::begin(r,index,plan.core,pick);
                if(Late::enabled)Late::open(r,frame,pick);
                if(frame==Late::inspectAt)Late::inspect(index,seed,frame,last);
            }
            if(trace)std::printf("Hand L%d gift %d at %ds first %d %d %d final %d %d %d took %d hp %.1f/%.1f\n",
                r.level,int(r.gift),frame/60,first[0],first[1],first[2],r.choice[0],r.choice[1],r.choice[2],
                r.choice[pick],r.hp,r.maxHp);
            if(r.gift==Normal&&!overdrive(r)){
                assert(chosen<32);
                ids[chosen++]=r.choice[pick];
            }
            choose(r,pick);assert(!r.reward);
            if(!onlineAt&&online(r,plan)){
                startCasts=r.casts;startSkills=int(r.skill.uses);startDodge=totalDodge;
                onlineAt=r.level;kills=r.kills;damage=r.dealt;startAt=frame;
            }
            if(Witness::enabled&&onlineAt)Witness::begin(r);
        }
        Input in=autopilot(r);
        if(automatic)in.cast=in.skill=in.dash=in.manual=false;
        if(cadence){
            // An aggressive policy accepts exposure until the warning line,
            // then turns away. It does not wait, remove armor or force damage.
            if(!(frame%cadence))last=risk&&r.hp>.45f*r.maxHp?in.move:footwork(r,in.move,last);
            in.move=last;
            if(tape&&!(frame%cadence))std::printf("M %d %.9g %.9g\n",frame,last.x,last.y);
        }
        const bool exposed=onlineAt&&r.hp<.5f*r.maxHp;
        lowFrames+=exposed;
        const bool dodging=r.dashTime>0;
        step(r,in);
        if(Witness::enabled&&onlineAt)Witness::compare(r,in,frame);
        if(Offers::enabled)Offers::compare(in,index,plan.core);
        totalDodge+=!dodging&&r.dashTime>0;
        if(onlineAt)for(int j=0;j<r.nFx;++j)actions+=r.fx[j].kind==Fire;
        if(exposed){
            for(int j=0;j<r.nFx;++j)lowSwings+=r.fx[j].kind==Fire;
            lowContact+=r.pilot==5&&r.art(0)&&r.line.guard==1;
        }
        dashes+=r.dashTime>0;
        if((r.act.started&16)&&!boss)boss=frame;
        if(!(frame%47))assert(valid(r));
    }
    if(Late::enabled)Late::close(index,seed,frame,last);
    assert(valid(r));
    if(automatic)assert(!r.casts&&!r.skill.uses&&!dashes);
    if(tape)std::printf("END %d %d %d %d %d %d %d\n",frame,r.kills,r.casts,int(r.skill.uses),dashes,r.level,int(r.act.won()));
    if(!onlineAt){startAt=frame;kills=r.kills;damage=r.dealt;}
    std::printf("RUN %d %d %u %d %d %d %d %d %d %d %d %d %d %.0f %d %d %d %u %d %d %d %.0f %.0f\n",
        index/6,index%6,seed,onlineAt,frame/60,r.level,r.act.done,r.kills,int(r.act.won()),
        r.artRank(plan.core),int(alternate(r,plan)),(frame-startAt)/60,r.kills-kills,r.dealt-damage,
        actions,boss/60,r.casts,r.skill.uses,dashes,r.spec,r.path,r.incoming,r.healing);
    std::printf("PICKS %d %d %u %d %d %d %d %d",index/6,index%6,seed,
        onlineAt?r.casts-startCasts:0,onlineAt?int(r.skill.uses)-startSkills:0,onlineAt?totalDodge-startDodge:0,
        onlineAt?(int(r.artRank(plan.one)>0)+2*int(r.artRank(plan.two)>0)):0,int(r.resonance.has(SlowPulse)));
    for(int i=0;i<chosen;++i)std::printf(" %d",ids[i]);
    std::puts("");
    if(Witness::enabled&&onlineAt){
        Witness::finish(index,r,seed);
        std::printf("RISK %d %d %u %d %d %d\n",index/6,index%6,seed,lowFrames,lowSwings,lowContact);
    }
    std::fflush(stdout);
    if(!r.route.ending&&!r.dead){
        std::fprintf(stderr,"Timeout %d, seed %u, at %.1f %.1f, progress %.1f/%.1f/%.1f, live %d/%d/%d\n",index,seed,r.p.x,r.p.y,
            r.act.progress[1],r.act.progress[2],r.act.progress[3],r.act.live[1],r.act.live[2],r.act.live[3]);
        for(int i=0;i<r.nEnemies;++i)if(r.act.origins[i])std::fprintf(stderr,"Guard %d %.1f %.1f hp=%.1f\n",r.enemies[i].type,r.enemies[i].p.x,r.enemies[i].p.y,r.enemies[i].hp);
        assert(false);
    }
}
#include "OmegaPairs.inl"
int main(int argc,char** argv){
    if(argc==2&&std::strstr(argv[1],":pairs")){
        PairStudy::study(std::atoi(argv[1]));
        return 0;
    }
    if(argc==2&&std::strstr(argv[1],":inspect:")){
        const int index=std::atoi(argv[1]);
        const char* stream=std::strstr(argv[1],":inspect:")+9;
        const auto* marker=std::strchr(stream,':');
        const int seed=std::atoi(stream);
        if(!marker||index<0||index>=54||seed<1||seed>999999)return 1;
        Late::inspectAt=std::atoi(marker+1);
        if(Late::inspectAt<=0||Late::inspectAt>=60*960)return 1;
        Offers::enabled=true;
        play(index,unsigned(seed),21);
        return Late::inspected?0:1;
    }
    // Recreate a single input stream from a measured run. The game reads
    // directions and decisions only. No simulation state is exchanged.
    if(argc==2&&std::strstr(argv[1],":tape:")){
        const int index=std::atoi(argv[1]),seed=std::atoi(std::strstr(argv[1],":tape:")+6);
        if(index<0||index>=54||seed<1||seed>999999)return 1;
        tape=Witness::enabled=true;
        play(index,unsigned(seed),21);
        return 0;
    }
    const int trials=argc>1?std::abs(std::atoi(argv[1])):12;
    Late::enabled=argc>1&&std::strstr(argv[1],":late");
    Offers::enabled=Late::enabled||(argc>1&&std::strstr(argv[1],":pool"));
    Witness::enabled=argc>1&&std::strstr(argv[1],":proof");
    original=argc>1&&std::strstr(argv[1],":strict");
    risk=argc>1&&std::strstr(argv[1],":risk");
    const bool avoid=argc<2||!std::strstr(argv[1],":route");
    const int cadence=avoid?(argc>=2&&std::strstr(argv[1],":slow")?21:9):0;
    if(Late::enabled&&(cadence!=21||risk||original||std::strstr(argv[1],":trace")))return 1;
    std::printf("Movement %s steps=%d\n",risk?"risk":avoid?"footwork":"route",cadence);
    std::printf("Plans %s\n",original?"strict":"branches");
    if(argc>1&&std::strstr(argv[1],":trace")){trace=true;play(53,63757,cadence);return 0;}
    if(argc>1&&std::strstr(argv[1],":threshold")){
        for(int style=30;style<36;++style)for(int j=0;j<trials;++j)play(style,48267+1549*j,cadence);
        return 0;
    }
    const int first=argc>1&&std::atoi(argv[1])<0?5:0;
    std::puts("RUN hero style seed onlineLevel seconds level done kills won coreRank alternate activeSeconds activeKills activeDamage releases bossAt casts techniques dodgeTicks spec path incoming healing");
    for(int hero=0;hero<9;++hero)for(int k=first;k<6;++k)
        for(int i=0;i<trials;++i)play(6*hero+k,48267+1549*i,cadence);
    if(Witness::enabled)Witness::totals();
    if(Late::enabled)Late::check();
    if(Offers::enabled)Offers::report();
}
