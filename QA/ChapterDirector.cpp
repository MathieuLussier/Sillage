// Deterministic paired copy of the last dodge tick, with real terrain.
#define SILLAGE_STUDY 1
#include "Flight.cpp"
#include "ChapterDirector.h"
#include <cstdio>
#include <array>

namespace {
flight::Run subject,counterfactual;
}
int main(){
    using namespace chapter_scene;
    flight::chapterStudyStage=12;
    std::array<uint32_t,144> probes{};
    int missing=int(probes.size());
    for(uint32_t seed=1;seed<=4096&&missing;++seed){
        for(int act=1;act<=4;++act){
            const auto itinerary=flight::itinerary(seed,act);
            const int place=(act-1)*3+itinerary.region-1;
            auto& key=probes[(place*3+itinerary.guardian-1)*4+itinerary.layout%4];
            if(!key){key=seed;--missing;}
        }
    }
    if(missing)return 2;
    int failures=0,damage=0,exits=0;
    for(int index=0;index<int(probes.size());++index){
        Director director;
        const int act=index/36+1;
        uint32_t seen=0;int repeat=0;
        if(director.start(subject,probes[index],act)){
            while(!director.over&&director.tick(subject,counterfactual)){
                if(director.cue==Cue::None)continue;
                const uint32_t mark=1u<<int(director.cue);
                if(seen&mark)++repeat;
                seen|=mark;
            }
        }
        const auto& b=director;
        const bool ok=b.over&&b.place==index/12&&b.chief==(act-1)*3+index/4%3&&!b.error&&!repeat&&
            seen==((2u<<int(Cue::End))-2)&&b.health>0&&b.margin<0&&b.damage>0&&b.evaded==0&&
            b.castAt<b.contactAt&&b.contactAt<b.phaseAt&&b.replyAt>b.phaseAt&&!subject.act.won();
        std::printf("%s seed=%u act=%d R%02d B%02d plan=%d age=%d cues=%x code=%d shape=%d"
            " radius=%.3f inside=%.3f wait=%d contact=%d damage=%.3f evaded=%.3f hp=%.3f phase=%d next=%d\n",
            ok?"PASS":"FAIL",b.seed,b.chapter,b.place+1,b.chief+1,subject.act.plan,b.age,seen,b.error,b.kind,
            b.radius,-b.margin,b.castAt,b.contactAt,b.damage,b.evaded,subject.hp,b.phaseAt,b.replyAt);
        if(!ok)++failures;
        if(b.damage>0)++damage;
        if(b.contactAt&&b.evaded==0&&b.over)++exits;
    }
    std::printf("couples=36 plans=144 inside=%d latestDash=%d errors=%d\n",damage,exits,failures);
    return failures?1:0;
}
