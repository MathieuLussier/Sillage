// Deterministic injected encounters. The seed is real, the approach and
// phase thresholds are staged. Nothing in this suite counts as a win.
#define SILLAGE_STUDY 1
#include "Flight.cpp"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <array>

namespace pairs_test {
using namespace flight;
static Run baseline,scene,reopened;
static Team party;
static constexpr CampaignId session{63,71,24,15};
static int errors=0;
static int activeKey,activeRuler,activeClass;
static int starts,shifts,committed,cuts,beasts,detours,signals,treasures,charts;
static uint32_t sample;
static bool require(bool ok,const char* stepName,int detail=-1){
    if(!ok){
        ++errors;
        if(errors<=48)std::printf("FAIL key=%d boss=%d hero=%d seed=%u case=%s detail=%d\n",
                                 activeKey,activeRuler,activeClass,sample,stepName,detail);
    }
    return ok;
}
static void stage(int act,int hero){
    activeClass=hero;
    start(baseline,{},sample,hero);
    beginCampaign(baseline,session,{});
    for(int earlier=1;earlier<act;++earlier){
        // Satisfy earlier receipts with four real site rolls. No XP,
        // power or loot is added to the encounter under examination.
        baseline.act.started=baseline.act.done=baseline.act.taken=30;
        step(baseline,{});
        require(leaveHalt(baseline,prepare(baseline)),"prologue",earlier);
    }
    require(valid(baseline)&&baseline.seed==sample&&baseline.pilot==hero&&
        provinceKey(baseline.act)==activeKey&&baseline.campaign.ruler()==activeRuler&&
        baseline.campaign.place()==activeKey/4,"draw");
    baseline.act.patrol=60;
}
static int fromSite(const Run& r,int site,int kind){
    for(int j=0;j<r.nEnemies;++j)
        if(r.act.origins[j]==site&&r.enemies[j].type==kind)return j;
    return -1;
}
static bool signal(const Run& r,int role,int who,int symbol){
    for(int j=0;j<r.nZones;++j){
        const Zone& z=r.zones[j];
        if(z.arcRole==unsigned(role)&&z.source==who&&z.r>0&&z.time>0&&
           chapterGlyph(r.campaign,who,role)==symbol)return true;
    }
    return false;
}
// Exercise the actual gates, caches and a second visit to the hidden room.
static void neighbours(){
    auto& r=scene;const auto& map=land(baseline.act);
    const int place=activeKey/4;
    r=baseline;r.p=map.sites[4].p;
    marchStep(r);
    require(!(r.act.started&16)&&fromSite(r,4,20)<0,"closed gate");
    r=baseline;r.p=map.sites[5].p;
    marchStep(r);
    const int mini=fromSite(r,5,16);
    if(require(mini>=0&&r.enemies[mini].arcRole==2,"hunt")){
        auto& actor=r.enemies[mini];
        actor.clock=0;foes(r,Dt);
        require(signal(r,2,16,49+place),"hunt call");
        r.nZones=0;actor.hp=actor.maxHp*.49f;foes(r,Dt);
        require(actor.phase==1,"hunt change");
        actor.clock=0;foes(r,Dt);
        require(signal(r,2,16,49+place),"hunt reply");
        ++detours;
    }
    r=baseline;r.p=map.sites[8].p;
    marchStep(r);marchStep(r);
    if(require(fromSite(r,8,18)>=0&&signal(r,3,18,37+place),"event"))++signals;
    r=baseline;
    require(secretHall(r.act,7)&&hallStep(r.act,7)==0,"sealed");
    r.p=hiddenRoom(r.act,7);encounterStep(r,true);
    require(!(r.act.beat[0]&chamberFlag(7)),"early cache");
    for(int depth=0;depth<2;++depth){
        r.p=chamber(r.act,7,depth);
        const int first=r.nEnemies;
        wakeHall(r,7);
        bool native=false;
        for(int i=first;i<r.nEnemies;++i){
            const auto& e=r.enemies[i];
            if(e.arcRole!=1)continue;
            native=true;
            require(e.type==4&&r.act.origins[i]==7&&e.elite<0&&!e.breed&&
                    chapterGlyph(r.campaign,e.type,e.arcRole)==37+place,"native",depth);
            ++beasts;
        }
        require(native&&hallStep(r.act,7)==depth+1,"dungeon",depth);
        if(depth==1&&require(signal(r,3,11,37+place),"dungeon signal"))++signals;
    }
    r.p=hiddenRoom(r.act,7);r.shield=0;r.dashCD=2;encounterStep(r,true);
    if(require((r.act.beat[0]&chamberFlag(7))&&r.shield>0&&r.dashCD==0,"shared secret"))++treasures;
    r.dashCD=2;encounterStep(r,true);
    require(r.dashCD==2,"repeat cache");
}
// Freeze input on either side of a byte copy. A live queued gesture must
// land at the same coordinates with the same recovery on both sides.
static void resumeStep(Run& r,int phase){
    if(!require(valid(r),"before copy",phase))return;
    std::memcpy(&reopened,&r,sizeof(r));
    auto drive=[](Run& h){
        for(int tickNo=0;tickNo<8;++tickNo){
            Input in{};in.move={0,1};in.dash=tickNo==0;
            step(h,in);
        }
    };
    drive(r);drive(reopened);
    if(require(valid(r)&&valid(reopened)&&r.seed==reopened.seed&&r.rng==reopened.rng&&
           r.tick==reopened.tick&&r.hp==reopened.hp&&r.p.x==reopened.p.x&&r.p.y==reopened.p.y&&
           r.nZones==reopened.nZones&&r.nEnemies==reopened.nEnemies&&r.nShots==reopened.nShots&&
           !std::memcmp(&r.act,&reopened.act,sizeof(Act))&&
           !std::memcmp(r.zones,reopened.zones,sizeof(Zone)*r.nZones)&&
           !std::memcmp(&r.campaign,&reopened.campaign,sizeof(Campaign)),"resume",phase))++cuts;
}
static void fight(){
    auto& r=scene;r=baseline;
    auto& a=r.act;
    a.started=a.done=a.taken=14;
    r.p=land(a).sites[4].p;
    marchStep(r);
    const int foe=fromSite(r,4,20);
    if(!require(foe>=0&&a.live[4]==1&&guardianShot(r)>=0,"arrival"))return;
    auto& king=r.enemies[foe];
    for(int i=0;i<600&&king.age<Entrance;++i)foes(r,Dt);
    if(require(king.age>=Entrance&&!king.phase&&signal(r,0,20,25+activeRuler),"opening"))++starts;
    resumeStep(r,0);
    if(!require(fromSite(r,4,20)==foe,"lost actor"))return;
    r.nZones=0;king.hp=king.maxHp*.49f;
    foes(r,Dt);
    if(require(king.phase==1&&!king.action&&r.vault.awakened&&
       signal(r,0,20,25+activeRuler)&&king.clock>0,"transition"))++shifts;
    resumeStep(r,1);
    if(!require(fromSite(r,4,20)==foe,"lost after change"))return;
    r.nZones=0;king.clock=0;foes(r,Dt);
    require(king.phase==1&&king.action==1&&king.clock>0&&r.nZones>0,"second phase",r.nZones);
    // Use a new actor for the last-hit fixture. No phase switch or spawn
    // injected above can be mistaken for damage dealt by the hero.
    r=baseline;r.act.started=r.act.done=r.act.taken=14;
    r.p=land(r.act).sites[4].p;marchStep(r);
    const int closing=fromSite(r,4,20);
    if(!require(closing>=0,"missing last target"))return;
    r.xp=r.need-.5f;r.enemies[closing].hp=0;step(r,{});
    if(!require(r.reward&&r.act.won()&&!r.route.ending&&r.campaign.cleared+1==r.campaign.chapter,
                "due offer"))return;
    const int pickId=r.choice[0];const float xp=r.xp,need=r.need;
    std::memcpy(&reopened,&r,sizeof(r));choose(r,0);choose(reopened,0);
    Collection rack;Deliveries log;
    const int act=r.campaign.chapter;
    if(require(valid(r)&&valid(reopened)&&r.campaign.cleared==act&&r.campaign.secured(act)==30&&
        r.campaign.size==1&&r.campaign.journal[0].id==pickId&&
        r.campaign.journal[0].chapter()==act&&r.xp==xp&&r.need==need&&
        r.route.ending==int(act==4)&&bankAct(r,rack,log,0)==act*4&&
        !bankAct(reopened,rack,log,0)&&log.sound(rack.rack)&&log.find(session,act,0),"settlement"))++committed;
}
static void chart(int act){
    constexpr int ids[]={7,8,1,8};
    Preparation plans[4]{};
    party.begin(sample,ids);
    party.enterCampaign(session,15,plans);
    party.tick(15);
    for(int earlier=1;earlier<act;++earlier){
        party.world.act.done=party.world.act.started=30;
        for(auto& h:party.heroes)h.act.taken=30;
        party.tick(15);
        for(int who=0;who<4;++who)
            require(party.confirmHalt(who,earlier,prepare(party.heroes[who]),true),"group ready",who);
        require(party.depart(15),"group start",earlier);
    }
    const auto& m=land(party.world.act);
    party.heroes[1].p=m.sites[2].p;
    party.heroes[2].p=m.sites[1].p;
    party.tick(15);
    for(int seat=0;seat<4;++seat){
        party.view(seat,reopened);
        if(require(valid(reopened)&&reopened.seed==sample&&reopened.act.seat==seat&&
               reopened.pilot==ids[seat]&&provinceKey(reopened.act)==activeKey&&
               reopened.campaign.ruler()==activeRuler&&reopened.survey.knows(m.sites[1].p)&&
               reopened.survey.knows(m.sites[2].p)&&!reopened.survey.knows(m.sites[4].p),
               "chart",seat))++charts;
    }
}
static int sweep(){
    chapterStudyStage=12;
    constexpr int cases=ProvinceKeys*3;
    std::array<uint32_t,cases> samples{};
    int remaining=cases;
    for(uint32_t seed=1;remaining&&seed<=4096;++seed){
        for(int act=1;act<=ActCount;++act){
            const auto draw=itinerary(seed,act);
            int key=((act-1)*3+draw.region-1)*ProvinceRoutes+int(draw.layout%ProvinceRoutes);
            auto& entry=samples[key*3+draw.guardian-1];
            if(!entry){entry=seed;--remaining;}
        }
    }
    if(remaining)return 2;
    int explored=0;
    for(int index=0;index<cases;++index){
        sample=samples[index];activeKey=index/3;
        const int act=1+activeKey/12;
        activeRuler=3*(act-1)+index%3;
        const int initial=errors;
        for(int hero=0;hero<NPilots;++hero){
            stage(act,hero);
            if(!hero)neighbours();
            fight();
        }
        chart(act);
        ++explored;
        std::printf("D%02d B%02d graph=%d seed=%u heroes=%d errors=%d\n",
                    activeKey/4+1,activeRuler+1,provincePlan(activeKey),sample,NPilots,errors-initial);
    }
    std::printf("encounters=%d openings=%d transitions=%d resumes=%d settlements=%d "
                "locals=%d hunts=%d signals=%d secrets=%d charts=%d errors=%d\n",
                explored,starts,shifts,cuts,committed,beasts,detours,signals,treasures,charts,errors);
    return errors||starts!=cases*NPilots||shifts!=starts||cuts!=starts*2||committed!=starts||
        beasts!=cases*2||detours!=cases||signals!=cases*2||treasures!=cases||charts!=4*cases?1:0;
}
} // namespace pairs_test
int main(){
    std::setvbuf(stdout,nullptr,_IONBF,0);
    return pairs_test::sweep();
}
