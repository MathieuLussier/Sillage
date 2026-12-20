// Exercise the actual releases, without the engine. The rendered pose
// and real mix still require the camera, PAK and motion tests.
#include "Flight.cpp"
#include <cassert>
#include <cstdio>
using namespace flight;

static Run r;
static Team party;
static void rhythm(int hero,int fast){
    start(r,{},103,hero);beginAct(r);
    auto& e=r.enemies[r.nEnemies++];
    e={};e.age=10;e.uid=++r.serial;e.r=.4f;e.p=r.p+V{1,0};e.hp=e.maxHp=100000;
    if(fast){
        r.hp=.2f*r.maxHp;r.frenzy=30;
        r.perks[52]=3;r.perks[0]=2;r.perks[1]=1;r.perks[55]=1;
        if(hero==5)r.artRank(4)=1;
    }
    for(int j=0;j<6;++j){
        r.fire=0;r.nShots=r.nFx=0;
        const float interval=attackInterval(r,r.signature.strikes);
        fire(r,{});assert(r.fire==interval);
        const int beat=hero==0&&j%3==2?SwordFinish:hero==1&&j?LoadedAxe:
            hero==5?(j%2?(fast?TwinAxe:ReturnAxe):OutwardAxe):PlainBeat;
        int countFires=0;
        for(int i=0;i<r.nFx;++i){
            const auto& f=r.fx[i];
            if(f.kind!=Fire)continue;
            assert(f.owner==0&&f.value==hero);
            assert(int(f.attack)==beat);
            assert(releasePitch(f.attack)>=.94f&&releasePitch(f.attack)<1.04f);
            ++countFires;
        }
        assert(countFires==1);
        const int next=weaponBeat(r);
        const auto contact=heroTiming(hero,beat,next,1,0,0,0);
        const int span=hero==5?32:20;
        const float frame=1+span*contact.attackPhase;
        assert(contact.attackWeight==1&&frame==(hero==5&&j%2?21:9));
        assert(contact.commandWeight>=.63f);
        assert(hero==2?contact.commandWeight==1:contact.commandWeight<=.7f);
        const auto idle=heroTiming(hero,beat,next,0,0,0,0);
        assert(idle.attackWeight==0&&idle.commandWeight==1);
        float lastPhase=0,post=0,lastManual=1;
        for(int step=1;step<100;++step){
            const float phase=step/100.f;
            const auto action=heroTiming(hero,beat,next,phase,0,0,0);
            const auto wind=heroTiming(hero,beat,next,0,phase,0,0);
            assert(action.attackPhase>=0&&action.attackPhase<=1);
            assert(wind.attackPhase>=0&&wind.attackPhase<=1);
            assert(action.commandWeight<=lastManual&&action.commandWeight>=contact.commandWeight-.001f);
            assert(action.attackWeight>=post&&action.attackWeight<=1.f);
            if(hero!=5)assert(wind.attackPhase>=lastPhase&&wind.attackPhase<=.4f);
            if(hero==2)assert(action.attackWeight<1&&action.commandWeight==1);
            lastPhase=wind.attackPhase;post=action.attackWeight;lastManual=action.commandWeight;
            if(hero==5){
                const float at=32*action.attackPhase;
                const float future=32*wind.attackPhase;
                assert(returningBeat(beat)?(at>20&&at<32):(at>8&&at<20));
                assert(returningBeat(next)?(future>8&&future<20):(future>20||future<8));
            }else if(hero==2&&phase>=.25f)assert(wind.attackWeight==1);
        }
        for(float hz:{30.f,60.f,144.f}){
            AttackMotion s;
            s.queued=beat;s.start(interval,5,hero==2);
            const float warning=interval<.325f?interval*.4f:.13f;
            assert(s.prepare==warning);
            float last=0;
            float swing=1,peak=0;
            for(int k=1;k*1.f/hz<interval;++k){
                swing=s.advance(swing,1/hz);
                const auto prepare=s.anticipation(interval-k/hz);
                assert(swing>=0&&swing<1&&prepare>=0&&prepare<1.0001f);
                if(prepare>.001f)assert(swing<.001f);
                if(hero==2){
                    const float draw=s.bowDraw(interval-k/hz);
                    assert(draw>=last&&draw<=1);
                    last=draw;
                    if(draw>.001f)assert(swing<.001f);
                    const auto pose=heroTiming(hero,beat,next,swing,draw,0,0);
                    assert(std::abs(pose.draw-draw)<.001f);
                    if(draw>=.25f)assert(pose.attackWeight==1);
                }
                peak=higher(peak,prepare);
            }
            if(s.prepare>1/hz+.0001f)assert(peak>0);
            if(hero==2){
                assert(last>=peak*.99f);
                assert(!s.bowDraw(0)&&!s.bowDraw(-Dt)&&!s.bowDraw(s.drawTime));
            }
            assert(s.beat==beat&&s.queued<0);
        }
    }
}
static void feastTiming(int path){
    start(r,{},603711,5);beginAct(r);r.path=path;
    auto& e=r.enemies[0];r.nEnemies=1;
    e={};e.uid=1;e.age=4;e.hp=e.maxHp=100000;e.p=r.p+V{1,0};
    beginPower(r,{});
    const int beats=path==1?8:6;
    int count=0;
    for(int k=0;k<120;++k){
        const float hp=e.hp;
        advancePower(r);
        const auto pose=heroTiming(5,PlainBeat,OutwardAxe,0,0,r.power.ticks,feastStrikes(r));
        assert((hp>e.hp)==(k%(120/beats)==0));
        if(hp>e.hp){
            assert(pose.carnage==(path==1)&&pose.feastWeight==1);
            const float frame=1+60*pose.feastPhase;
            assert(std::abs(frame-(1+count*60.f/beats))<.00001f);
            ++count;
        }
        if(k==119)assert(!pose.feastWeight);
        // A resumed or newly interpolated actor has no gesture history.
        if(k<119)assert(std::abs(pose.feastPhase-k/120.f)<.00001f);
    }
    assert(!r.power.ticks&&count==beats);
}
// Reconstruct the compound contribution independently of the renderer.
// One action alone keeps its curve. With multiple simultaneous actions
// the total motion stays the same up to the attack's reserved share.
static void upperBody(){
    int count=0;
    for(float budget:{1.f,.7f,.64f})
    for(int i=0;i<=10;++i)for(int j=0;j<=10;++j)
    for(int k=0;k<=10;++k)for(int m=0;m<=10;++m){
        const float a=i/10.f,b=j/10.f,c=k/10.f,d=m/10.f;
        const auto mix=upperCommands(a,b,c,d,budget);
        for(float w:{mix.cast,mix.skill,mix.hit,mix.dodge})assert(w>=0&&w<=1);
        const float dodge=mix.dodge,hit=mix.hit*(1-dodge);
        const float ability=mix.skill*(1-mix.hit)*(1-dodge);
        const float power=mix.cast*(1-mix.skill)*(1-mix.hit)*(1-dodge);
        const float total=power+ability+hit+dodge;
        const float expected=1-(1-a)*(1-b)*(1-c)*(1-d);
        assert(std::abs(total-(expected>budget?budget:expected))<.000003f);
        assert(power>=.09f*a&&ability>=.11f*b);
        assert(dodge>=.42f*d&&hit>=.42f*c*(1-d));
        if(!a)assert(power==0);
        if(!b)assert(ability==0);
        if(!c)assert(hit==0);
        if(!d)assert(dodge==0);
        ++count;
    }
    assert(count==43923);
    std::puts("PASS 43923 upper-body combinations, priority, overlap, untouched single gestures");
}
static void lostTarget(){
    for(int pilot=0;pilot<NPilots;++pilot)for(float hz:{30.f,60.f,144.f}){
        const bool bow=pilot==2;
        const float dt=1/hz;
        for(int phase=1;phase<=99;++phase){
            AttackMotion weapon;
            weapon.start(.4f,4.f,bow);
            const float time=(bow?weapon.drawTime:weapon.prepare)*(1-phase*.01f);
            const float initial=weapon.preview(time,0,dt,bow);
            assert(initial>0&&initial<=1);
            assert(initial==(bow?weapon.bowDraw(time):weapon.anticipation(time)));
            assert(weapon.preview(0,0,0,bow)==initial);
            auto previous=initial;
            int frames=0;
            while(previous>0){
                auto incoming=weapon;
                incoming.start(.38f,4.f,bow);
                assert(!incoming.preview(.38f,1,dt,bow));
                const auto hit=heroTiming(pilot,PlainBeat,PlainBeat,1,0,0,0);
                assert(hit.attackWeight==1&&std::abs(hit.attackPhase-(pilot==5?.25f:.4f))<.00001f);
                const float now=weapon.preview(0,0,dt,bow);
                assert(now>=0&&now<previous);
                // The steepest segment is [.70,.82] moving through
                // 1.5 of the eight keys leading to contact. At 4.8
                // cycles per second it traverses one key per 60 Hz tick.
                if(bow) assert((previous-now)*8<=60*dt+.00001f);
                else assert(previous-now<=8.5f*dt+.000001f);
                previous=now;
                ++frames;
                assert(frames<=1+hz*(bow?.209f:.118f));
            }
            assert(!weapon.preview(-dt,0,dt,bow));
            assert(!weapon.raised);
        }
    }
    std::puts("PASS missed target, reverse draw, freeze and immediate reacquisition at 30/60/144 Hz");
}
static void approach(){
    for(float hz:{30.f,60.f,144.f}){
        WeaponApproach hand;
        const float dt=1.f/hz;
        assert(hand.update(0,0,dt,true)==1);
        float first=hand.update(1,0,dt,false);
        assert(first>=.42f&&first<=.64f);
        // Same angle, opposite intent. A cancelled windup is no longer
        // primed even on a frozen rendering frame before the next shot.
        for(float high:{.12f,.635f,.8f,1.f}){
            WeaponApproach ready,returning;
            ready.update(0,high,dt,false);
            returning.update(0,high,dt,false,true);
            returning.update(0,high,0,false,true);
            assert(ready.update(1,0,dt,false)>first);
            assert(returning.update(1,0,dt,false)==first);
            assert(returning.update(1,0,0,false)==first);
        }
        assert(hand.update(1,0,0,false)==first);
        for(int step=1;step<=5;++step){
            const float next=hand.update(1-step*.06f,0,dt,false);
            assert(next>=first&&next<=1);
            if(step*dt>=.031f)assert(next==1);
            first=next;
        }
        float previous=0;
        for(int i=0;i<=20;++i){
            const float readiness=i*.05f;
            assert(hand.update(0,readiness,dt,false)==1);
            const float contact=hand.update(1,0,dt,false);
            assert(contact>=previous&&contact<=1);
            if(i>=15)assert(contact==1);
            previous=contact;
        }
        assert(hand.update(0,0,dt,false)==1);
        assert(hand.update(1,0,dt,true)==1);
        assert(hand.update(.92f,0,dt,false)==1);
        assert(hand.update(1,0,dt,false)==1);
        assert(hand.update(.2f,0,dt,false)==1);
        assert(hand.update(1,0,dt,false)<1);
    }
    std::puts("PASS immediate target, primed release, pause and camera reset at 30/60/144 Hz");
}
int main(){
    lostTarget();
    approach();
    upperBody();
    for(int path=0;path<=4;++path)feastTiming(path);
    for(int i=0;i<NPilots;++i)for(int fast:{0,1})rhythm(i,fast);
    for(int t=0;t<8;++t)for(int flags:{0,int(CoreShot),int(Secondary),Secondary|ColdShot,
                                      Secondary|HotShot,Secondary|Seeking}){
        Shot s{};s.source=-1;s.style=flags;s.crit=true;
        const auto f=flightTouch(s,t);
        if(flags&Secondary){
            assert(!f.spark&&f.fire==bool(flags&HotShot)&&f.frost==bool(flags&ColdShot));
        }else assert(f.fire==bool(t&1)&&f.frost==bool(t&2)&&f.spark==bool(t&4));
    }
    const int heroes[]={0,5,1,8};
    party.begin(454,heroes);party.enterAct();party.connected=15;party.count=4;
    group=&party;
    for(int seat=0;seat<4;++seat){
        party.current=seat;auto& v=party.world;
        v.pilot=heroes[seat];v.signature.strikes=seat?1:2;v.artRank(4)=0;
        const int expected[]={SwordFinish,ReturnAxe,LoadedAxe,PlainBeat};
        v.nFx=0;emit(v,Fire,v.p,float(v.pilot));
        assert(v.nFx==1&&int(v.fx[0].attack)==expected[seat]&&int(v.fx[0].owner)==seat);
        assert(party.attacks[seat]==1);
    }
    group=nullptr;
    std::puts("PASS 600 Feast ticks (32 strikes), 108 releases at two speeds, 30/60/144 Hz, 48 projectile traits and 4 seats");
}
