// Geography, seed domains and traversal, deliberately independent of the
// guardian scripts. Test injected chapters, never credit a run here.
#define SILLAGE_STUDY 1
#include "Flight.cpp"
#include "FirstSteps.h"
#include <cstdio>
#include <cassert>
#include <cstring>
using namespace flight;
namespace {
static Run localHero,replica;
static Team expeditionGroup;
static int failures=0;
static constexpr CampaignId stamp{3,1,4,15};
static bool verify(bool ok,int key,const char* reason,int target=-1){
    if(!ok){
        ++failures;
        if(failures<=80){std::printf("FAIL plan=%d %s target=%d\n",key,reason,target);std::fflush(stdout);}
    }
    return ok;
}
static void chapter(Run& hero,uint32_t seed,int act,int pilot){
    start(hero,{},seed,pilot);beginCampaign(hero,stamp,{});
    if(act==1)return;
    auto& c=hero.campaign;
    auto dest=itinerary(seed,act);
    c.cleared=uint8_t(act-1);
    for(int j=0;j<c.cleared;++j){
        int index=0;
        const auto piece=expeditionPiece(hero,4,index);
        c.spoils[j][3]={piece,uint8_t(index)};
    }
    c.chapter=uint8_t(act);c.region=uint8_t(dest.region);c.guardian=uint8_t(dest.guardian);
    beginAct(hero,0,dest.region);
}
static bool walkTo(Run& hero,V from,V goal,float* distanceOut=nullptr,V* arrival=nullptr){
    V p=from;
    for(int n=0;n<2100&&len2(p-goal)>1;++n){
        const V q=crossingGuide(hero.act,p,goal);
        const V prior=p;
        p=walkRoom(hero,p,p+normal(q-p)*.42f,.4f);
        if(distanceOut)*distanceOut+=std::sqrt(len2(p-prior));
        if(!onTrail(hero.act,p,.399f))return false;
    }
    if(len2(p-goal)>1){
        const V q=crossingGuide(hero.act,p,goal);
        std::printf("stopped %.4f,%.4f toward %.4f,%.4f via %.4f,%.4f depth=%.4f contact=%d\n",
                    p.x,p.y,goal.x,goal.y,q.x,q.y,crossingDepth(hero.act,p),int(inFooting(hero.act,p,.43f)));
        return false;
    }
    if(arrival)*arrival=p;
    return true;
}
static void testMap(int key,uint32_t seed){
    const int id=key/ProvinceRoutes,act=1+id/3;
    chapter(localHero,seed,act,8);
    auto& r=localHero;
    auto& a=r.act;
    if(!verify(provinceKey(a)==key&&usableProvince(a),key,"generation"))return;
    const auto& map=land(a);
    verify(land(a).solidCount>=7&&secretHall(a,7)&&map.annex[1].radius>0,key,"chamber");
    std::memcpy(&replica,&r,sizeof(r));
    verify(land(replica.act).node[0].x==r.p.x&&provinceKey(replica.act)==key,key,"resume");
    verify(!gateOpen(a)&&crossesWall(a,{38,-2},{40,-2},.4f),key,"barrier");
    int dry=0,diagonals=0,obstacles=0,missiles=0,exits=0;
    for(int x=-193;x<32;x+=2)for(int y=-121;y<=121;y+=2){
        const V p{float(x),float(y)};
        if(!onTrail(a,p,.4f))continue;
        ++dry;
        for(int d=1;d<8;d+=2){
            const V q=p+angle(Tau*d/8)*6;
            if(len2(walkRoom(r,p,q,.4f)-q)<.0001f)++diagonals;
        }
    }
    for(const auto& prop:groveObjects(a)){
        const auto& b=prop.box;
        ++obstacles;
        verify(!onTrail(a,b.p,0),key,"footprint",obstacles);
        verify(onTrail(a,constrainRoom(r,b.p,.4f),.399f),key,"ejection",obstacles);
        for(int sign:{-1,1}){
            const V startPos=b.p-b.axis*((b.half.x+1)*float(sign)),endPos=b.p*2-startPos;
            verify(crossesWall(a,startPos,endPos,.15f),key,"occlusion",obstacles);
            if(!onTrail(a,startPos,.4f))continue;
            verify(dot(walkRoom(r,startPos,endPos,.4f)-b.p,b.axis)*sign<0,key,"sweep",obstacles);
            if(missiles<12){
                r.nShots=1;auto& s=r.shots[0];s={};s.life=1;s.r=.18f;s.p=startPos;
                s.hostile=bool(missiles&1);s.vel=(endPos-startPos)*(1.f/Dt);
                projectiles(r,Dt);verify(!r.nShots,key,"missile",obstacles);++missiles;
            }
        }
    }
    verify(dry>1700&&diagonals>3000&&missiles==12,key,"free space");
    const V port=map.sites[0].p;
    // The two bearings straddle the six world marks in the centre.
    // Exercise the whole 22 m fork, not just the initial camera.
    for(int step6=0;step6<=32;++step6){
        const auto hero6=step6?port+angle(step6*Tau/32)*21.999f:port;
        const auto upper6=normal(map.sites[1].p-hero6);
        const auto lower6=normal(map.sites[2].p-hero6);
        verify((upper6.y<0)!=(lower6.y<0),key,"distinct banks",step6);
        for(const auto dir6:{upper6,lower6}){
            const auto still6=sail::FirstSteps::forkSign(dir6.y,-dir6.x,0,false);
            for(const float pulse6:{-3.f,3.f}){
                const auto sign6=sail::FirstSteps::forkSign(dir6.y,-dir6.x,pulse6,false);
                const auto fixed6=sail::FirstSteps::forkSign(dir6.y,-dir6.x,pulse6,true);
                verify(fixed6.x==still6.x&&fixed6.y==still6.y&&fixed6.captionY==still6.captionY&&sign6.captionY==still6.captionY,
                       key,"reduced sign motion",step6);
                verify(dir6.y*(sign6.x-800)>0&&std::abs(sign6.x-800)>196&&
                       std::abs(sign6.x-800)-78>=199&&sign6.x-78>429+8&&sign6.x+78<1182-8&&
                       sign6.y-19>sign6.captionY+14&&sign6.captionY>174&&sign6.y>224&&sign6.y<675,
                       key,"sign, trace and chart",step6);
            }
        }
    }
    for(int i=0;i<encounterCount(a);++i){
        V last=encounterPoint(a,i);
        verify(onTrail(a,last,.6f),key,"event",i);
        for(int j=0;j<i;++j)verify(len2(last-encounterPoint(a,j))>=sq(12.f),key,"event overlap",i);
        for(int j=0;j<supplyCount(a);++j)verify(len2(last-supplyAt(a,j))>=sq(5.f),key,"supply overlap",i);
        for(int stage=1;stage<=3;++stage){
            taleStage(a,i,stage);
            const V next=encounterGoal(a,i);
            verify(onTrail(a,next,.6f)&&!crossesWall(a,last,next,.5f)&&walkTo(r,last,next),key,"event leg",i*10+stage);
            last=next;
        }
        taleStage(a,i,0);
    }
    for(int i=0;i<supplyCount(a);++i)verify(onTrail(a,supplyAt(a,i),.4f),key,"supply",i);
    for(int i=1;i<SiteCount;++i)if(i!=4){
        const V target=map.sites[i].p;
        verify(onTrail(a,target,.45f),key,"site",i);
        exits+=verify(walkTo(r,port,target),key,"route",i);
        exits+=verify(walkTo(r,target,port),key,"reverse",i);
        if(dungeon(a,i)){
            V lobby=chamber(a,i,0),center=chamber(a,i,1);
            verify(walkTo(r,lobby,center)&&walkTo(r,center,target)&&walkTo(r,target,lobby),key,"dungeon",i);
            if(secretHall(a,i)){
                const auto wing=map.annex[i-6].p;
                verify(walkTo(r,center,wing)&&walkTo(r,wing,center),key,"secret",i);
            }
        }
    }
    if(act==2){
        // Compare the streets from each starting objective to the ramparts
        // with the trip via spawn. Count actual travel, including any turns.
        int shortcuts=0;
        for(int site:{1,2}){
            const V from=map.sites[site].p,to=map.sites[3].p;
            float direct=0,via=0;
            const bool complete=walkTo(r,from,to,&direct)&&walkTo(r,from,port,&via)&&walkTo(r,port,to,&via);
            if(verify(complete,key,"district route",site)&&direct+3.f<via)++shortcuts;
            std::printf("II key=%d from=%d direct=%.2f viaSpawn=%.2f\n",key,site,direct,via);
        }
        verify(shortcuts>0,key,"no shorter route through the district");
        // Use the same radius and collision resolver all the way out, starting
        // in the hidden room, then back to an ordinary objective.
        V walker=hiddenRoom(a,7);
        float travelled=0;
        for(const auto point:{chamber(a,7,1),chamber(a,7,2),chamber(a,7,0),map.sites[3].p}){
            if(!verify(walkTo(r,walker,point,&travelled,&walker),key,"exit from chamber",7))break;
        }
        verify(len2(walker-map.sites[3].p)<=1,key,"dungeon return",7);
        std::printf("II key=%d shortcuts=%d return=%.2f\n",key,shortcuts,travelled);
    }
    a.done=14;
    exits+=verify(walkTo(r,port,map.sites[4].p),key,"arena");
    exits+=verify(walkTo(r,map.sites[4].p,port),key,"arena reverse");
    int summons=0;
    for(int pilot=0;pilot<NPilots;++pilot){
        chapter(r,seed,act,pilot);
        for(int n=0;n<185;++n){
            Input drive{};drive.move=normal(V{1,.21f});drive.dash=n==26;drive.cast=n==122;
            step(r,drive);
            if(!verify(onTrail(a,r.p,.399f)&&valid(r),key,"actor",pilot))break;
            if(pilot==8)for(const auto& pet:r.skill.minions)if(pet.life>0){
                ++summons;
                verify(onTrail(a,pet.p,.299f),key,"pet",n);
            }
        }
    }
    verify(summons>0,key,"summons");
    std::printf("D%02d key=%d graph=%d seed=%u sample=%d diag=%d props=%d shot=%d visits=%d/16 pet=%d\n",
        id+1,key,int(a.plan),seed,dry,diagonals,obstacles,missiles,exits,summons);
    std::fflush(stdout);
}
static void checkTeam(uint32_t seed,int key){
    auto& party=expeditionGroup;
    const int ids[]={7,8,1,8};
    Preparation plans[4]{};
    party.begin(seed,ids);party.enterCampaign(stamp,15,plans);
    party.heroes[1].p=land(party.world.act).sites[2].p;party.tick(15);
    for(int n=0;n<4;++n){
        party.view(n,replica);
        verify(provinceKey(replica.act)==key&&valid(replica)&&replica.survey.knows(land(replica.act).sites[2].p)&&
           !replica.survey.knows(land(replica.act).sites[4].p),key,"chart",n);
    }
}
}
int main(){
    chapterStudyStage=12;
    uint32_t maps[ProvinceKeys]{},couples[ActCount][9]{};
    int total=0,samples=0;
    for(uint32_t seed=1;seed<=4096&&(total<36||samples<ProvinceKeys);++seed){
        for(int act=1;act<=4;++act){
            const Itinerary path=itinerary(seed,act);
            const int key=(3*(act-1)+path.region-1)*ProvinceRoutes+int(path.layout%ProvinceRoutes);
            if(!maps[key]){maps[key]=seed;++samples;}
            const int pair=(path.region-1)*3+path.guardian-1;
            if(!couples[act-1][pair]){
                couples[act-1][pair]=seed;++total;
                chapter(replica,seed,act,0);
                verify(replica.campaign.place()==key/4&&replica.campaign.ruler()==3*(act-1)+path.guardian-1,key,"pair",pair);
                verify(itinerary(seed,act,3,1).layout==path.layout&&itinerary(seed,act,3,1).region==path.region,key,"seed domain");
                std::printf("pair %d/%d/%d seed=%u\n",act,path.region,path.guardian,seed);
            }
        }
    }
    verify(total==36&&samples==ProvinceKeys,0,"coverage");
    for(int key=0;key<ProvinceKeys;++key){
        testMap(key,maps[key]);
        if(key<3*ProvinceRoutes)checkTeam(maps[key],key);
    }
    std::printf("couples=%d layouts=%d classes=%d sequences=9^4=6561 theoretical failures=%d\n",total,samples,NPilots,failures);
    return failures?1:0;
}
