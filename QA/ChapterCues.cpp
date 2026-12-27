// Rehearse the listener without a sound device, PCM, candidate activation or game build.
#define SILLAGE_STUDY 1
#include "Flight.cpp"
#include "ChapterDirector.h"
#include "ChapterCues.h"
#include <cstdio>
#include <cstring>

namespace chapter_rehearsal {
using namespace chapter_listen;
flight::Run run,alternate,untouched;
int failures=0,examples=0,total=0;
void check(bool ok,const char* label,int context=0,int got=0,int wanted=0){
    if(!ok&&++failures<13)std::printf("FAIL %s case=%d got=%d want=%d\n",label,context,got,wanted);
}
void advance(){
    if(++run.tick==60){run.tick=0;++run.seconds;}
}
void rehearse(uint32_t seed,int index){
    chapter_scene::Director director;
    if(!director.start(run,seed,index/36+1)){check(false,"load",index);return;}
    Listener listener;
    int warningAt=0,launchAt=0,hitAt=0,turnAt=0;
    int last[Count]{};
    float peak=0;
    while(!director.over&&director.tick(run,alternate)){
        std::memcpy(&untouched,&run,sizeof(run));
        const auto frame=listener.step(run);
        const auto second=listener.step(run);
        check(!second.count&&frame.battle==second.battle&&frame.surge==second.surge,"duplicate",index);
        check(std::memcmp(&run,&untouched,sizeof(run))==0,"simulation changed",index);
        check(frame.place==director.place&&frame.chief==director.chief,"wrong family",index);
        check(frame.fury<=frame.battle&&frame.surge<=frame.road&&frame.road+frame.battle<=1.0001f,"levels",index);
        peak=std::max(peak,frame.fury);
        for(int j=0;j<frame.count;++j){
            const auto& e=frame.events[j];
            const auto& row=chapterVoiceInfo[e.voice];
            check(e.series==(row.local()?director.place:director.chief),"mixed series",index);
            check(e.take>0&&e.take<=row.variants&&e.take!=last[e.voice],"repeat or invalid take",index);
            last[e.voice]=e.take;
            check(e.gain>0&&e.gain<=1&&std::abs(e.pan)<=.95f,"spatial",index);
            if(j)check(chapterVoiceInfo[frame.events[j-1].voice].priority>=row.priority,"order",index);
            if(row.priority>=5)check(frame.space<.6f,"duck",index);
            if(e.voice==Call1&&!warningAt)warningAt=director.age;
            if(e.voice==Launch1&&!launchAt)launchAt=director.age;
            if(e.voice==Hit1&&!hitAt)hitAt=director.age;
            if(e.voice==Turn&&!turnAt)turnAt=director.age;
            ++total;
        }
        ++examples;
    }
    check(director.over&&!director.error,"director",index,director.error,0);
    check(warningAt==director.castAt&&warningAt>0,"warning",index,warningAt,director.castAt);
    check(launchAt>warningAt&&launchAt<hitAt&&hitAt-launchAt<=12,"release",index,launchAt,hitAt-11);
    check(hitAt==director.contactAt,"contact",index,hitAt,director.contactAt);
    check(turnAt==director.phaseAt,"turn",index,turnAt,director.phaseAt);
    check(peak>.45f,"second phase layer",index,int(peak*100),45);
}
void controls(){
    chapter_scene::Director director;
    check(director.start(run,917,1),"control");
    Listener listener;
    listener.step(run);
    run.nEnemies=35;
    for(int i=0;i<run.nEnemies;++i){
        run.enemies[i]={};
        run.enemies[i].p=run.p;run.enemies[i].hp=30;
    }
    auto pass=[&](int n){Frame f;for(int i=0;i<n;++i){advance();f=listener.step(run);}return f;};
    const auto dense=pass(120);
    check(dense.surge>.99f&&dense.battle==0,"crowd");
    run.nEnemies=0;
    check(pass(60).surge>.99f,"brief gap");
    const auto calm=pass(140);
    check(calm.surge==0&&calm.road>.99f&&calm.bed>.99f,"return to calm");
    run.nZones=8;
    for(int k=0;k<8;++k){
        auto& z=run.zones[k];z={};z.a=run.p;z.a.y+=k%2?-9.f:9.f;
        z.total=z.time=.75f;z.kind=flight::Blast;
        z.source=k<4?20:k<6?4:16;
        z.firstGesture=1+k%4;z.arcRole=k<4?0:k<6?1:2;
    }
    run.fx[0]={flight::Kill,run.p};run.fx[0].attack=3;run.nFx=1;
    const auto warning=pass(1);
    check(warning.count==6&&!warning.contains(Fallen)&&warning.contains(Detour)&&warning.contains(Creature),"reserved space");
    check(warning.events[0].pan>0&&warning.events[1].pan<0&&warning.events[0].gain<1,"left right");
    for(int i=0;i<4;++i)check(warning.contains(Voice(Call1+i*3)),"priority",i);
    Listener far;
    auto distant=run;
    distant.p.y+=75;
    far.step(distant);if(++distant.tick==60){distant.tick=0;++distant.seconds;}
    // Keep the previous curve as a witness, never as the admission test.
    float high=0;
    for(int i=0;i<distant.nZones;++i){
        const auto& z=distant.zones[i];
        const float radius=z.arcRole?23.f:32.f;
        const float t=std::clamp((distance(distant.p,z.a)-3.f)/(radius-3.f),0.f,1.f);
        high=std::max(high,1-t*t*(3-2*t));
    }
    std::printf("outside witness %.9g\n",high);
    const auto quiet=far.step(distant);
    for(int i=0;i<quiet.count;++i)std::printf("remote %s level=%.9g\n",chapterVoiceInfo[quiet.events[i].voice].key,quiet.events[i].gain);
    check(!quiet.count,"out of range");
    for(float reach:{12.f,14.f,17.f,18.f,21.f,23.f,26.f,29.f,32.f,34.f,38.f}){
        const float edge=std::nextafter(reach,0.f);
        check(intensity(3,reach)==1&&intensity(edge,reach)>0&&intensity(reach,reach)==0
            &&intensity(reach+.01f,reach)==0&&intensity(75,reach)==0,"exact cut",int(reach));
    }
    run.nFx=0;
    {
        auto clean=run;
        clean.nZones=0;
        auto tail=listener;
        float prior=warning.space;
        for(int tick=1;tick<=35;++tick){
            if(++clean.tick==60){clean.tick=0;++clean.seconds;}
            const auto f=tail.step(clean);
            if(tick<=22)check(std::abs(f.space-.55f)<.0001f,"hold",tick);
            if(tick>22&&tick<=34)check(f.space>prior&&f.space-prior<.057f,"smooth recovery",tick);
            if(tick>=34)check(f.space==1,"fully recovered",tick);
            check(tail.step(clean).space==f.space&&std::abs(f.road-f.space)<.0001f,"same tick",tick);
            prior=f.space;
        }
    }
    for(int n=0;n<44;++n){
        for(int i=0;i<run.nZones;++i)run.zones[i].time-=flight::Dt;
        const auto f=pass(1);
        if(n==33)check(f.contains(Launch1)&&f.contains(Launch4),"four releases");
    }
    run.nZones=0;
    check(!pass(1).count,"no impact inferred from cancellation");
    run.nZones=1;
    run.zones[0].time=.12f;
    ++run.seconds;
    check(!listener.step(run).count,"no attack replay on reconnect");
    run.nZones=0;
    // A persistent field opens once. No final pulse arrives on expiry.
    run.nZones=1;
    auto& pool=run.zones[0];
    pool.kind=flight::Drain;pool.firstGesture=2;pool.total=pool.time=2;
    check(pass(1).contains(Call2),"pool announced");
    int releases=0,contacts=0;
    for(int tick=1;tick<=120;++tick){
        pool.time-=flight::Dt;
        const auto state=pass(1);
        if(state.contains(Launch2))++releases;
        if(state.contains(Hit2)){
            check(flight::drainDelay(pool)<0&&flight::drainDelay(pool)>=-flight::Dt-.0001f,
                  "pool contact must match damage window");
            ++contacts;
        }
    }
    check(releases==1&&contacts==1,"one release and contact for a persistent field");
    run.nZones=0;
    run.fx[0]={flight::Major,run.p,{}, {21,0}};run.nFx=1;
    run.campaign.cleared=1;
    const auto ended=pass(1);
    check(ended.contains(End)&&!listener.step(run).count,"single death");
    advance();
    const auto stopped=listener.step(run,true);
    check(!stopped.count&&!stopped.road&&!stopped.bed&&!stopped.battle,"muted");
    run.nFx=0;
    const auto off=pass(80);
    check(!off.count&&!off.road&&!off.bed&&!off.battle,"halt");
    // The other two approved act I terrains exist before their additions.
    flight::chapterStudyStage=1;
    run.campaign.region=2;run.campaign.guardian=1;run.campaign.cleared=0;
    const auto first=pass(100);
    check(first.place==-1&&first.chief==0&&!first.road&&!first.bed,"unreleased region");
    run.campaign.chapter=0;
    const auto old=pass(1);
    check(old.chief==-1&&!old.count,"heritage");
    flight::chapterStudyStage=12;
}
}
int main(){
    using namespace chapter_rehearsal;
    flight::chapterStudyStage=12;
    std::array<uint32_t,144> keys{};
    int missing=144;
    for(uint32_t seed=1;seed<=4096&&missing;++seed)for(int act=1;act<=4;++act){
        const auto it=flight::itinerary(seed,act);
        const int region=(act-1)*3+it.region-1;
        auto& key=keys[(region*3+it.guardian-1)*4+it.layout%4];
        if(!key){key=seed;--missing;}
    }
    check(!missing,"seeds");
    for(int i=0;i<144&&!missing;++i)rehearse(keys[i],i);
    controls();
    std::printf("silent pairs=36 layouts=144 frames=%d instructions=%d errors=%d\n",examples,total,failures);
    return failures?1:0;
}
