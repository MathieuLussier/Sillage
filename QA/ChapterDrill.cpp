// Camera rehearsal, never a campaign win. One real attack on its own
// terrain, including the two side impacts before the central blow.
#define SILLAGE_STUDY 1
#define SILLAGE_DRILL 1
#include "Flight.cpp"
#include <array>
#include <cstdio>

namespace {
flight::Run live,still;
constexpr unsigned tag(chapter_scene::Cue cue){return 1u<<unsigned(cue);}
bool run(uint32_t seed,int act,int place,int id){
    using chapter_scene::Cue;
    chapter_scene::Exercise study;
    unsigned seen=0;
    int before=0,after=0,expires=0,duplicate=0;
    if(study.stage(live,still,seed,act,id)){
        while(!study.over&&study.advance(live,still)){
            if(study.cue==Cue::None)continue;
            if(seen&tag(study.cue))++duplicate;
            seen|=tag(study.cue);
            if(study.cue==Cue::Dodge)before=study.age;
            if(study.cue==Cue::Impact)after=study.age;
            if(study.cue==Cue::Clear)expires=study.age;
        }
    }
    const unsigned required=tag(Cue::Prepare)|tag(Cue::Closing)|tag(Cue::Dodge)|
        tag(Cue::Impact)|tag(Cue::Clear)|tag(Cue::End)|
        (id==1?tag(Cue::Flanks)|tag(Cue::Centre):(study.moving()||study.kind==flight::Drain)?tag(Cue::Release):0u);
    const bool valid=study.over&&!study.error&&study.place==place&&study.chief==place&&live.act.plan==74&&
        !duplicate&&seen==required&&study.damage>0&&study.evaded==0&&study.health==live.hp&&
        before+1==study.due&&after==study.due+5&&study.contactAt==study.due&&
        expires==study.activeUntil+28&&study.margin<0&&study.radius>0&&
        study.zoneCount==study.signals&&(!study.moving()||study.launch>0)&&
        !live.nZones&&!live.nShots&&!live.dead&&!live.reward&&!live.act.won()&&!live.route.ending;
    std::printf("%s R%02d-X%02d seed=%u at=%d code=%d tags=%x hp=%.3f source=%d type=%d "
        "radius=%.3f inside=%.3f effects=%d/%d launch=%d due=%d damage=%.3f avoided=%.3f expires=%d\n",
        valid?"PASS":"FAIL",place+1,id,seed,study.age,study.error,seen,live.hp,study.source,study.kind,
        study.radius,-study.margin,study.signals,study.zoneCount,study.launch,study.due,study.damage,
        study.evaded,study.activeUntil);
    return valid;
}
}
int main(){
    flight::chapterStudyStage=12;
    std::array<uint32_t,12> seeds{};
    for(uint32_t seed=1;seed<=4096;++seed)for(int act=1;act<=4;++act){
        const auto pick=flight::itinerary(seed,act);
        if(pick.region!=pick.guardian||pick.layout%4!=0)continue;
        auto& key=seeds[(act-1)*3+pick.region-1];
        if(!key)key=seed;
    }
    int count=0,fails=0;
    for(int i=0;i<12;++i){
        if(!seeds[i])return 2;
        for(int id=i?6:1;id<=13;++id){
            ++count;
            if(!run(seeds[i],i/3+1,i,id))++fails;
        }
    }
    std::printf("paired=%d locations=%zu legacy=5 regional=96 failed=%d\n",count,seeds.size(),fails);
    return fails||count!=101?1:0;
}
