// Cartography of staged casts. Same 60 Hz steering, pawn clearance, party
// binding and delayed damage as the game. No kill, settlement or save credit.
#define SILLAGE_STUDY 1
#include "Flight.cpp"
#include <array>
#include <cstdio>
#include <cassert>
#include <algorithm>

namespace footing {
using namespace flight;
constexpr int Reaction=14; // first movement on step 15, after 233 ms
constexpr int Limit=320;
constexpr float Safety=.15f;
struct Hit {
    Zone zone;
    int start=0,end=0;
};
struct Script {
    std::array<Hit,MaxZones> list{};
    int size=0,end=0;
    V source{};
    float body=0;
    int first=Limit;
    void load(const Run& r,V caster,float radius){
        source=caster;body=radius;end=0;size=r.nZones;first=Limit;
        assert(size>0&&size<=MaxZones);
        for(int i=0;i<size;++i){
            auto& window=list[i];window.zone=r.zones[i];
            auto z=window.zone;
            assert(timedDamage(z)||z.kind==Drain);
            // Repeated subtraction, not seconds rounded to centiseconds.
            // Include the last active tick of each persistent pool.
            window.start=window.end=0;
            for(int t=1;t<Limit;++t){
                z.time-=Dt;
                if(!window.start&&(z.kind==Drain?drainDelay(z)<0:z.time<=0))window.start=t;
                if(z.time<=0){window.end=t;break;}
            }
            assert(window.start>Reaction&&window.end>=window.start);
            end=std::max(end,window.end);first=std::min(first,window.start);
        }
    }
    static float gap(const Zone& z,V p){
        const float d=z.kind==Beam?segment(p,z.a,z.b):len2(p-z.a);
        return std::sqrt(d)-dangerRadius(z);
    }
    float clearance(V p,int t)const{
        float nearest=body?std::sqrt(len2(p-source))-body:80.f;
        if(t>=first)for(int i=0;i<size;++i){
            const auto& h=list[i];
            if(t>=h.start&&t<=h.end)nearest=std::min(nearest,gap(h.zone,p));
        }
        return nearest;
    }
};
struct Exit {
    V dir{};
    int frames=0;
    float gap=0;
    V command(int t)const{return t>Reaction&&t<=Reaction+frames?dir:V{};}
};
struct Totals {
    int phrases=0,shapes=0,walking=0,safe=0,hits=0,miss=0,starts=0;
    int contacts=0,companions=0,frames=0,checks=0;
    float least=90.f;
};
static Run baseline;
static Team team;
static Script chart;
static Totals total;

static bool chooseExit(const Run& r,Exit& path,int turn){
    const float speed=stride(r);
    const float phi=turn*Tau/16.f;
    // A straight walk followed by a stop is deliberately more restrictive
    // than the game's free heading changes. Try standing still first.
    for(int duration:{0,30,48,20,60,42,74}){
        for(int k=0;k<(duration?48:1);++k){
            const float a=phi+((k*17)%48)*Tau/48;
            const Exit trial{angle(a),duration,0};
            V pos=r.p,velocity{};
            float margin=90.f;
            for(int t=1;t<=chart.end;++t){
                {
                    const V move=clip(trial.command(t),1.f);
                    velocity=velocity*.65f+move*(speed*.35f);
                    pos=walkRoom(r,pos,pos+velocity*Dt,.4f);
                }
                margin=std::min(margin,chart.clearance(pos,t));
                if(margin<Safety)break;
            }
            if(margin>=Safety){
                path=trial;path.gap=margin;
                return true;
            }
        }
    }
    return false;
}
static void stage(uint32_t seed,int act){
    start(baseline,{},seed,8);
    beginCampaign(baseline,{68,43,17,1},{});
    for(int k=1;k<act;++k){
        baseline.act.started=baseline.act.done=baseline.act.taken=30;
        step(baseline,{});
        assert(leaveHalt(baseline,prepare(baseline)));
    }
    assert(baseline.seed==seed&&baseline.campaign.chapter==act&&valid(baseline));
}
static void placeParty(V centre,V axis,int site){
    const V flank=side(axis);
    // All four see the same geometry. Include seats at different radii
    // and on both sides of the lines, using only the actual walkable area.
    constexpr V starts[]={{2.7f,0},{.3f,5.6f},{.3f,-5.6f},{-4.7f,5.4f}};
    team.count=4;team.connected=15;team.current=0;
    for(int i=0;i<4;++i){
        auto& r=team.heroes[i];r=baseline;
        // The guardian cannot be reached with a shut portcullis. If the
        // gate is not open, walkBanks repairs an old invalid save by
        // returning the party to the entrance even on an idle command.
        if(site==4){
            r.act.started=r.act.done=r.act.taken=14;
            r.act.next[3]=0;
            assert(gateOpen(r.act));
        }
        r.act.started|=1<<site;
        r.p=constrainRoom(r,centre+axis*starts[i].x+flank*starts[i].y,.4f);
        r.nEnemies=r.nFx=r.nZones=r.nShots=0;
        r.velocity={};r.fire=60;r.invuln=r.grace=r.dashTime=r.shield=0;
        r.hp=r.maxHp;
        for(int j=0;j<5;++j){
            auto& pet=r.skill.minions[j];
            pet.p=walkRoom(r,r.p,r.p+angle(j*Tau/5)*1.43f,.3f);
            pet.life=12;pet.wait=.2f;
        }
        team.scores[i]={};
    }
    team.world=team.heroes[0];
}
// attack 0..9 is a chapter guardian, 0..11 the three sets of B01,
// 12..19 the host creature, hunt, chamber and distinctive event.
static void cast(int region,int chief,int attack,int turn){
    const int slot=attack-12;
    const int site=slot<0?4:slot<2?7:slot<6?5:slot==6?7:8;
    const auto centre=land(baseline.act).sites[site].p;
    const auto axis=angle(float(turn)*Tau/16);
    placeParty(centre,axis,site);
    auto& r=team.world;group=&team;
    const V anchor=constrainRoom(r,centre-axis*4.4f,.4f);
    Enemy foe{};
    foe.p=anchor;foe.uid=117;foe.dir=normal(r.p-foe.p);
    foe.type=slot<0?20:slot<2?4:16;
    foe.arcRole=slot<0?0u:slot<2?1u:2u;
    foe.maxHp=100;foe.hp=100;
    foe.r=slot<0?1.85f:slot<2?.36f:1.2f;
    if(slot<0&&!chief){
        foe.phase=int(attack>=4);foe.action=attack%4+1;
        foe.hp=attack>=8?23.f:attack>=4?41.f:100.f;
        funeralMarch(r,foe);
    }else if(slot<6){
        const int ordinal=slot<0?attack:slot<2?slot:slot-2;
        const int cycle=slot<0?4:2;
        foe.phase=int(ordinal>=cycle);
        foe.action=ordinal%cycle+1;
        if(foe.phase)foe.hp=41.f;
        assert(chapter_play::strike(r,foe,slot<0&&attack>=8?attack:-1));
        const int index=slot<0?(chief-1)*10+attack:110+region*8+slot;
        assert(foe.clock==ChapterScore[index].recovery);
    }else{
        const float delay=chapter_play::mechanism(r,slot==7,centre,axis);
        assert(delay==ChapterScore[110+region*8+slot].recovery);
    }
    // Measure this complete footprint only. Body clearance is frozen at
    // its launch position. Summoned enemies and subsequent casts are not
    // part of the scenario. The party's 20 companions do move normally.
    r.nFx=r.nEnemies=r.nShots=0;
    chart.load(r,anchor,slot<6?foe.r+BodyReach:0.f);
    group=nullptr;
}
static bool rehearse(int region,int chief,int attack,int turn){
    auto& r=team.world;
    ++total.phrases;total.shapes+=chart.size;
    Exit paths[4]{};
    int moved=0;
    float minimum=90.f;
    bool ready=true;
    for(int i=0;i<4;++i){
        ++total.starts;
        const auto& h=team.heroes[i];
        if(!chooseExit(h,paths[i],turn)){
            if(++total.miss<=24)std::printf("NO_EXIT seed=%u R%02d B%02d move=%d angle=%d seat=%d x=%.2f y=%.2f shapes=%d first=%d end=%d\n",
                r.seed,region+1,chief+1,attack,turn,i,h.p.x,h.p.y,chart.size,chart.first,chart.end);
            ready=false;
        }else if(paths[i].frames)++moved;
        for(int j=0;j<chart.size;++j){
            if(Script::gap(chart.list[j].zone,h.p)<0){++total.contacts;break;}
        }
    }
    if(!ready)return false;
    group=&team;
    int failed=0;
    for(int t=1;t<=chart.end+1;++t){
        r.nFx=0;
        for(int i=0;i<4;++i){
            team.select(i);
            Input input{};input.move=paths[i].command(t);
            const V before=r.p;
            pilot(r,input);
            const float travel=std::sqrt(len2(r.p-before));
            if(travel>(t<=Reaction?.0001f:stride(r)*Dt+.001f)){
                if(!(failed&64))std::printf("STEP seed=%u seat=%d t=%d metres=%.6f x=%.2f y=%.2f opened=%d\n",
                    r.seed,i,t,travel,before.x,before.y,int(gateOpen(r.act)));
                failed|=64;
            }
            const float gap=chart.clearance(r.p,t);
            minimum=std::min(minimum,gap);
            if(gap<Safety-.001f)failed|=1;
            if(!onTrail(r.act,r.p,.399f))failed|=2;
            for(const auto& pet:r.skill.minions){
                if(pet.life<=0||!onTrail(r.act,pet.p,.299f))failed|=4;
                ++total.companions;
            }
            ++total.frames;
        }
        areas(r,Dt);
        team.select(0);
        for(int i=0;i<4;++i){
            const auto& h=team.heroes[i];
            if(h.hp!=h.maxHp||h.shield||h.dashTime||h.invuln||h.grace||h.dead)failed|=8;
        }
        for(int i=0;i<r.nFx;++i)if(r.fx[i].kind==Hurt)failed|=16;
        if((r.nZones==0)!=(t>=chart.end))failed|=32;
        ++total.checks;
        if(++r.tick==60){r.tick=0;++r.seconds;}
    }
    group=nullptr;
    if(failed){
        if(++total.hits<=24)std::printf("REPLAY seed=%u R%02d B%02d move=%d angle=%d flags=%d clearance=%.6f\n",
            r.seed,region+1,chief+1,attack,turn,failed,minimum);
        return false;
    }
    total.least=std::min(total.least,minimum);total.walking+=moved;total.safe+=4;
    std::printf("EXIT seed=%u R%02d B%02d plan=%d move=%d angle=%d shapes=%d first=%d end=%d margin=%.5f walking=%d",
        r.seed,region+1,chief+1,r.act.plan,attack,turn,chart.size,chart.first,chart.end,minimum,moved);
    for(int i=0;i<4;++i){
        const auto& p=paths[i];
        std::printf(" p%d=%.6f,%.6f,%d",i,p.dir.x,p.dir.y,p.frames);
    }
    std::puts("");
    return true;
}
int survey(){
    chapterStudyStage=12;
    std::array<uint32_t,144> probes{};
    int missing=int(probes.size());
    for(uint32_t seed=1;seed<=4096&&missing;++seed)for(int act=1;act<=4;++act){
        const auto draw=itinerary(seed,act);
        const int place=(act-1)*3+draw.region-1;
        auto& key=probes[(place*3+draw.guardian-1)*4+draw.layout%4];
        if(!key){key=seed;--missing;}
    }
    assert(!missing);
    bool success=true;
    for(int key=0;key<int(probes.size());++key){
        const int region=key/12,chief=region/3*3+key/4%3;
        stage(probes[key],region/3+1);
        assert(baseline.campaign.place()==region&&baseline.campaign.ruler()==chief);
        for(int action=0;action<20;++action){
            if(action>=10&&action<12&&chief)continue;
            // Region-specific threats have no dependency on a guardian.
            // Exercise all four terrain plans, varying the facing.
            if(action>=12&&chief%3)continue;
            const int turn=(key%4*5+action*3+region)%16;
            cast(region,chief,action,turn);
            if(!rehearse(region,chief,action,turn))success=false;
        }
    }
    std::printf("FOOTING plans=%zu casts=%d volumes=%d starts=%d threatened=%d walk=%d safe=%d minimal=%.6f "
                "party_ticks=%d hero_checks=%d follower_checks=%d no_exit=%d wrong=%d\n",
                probes.size(),total.phrases,total.shapes,total.starts,total.contacts,total.walking,total.safe,
                total.least,total.checks,total.frames,total.companions,total.miss,total.hits);
    return success&&total.phrases==1848&&total.safe==total.starts&&total.walking>=total.contacts&&
           total.frames==4*total.checks&&total.companions==5*total.frames?0:1;
}
}
int main(){
    setvbuf(stdout,nullptr,_IONBF,0);
    return footing::survey();
}
