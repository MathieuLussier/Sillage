// Offline bench of the production mixer against every currently shipped pair.
// Requires only the private UFS files, not a user profile or the sound device.
#include "ChapterMix.h"
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

namespace {
using namespace chapter_listen;
int failed=0,checks=0;
void check(bool ok,const char* detail){
    ++checks;
    if(!ok&&++failed<20)std::printf("FAIL %s\n",detail);
}
using Data=std::vector<int16_t>;
struct Fixture {
    Bank bank{};
    Data tracks[Count][3];
    int total=0;
    bool read(int place,int chief){
        bank.place=place;bank.chief=chief;
        for(int j=0;j<Count;++j){
            const auto& meta=chapterVoiceInfo[j];
            const int index=meta.local()?place:chief;
            if(index<0)continue;
            const std::string prefix=std::string("Content/Score/Chapters/")+
                (index<9?"0":"")+std::to_string(index+1)+"/"+meta.key;
            for(int k=0;k<takes(meta);++k){
                const auto path=prefix+(meta.variants?"-"+std::to_string(k+1):"")+".pcm";
                std::ifstream f(path,std::ios::binary|std::ios::ate);
                if(!f){std::printf("missing %s\n",path.c_str());return false;}
                const std::streamoff bytes=f.tellg();
                if(bytes<4||bytes%4||bytes>32000*4*180)return false;
                auto& data=tracks[j][k];
                data.resize(size_t(bytes/2));
                f.seekg(0);
                if(!f.read(reinterpret_cast<char*>(data.data()),bytes))return false;
                bank.clips[j][k]={data.data(),int(bytes/4)};
                ++total;
            }
        }
        return bank.available();
    }
};
// Each new recording is already mastered. Check both the attack and
// the tail, without a per-guardian filter or a prior take's state.
void guardianTakes(const Bank& bank){
    Mixer mix;
    int checked=0;
    for(int j=Breath;j<=End;++j)for(int k=0;k<takes(chapterVoiceInfo[j]);++k){
        mix.attach(bank);
        Frame f;
        f.place=bank.place;f.chief=bank.chief;f.count=1;
        f.events[0]={Voice(j),bank.chief,k+1,1,0};
        mix.queue(bank,f);
        const auto clip=bank.clips[j][k];
        const int rank=chapterVoiceInfo[j].priority;
        const float gain=rank>=6?.92f:rank>=4?.69f:.48f;
        mix.begin(clip.frames,1,0,true,false);
        int first=clip.frames;
        bool clean=true;
        for(int n=0;n<clip.frames;++n){
            float l=0,r=0;
            mix.sample(l,r,1,1);
            if(std::max(std::abs(l),std::abs(r))>33*gain)first=std::min(first,n);
            clean=clean&&std::abs(l-clip.pcm[2*n]*gain)<.01f&&
                         std::abs(r-clip.pcm[2*n+1]*gain)<.01f;
        }
        check(clean&&first<1600&&!mix.playing,"guardian timbre, onset and duration");
        ++checked;
    }
    check(checked==36,"guardian takes");
}
void exercise(int place,int chief){
    Fixture f;
    if(!f.read(place,chief)){check(false,"pair unavailable");return;}
    auto& bank=f.bank;
    if(place==chief)guardianTakes(bank);
    Mixer mix;
    mix.attach(bank);
    check(mix.ready&&f.total==(place<0?54-16:54),"bank");
    Frame block;
    block.place=place;block.chief=chief;
    block.bed=block.road=block.surge=place>=0?1.f:0.f;
    block.battle=block.fury=place<0?1.f:0.f;
    mix.queue(bank,block);
    double left=0,right=0,difference=0;
    for(int pass=0;pass<4;++pass){
        if(pass==1){block.road=block.surge=0;block.battle=block.fury=1;mix.queue(bank,block);}
        const float fx=pass>=2?0.f:1.f;
        const float music=pass>=2?0.f:1.f;
        mix.begin(32000,fx,music,pass!=3,false);
        for(int i=0;i<32000;++i){
            float l=0,r=0;
            mix.sample(l,r,fx,1);
            check(std::isfinite(l)&&std::isfinite(r),"finite");
            if(pass<2){left+=l*l;right+=r*r;difference+=std::abs(l-r);}
            if(pass==3&&i>8)check(l==0&&r==0,"muted buses");
        }
    }
    check(left>0&&right>0&&difference>0,"stereo");
    check(mix.combat.position%mix.finale.wave.frames==mix.finale.position,"beat lock");
    if(place>=0)check(mix.way.position%mix.company.wave.frames==mix.company.position,"road beat lock");
    mix.attach(bank);
    block={};block.place=place;block.chief=chief;block.count=1;
    for(int i=0;i<4;++i)for(int take=1;take<=2;++take){
        mix.attach(bank);
        block.events[0]={Voice(Call1+i*3),chief,take,1,.5f};
        mix.queue(bank,block);
        const float gain=.92f;
        check(std::abs(mix.live[0].l-gain*.685f)<.0001f&&
              std::abs(mix.live[0].r-gain*1.315f)<.0001f,"call level and pan");
    }
    mix.attach(bank);
    block.events[0]={Wound,chief,1,1,0};
    for(int i=0;i<3;++i)mix.queue(bank,block);
    check(mix.live[0].l==.48f&&std::abs(mix.live[1].l-.339814f)<.0001f&&
          mix.live[2].l==mix.live[1].l,"reaction trim once");
    block.events[0]={Hit1,chief,1,1,0};mix.queue(bank,block);
    check(mix.live[3].l==.69f,"contact intact");
    mix.begin(11200,1,0,true,false);
    for(int j=0;j<11200;++j){float l=0,r=0;mix.sample(l,r,1,1);}
    block.events[0]={Wound,chief,2,1,0};mix.queue(bank,block);
    check(mix.live[mix.playing-1].r==.48f,"reaction recovery");
    mix.attach(bank);mix.queue(bank,block);
    check(mix.live[0].r==.48f,"fresh bank");
    mix=Mixer{};mix.attach(bank);
    for(int i=0;i<Mixer::Lanes;++i){
        block.events[0]={Stride,chief,1,.6f,.15f};
        mix.queue(bank,block);
    }
    block.events[0]={Call1,chief,2,.8f,-.85f};mix.queue(bank,block);
    block.events[0]={Wound,chief,1,.4f,.85f};mix.queue(bank,block);
    block.events[0]={Stride,chief,1,.6f,.15f};mix.queue(bank,block);
    check(mix.playing==Mixer::Lanes&&mix.replaced==2&&mix.discarded==1&&mix.hits[Call1]==1,
          "crowd priority");
    mix.begin(533,0,1,true,false);
    for(int j=0;j<533;++j){
        float l=0,r=0;mix.sample(l,r,0,1);check(l==0&&r==0,"effects bus");
    }
    int duration=0;
    for(int j=0;j<mix.playing;++j)duration=std::max(duration,mix.live[j].track.frames);
    mix.begin(duration,1,0,false,false);
    for(int j=0;j<duration;++j){
        float l=0,r=0;mix.sample(l,r,1,1);
    }
    check(!mix.playing,"release");
    Bank broken=bank;broken.clips[Fight][0]={};mix.attach(broken);
    check(!mix.ready&&!mix.playing,"incomplete bank");
    std::printf("Pair %d/%d clips=%d stereo=%g priority=%d\n",place+1,chief+1,
                f.total,difference/64000.,mix.hits[Call1]);
}
}
int main(){
    int pairs=0;
    for(int i=0;i<12;++i)if(flight::chapterActive(i))
        for(int j=i-i%3;j<i-i%3+3;++j)if(flight::chapterActive(j)){
            exercise(i,j);++pairs;
        }
    if constexpr(flight::PublishedChapterStage<9)exercise(-1,0);
    std::printf("%s pairs=%d checks=%d failed=%d\n",failed?"FAIL":"PASS",pairs,checks,failed);
    return failed?1:0;
}
