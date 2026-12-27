// Boundary tests at the normal 60 Hz. All starting positions are injected.
// These tests never stand in for captures, a vote or an extracted run.
#define SILLAGE_STUDY 1
#include "Flight.cpp"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace flight;
namespace {
Run state,base;
Team seats;
constexpr CampaignId id{61,48,33,11};
int hits(const Run& r,int glyph,int kind){
    int n=0;
    for(int i=0;i<r.nFx;++i){
        const auto& f=r.fx[i];
        if(f.kind==Pulse&&f.attack&&f.c.y==float(kind)){
            assert(validNumber(f));
            const int expected=chapterGlyph(r.campaign,int(f.c.x),int(f.attack)-1);
            assert(expected==glyph);++n;
        }
    }
    return n;
}
void reset(){
    state=base;state.dashCD=state.invuln=state.shield=state.dashTime=0;
    state.nFx=state.nZones=state.nEnemies=state.nShots=0;
    state.p=land(state.act).sites[1].p;
}
void check(int kind,int src,int role,int location,bool evade){
    reset();
    auto& r=state;
    const V c=r.p;
    const bool beam=kind==Beam;
    const V a=beam?c-V{3,0}:c,b=beam?c+V{3,0}:c;
    zone(r,kind,a,1.63f,Dt*1.5f,src,b);
    Zone& z=r.zones[0];z.arcRole=role;
    gestureMark(r,0,src%4);
    assert(z.firstGesture==unsigned(src%4+1));
    const float radius=dangerRadius(z);
    assert(std::abs(radius-1.87f)<.00001f);
    const int place=std::abs(location);
    const float gap=radius+(location<0?-.001f:.001f);
    const V target=place==1?c+V{0,gap}:place==2?a-V{gap,0}:b+V{gap,0};
    r.p=target;const float hp=r.hp;
    areas(r,Dt);
    assert(r.nZones==1&&r.hp==hp&&r.nFx==0);
    // This is the actual last opportunity. The shot is due this tick.
    Input in{};in.dash=evade;in.move=evade?V{0,1}:V{};
    pilot(r,in);areas(r,Dt);
    assert(!r.nZones&&hits(r,chapterGlyph(r.campaign,src,role),kind)==1);
    assert((r.hp<hp)==(location<0&&!evade));
    r.nFx=0;r.p=c;r.invuln=0;const float after=r.hp;areas(r,Dt);
    assert(r.hp==after&&r.nFx==0);
}
void pullAndPools(){
    for(int inside=0;inside<2;++inside){
        reset();
        auto& r=state;
        const V c=r.p;
        zone(r,Drain,c,2.25f,1.2f,20);
        const V target=c+V{0,inside?2.249f:2.251f};
        r.p=target;const float hp=r.hp;
        for(int i=0;i<44;++i)areas(r,Dt);
        assert(r.hp==hp&&drainDelay(r.zones[0])>0);
        areas(r,Dt);areas(r,Dt);
        assert((r.hp<hp)==bool(inside));
        while(r.nZones)areas(r,Dt);
        const float last=r.hp;r.invuln=0;areas(r,Dt);assert(r.hp==last);
        r.p=target;zone(r,Vortex,c,2.25f,.6f,17);areas(r,Dt);
        assert((r.p.y<target.y)==bool(inside));
        r.dashTime=.1f;const V p=r.p;areas(r,Dt);assert(len2(r.p-p)==0);
    }
}
void lanes(){
    reset();auto& r=state;
    const V at=r.p;
    for(int type:{1,12,16}){
        r.nEnemies=1;
        Enemy& e=r.enemies[0];e={};e.type=type;
        e.p=at-V{6,0};e.dir={1,0};e.r=.65f;
        e.hp=e.maxHp=150;e.uid=5;e.rush=.4f;e.warn=.4f;e.age=2.f;e.clock=2;
        r.p=at+V{0,6};
        const auto goal=chargeEnd(r,0);
        assert(len2(goal-e.p)>sq(8.f));
        int n=0;
        while(e.warn>0||e.rush>0){foes(r,Dt);assert(++n<68);}
        assert(len2(e.p-goal)<sq(.002f));
    }
    for(int type:{2,9}){
        auto& e=r.enemies[0];e={};e.p=at;e.dir={1,0};e.type=type;e.warn=.5f;
        const int rays=drawnBows(r.act,e);
        assert(rays==(type==9?3:1));r.nShots=0;
        looseRank(r,e,rays);
        assert(r.nShots==rays);
        for(int i=0;i<rays;++i){
            auto lane=arrowPath(r.act,e,i);const auto& s=r.shots[i];
            assert(len2(s.p+s.vel*s.life-lane.end)<sq(.001f));
            assert(s.hostile&&s.r==.18f);
        }
    }
}
void sideDoors(){
    reset();auto& r=state;
    Enemy king{};king.type=20;king.hp=45;king.maxHp=100;king.phase=1;
    king.p=r.p-V{6,0};king.dir={1,0};king.action=2;
    funeralMarch(r,king);gestureMark(r,0,1);
    assert(r.nZones==3);
    for(int i=0;i<3;++i){
        const auto& z=r.zones[i];const float d=segment(r.p,z.a,z.b);
        assert(z.kind==Beam&&z.source==20);
        assert((d<sq(dangerRadius(z)))==(i==2));
        assert(std::abs(z.time-(i==2?2.02f:1.22f))<.001f);
        assert(delayedMiddle(chapterGlyph(r.campaign,z.source),z.total)==(i==2));
        assert(!delayedMiddle(26,z.total)&&!delayedMiddle(25,1.46f));
        assert(std::abs(FuneralDelay-.8f)<.0001f);
        assert(z.firstGesture==unsigned(i==0?2:0));
    }
    const float life=r.hp;
    int events=0;
    for(int n=0;n<74;++n){
        assert(r.nZones==3&&r.zones[2].time>FuneralDelay);
        r.nFx=0;areas(r,Dt);events+=hits(r,25,Beam);
    }
    assert(events==2&&r.nZones==1&&r.hp==life&&r.zones[0].time<=FuneralDelay);
    assert(delayedMiddle(25,r.zones[0].total));
    r.p=r.p+V{0,3.65f};
    for(int n=0;n<49;++n){r.nFx=0;areas(r,Dt);events+=hits(r,25,Beam);}
    assert(events==3&&r.nZones==0&&r.hp==life);
}
// Reconstruct the footprint in world axes (a quarter turn) from the
// published score, including independent marks on separated adventurers.
// Run this on the simulation queue, not on the rendering preview.
void checkPhrases(){
    reset();
    auto& team=seats;
    team.world=state;team.count=4;team.current=0;
    auto& r=team.world;
    const V at=r.p,origin=at-V{0,7},focus=at+V{0,2};
    constexpr int count=int(sizeof(ChapterScore)/sizeof(ChapterScore[0]));
    int solo=0,full=0;
    for(int layout=0;layout<5;++layout){
        group=layout?&team:nullptr;
        team.connected=layout==4?7:15;
        for(int i=0;i<4;++i){
            auto& h=team.heroes[i];h=state;
            h.p=at+V{float((i&1)*6),float((i>>1)*6)};
        }
        // 2: overlap the first pair and put the third outside the clearing.
        // 3: same geometry, with the fourth down. 4: disconnected instead.
        if(layout>=2){
            team.heroes[1].p=at+V{4.79f,0};
            team.heroes[2].p=focus+V{0,16.1f};
            team.heroes[3].dead=layout==3;
        }
        const int attended=layout==1?4:layout==2?2:1;
        for(int idx=0;idx<count;++idx){
            const int mode=idx<110?-1:(idx-110)%8;
            const int role=mode<0?0:mode<2?1:mode<6?2:3;
            const int source=role==0?20:role==1?4:role==2?16:mode==6?11:18;
            const unsigned stamp=role==1||role==2?513u:0u;
            const auto& phrase=ChapterScore[idx];
            int required=0;
            for(int n=0;n<phrase.count;++n)
                required+=ChapterParts[phrase.first+n].origin==3?attended:1;
            assert(required>0&&required<MaxZones);
            auto inject=[&](){return chapter_play::perform(r,idx,origin,at,{0,2},focus,16,source,role);};
            // Missing a single slot must not publish a partial shape.
            r.nZones=MaxZones+1-required;
            r.zones[r.nZones-1].source=42;
            const auto skipped=inject();
            assert(skipped==0&&r.nZones==MaxZones+1-required&&r.zones[r.nZones-1].source==42);
            const int begin=MaxZones-required;
            r.nZones=begin;
            const auto applied=inject();
            assert(applied==phrase.recovery&&applied>0&&r.nZones==MaxZones);
            if(role!=3)gestureMark(r,begin,idx%4,stamp);
            int pos=begin,first=-1;
            float timing=999;
            for(int n=0;n<phrase.count;++n){
                const auto& part=ChapterParts[phrase.first+n];
                for(int j=0;j<(part.origin==3?attended:1);++j){
                    const int seat=layout==2&&j==1?3:j;
                    const V centre=part.origin==0?at:part.origin==1?origin:part.origin==2?focus:
                        part.origin==3?team.heroes[seat].p:(at+origin)*.5f;
                    const auto& z=r.zones[pos];
                    const auto& a=part.from;const auto& b=part.to;
                    const V expectedEnd=part.kind==Beam?centre+V{-b.y,b.x}:V{};
                    assert(len2(z.a-(centre+V{-a.y,a.x}))<1.e-8f&&len2(z.b-expectedEnd)<1.e-8f);
                    assert(z.kind==part.kind&&z.time==part.seconds&&z.total==z.time&&z.r==part.radius);
                    assert(z.source==source&&z.arcRole==unsigned(role));
                    assert(z.byMonster==unsigned(role==1&&ordinaryMonster(0,source)));
                    assert(timedDamage(z)||z.kind==Drain);
                    const float delay=part.kind==Drain?.75f:part.seconds;
                    if(delay<timing){timing=delay;first=pos;}
                    ++pos;
                }
            }
            assert(pos==MaxZones&&first>=begin&&timing>0);
            for(int j=begin;j<pos;++j){
                bool signedHere=role!=3&&j==first;
                assert(r.zones[j].firstGesture==(signedHere?unsigned(1+idx%4):0u));
                assert(r.zones[j].signer==(signedHere?stamp:0u));
            }
            if(layout==0)solo+=required;
            if(layout==1)full+=required;
        }
    }
    group=nullptr;
    r.nZones=0;
    assert(solo==701&&full>solo);
    std::printf("PASS %d scores in five party layouts, %d solo shapes, %d split shapes, exact capacity and one short\n",count,solo,full);
}
void downed(){
    auto& t=seats;t.world=base;
    for(int i=0;i<4;++i)t.heroes[i]=base;
    t.connected=15;t.count=4;t.current=0;
    t.world.campaign.roster=15;
    t.world.dead=t.heroes[0].dead=true;t.world.hp=t.heroes[0].hp=0;
    for(int i=1;i<4;++i){auto& h=t.heroes[i];h.invuln=0;h.shield=0;}
    const V at=base.p;
    t.world.nFx=0;
    zone(t.world,Mine,at,2.f,Dt*.5f,20);
    group=&t;t.select(1);areas(t.world,Dt);t.select(0);group=nullptr;
    assert(!t.world.nZones&&hits(t.world,25,Mine)==1);
    for(int i=1;i<4;++i)assert(t.heroes[i].hp<base.hp);
}
}
int main(){
    std::setvbuf(stdout,nullptr,_IONBF,0);
    // Keep terrain II of act I and layout 101 while exercising B01.
    // Seed 917 draws the second then the third guardian as the pool grows.
    start(base,{},223,0);beginCampaign(base,id,{});
    assert(valid(base)&&base.campaign.region==2&&base.campaign.ruler()==0);
    for(int kind:{Blast,Mine,Beam})for(int src:{0,10,15,16,17,18,20}){
        for(int role=0;role<3;++role){
            for(int j=1;j<=(kind==Beam?3:1);++j){
                check(kind,src,role,j,false);check(kind,src,role,-j,false);check(kind,src,role,-j,true);
            }
        }
    }
    puts("PASS 315 timed contacts, capsule tips, 1 mm either side, last dodge, expired");
    pullAndPools();puts("PASS delayed pool and pull through the last tick");
    lanes();puts("PASS three charges and both bow paths");
    sideDoors();puts("PASS B01 both flanks, lane, aftershock and safe return");
    checkPhrases();
    downed();puts("PASS one impact for three allies despite a downed host");
}
