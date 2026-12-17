// Exercise the production playback code without an Unreal renderer or a clock.
// The test double provides only the platform helpers and fields it reads.
namespace playback_test {
using uint32=uint32_t;
namespace FMath {
template<class T>T Min(T x,T y){return x<y?x:y;}
template<class T>T Max(T x,T y){return x>y?x:y;}
template<class T>T Clamp(T x,T a,T b){return Min(b,Max(a,x));}
template<class T>T Abs(T x){return std::abs(x);}
float Exp(float x){return std::exp(x);}
float Sqrt(float x){return std::sqrt(x);}
int RoundToInt(float x){return int(std::round(x));}
float Lerp(float a,float b,float f){return a+(b-a)*f;}
}
namespace FMemory {
void Memmove(void* dst,const void* src,size_t n){std::memmove(dst,src,n);}
}
struct Member {
    struct Pose{V p,dir,velocity;float hp=1,dash=0;int casts=0,ticks=0;Technique skill;} pose;
};
namespace sail {struct Cabin{int seat=1;Member party[4];};}
struct State {
    Run run;
    Member members[4];
    int online=3,playing=1;
    uint32 round=0,ack=0,effectEnd=0;
};
#include "Timeline.inl"

void check(){
    static Playback timeline;
    static State first,second;
    static Run out;
    sail::Cabin cabin;
    auto& a=first.run;
    a.nEnemies=a.nShots=2;
    a.enemies[0].uid=1;
    a.enemies[1].uid=2;
    a.enemies[1].p.x=3;
    a.shots[0].track=500;
    a.shots[1].track=501;
    a.shots[1].p.x=4;
    a.nFx=1;first.effectEnd=1;a.fx[0].kind=Impact;
    first.members[0].pose.ticks=12;
    second=first;
    auto& b=second.run;
    b.tick=6;
    // The first monster and shot have disappeared, the last moved to index 0.
    b.nEnemies=b.nShots=1;
    b.enemies[0]=a.enemies[1];b.enemies[0].p.x=3.5f;
    b.shots[0]=a.shots[1];b.shots[0].p.x=5;
    b.nFx=2;second.effectEnd=2;b.fx[1].kind=Kill;
    second.members[0].pose.p.x=.6f;
    second.members[0].pose.ticks=6;
    timeline.push(first,10);
    timeline.push(second,10.1);
    timeline.playAt=.05;
    auto show=[&](){timeline.render(second,cabin,out,1,{},0,false,10.11);};
    show();
    assert(out.enemies[0].p.x==0&&out.enemies[1].p.x==3.25f);
    assert(out.shots[0].p.x==0&&out.shots[1].p.x==4.5f);
    assert(cabin.party[0].pose.p.x==.3f&&cabin.party[0].pose.ticks==9);
    assert(out.nFx==1&&out.fx[0].kind==Impact);
    show();assert(out.nFx==0);
    timeline.playAt=.1;
    show();assert(out.nFx==1&&out.fx[0].kind==Kill&&out.nEnemies==1);
    b.reward=true;second.round=1;timeline.push(second,10.2);
    show();assert(out.reward&&out.nFx==0&&timeline.size==1);
    std::cout<<"timeline hero, monster and projectile IDs, single effects, draft reset"<<std::endl;
}
}
