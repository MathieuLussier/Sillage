#include "Flight.cpp"
#include <cassert>
#include <iostream>
using namespace flight;
static Run r;
static Team squad;
static Profile profile;
static void prepare(Run& w,int count,int spec){
    w.p={};w.skill={};w.waveTime=1;w.spec=spec;w.fire=20;w.hp=w.maxHp-50;
    for(int j=0;j<count;++j)w.skill.minions[j]={{6,.1f*j},{1,0},8,.6f};
}
static void targets(Run& w,int n){
    w.nEnemies=n;
    for(int j=0;j<n;++j){
        auto& e=w.enemies[j];e={};e.p={6,0};e.uid=j+1;e.hp=e.maxHp=5000;
        if(j==1)e.p={11,0};
        if(j==2)e.p={1,0};
    }
}
int main(){
    int checks=0;
    for(int seats:{1,2,4})for(int spec:{0,1,2})for(int count:{0,1,spec==1?5:3})for(int mode:{0,1,2}){
        const int id=seats-1;
        int ids[]={0,0,0,0};ids[id]=8;
        squad.begin(191,ids);squad.count=seats;squad.connected=(1<<seats)-1;
        Run& w=squad.world;w.waveTime=1;
        for(auto& h:squad.heroes)h.fire=20;
        w.fire=20;
        auto& h=id?squad.heroes[id]:w;
        prepare(h,count,spec);targets(w,3);
        if(mode==2)h.skill.cooldown=1;
        Input in;in.skill=mode!=0;
        auto tick=[&](){
            if(id){squad.controls[id]=in;squad.tick((1<<seats)-1);}
            else step(w,in);
        };
        tick();
        bool ok=mode==1;
        float dmg=count?(spec==1?75.f:spec==2?260.f:155.f)*count:0;
        int gain=spec==1?0:count*(spec==2?9:5);
        assert(h.skill.uses==unsigned(ok)&&h.hp==h.maxHp-50+(ok?gain:0));
        assert(w.enemies[0].hp==5000-(ok?dmg:0)&&w.enemies[1].hp==5000);
        assert(w.enemies[2].hp==5000-(!count&&ok?(spec==2?160:80):0));
        int live=0,pulses=0;
        for(auto& pet:h.skill.minions)live+=pet.life>0;
        assert(live==(ok&&spec!=1?0:count));
        for(int j=0;j<w.nFx;++j){
            auto& f=w.fx[j];
            if(f.kind==BoneBurst&&f.value==4){
                assert(f.p.x==(count?6:0)&&f.p.y==(count?.1f*pulses:0.f));
                assert(f.c.y==(count?dmg/count:(spec==2?160:80)));
                ++pulses;
            }
        }
        assert(pulses==(ok?(count?count:1):0));
        tick();assert(h.skill.uses==unsigned(ok)&&w.enemies[0].hp==5000-(ok?dmg:0));
        ++checks;
    }
    std::cout<<"PASS "<<checks<<" cases solo, 2, 4 seats, Shift held/repeated, cooldown, fallback, range, healing, damage\n";
    start(r,profile,12,8);prepare(r,3,2);targets(r,150);
    Input in;in.skill=true;step(r,in);
    int shown=0;
    for(int j=0;j<r.nFx;++j)if(r.fx[j].kind==BoneBurst&&r.fx[j].value==4)++shown;
    assert(shown==3&&r.enemies[0].hp==4220);
    std::cout<<"Crowd nFx="<<r.nFx<<" blasts="<<shown<<"/3 damage="<<5000-r.enemies[0].hp<<" expected=780\n";
    auto events=[](int kind){int n=0;for(int j=0;j<r.nFx;++j)n+=r.fx[j].kind==kind;return n;};
    for(int k=0;k<NPilots;++k){
        start(r,profile,77,k);
        assert(conductor(r)==(k==3));
        r.perks[30]=1;assert(conductor(r));r.perks[38]=1;
        assert((elements(r)&GivesBurn)&&bool(elements(r)&GivesMark)==(k==2||k==7));
        targets(r,4);
        for(int j=0;j<4;++j)r.enemies[j].p={float(j*3+2),0};
        // Conduction supplies Burn only. Even the Ranger and Veil
        // Reaper must apply Mark separately to trigger a Fusion.
        lightning(r,{0,0},3,42);
        int hop=0;
        for(int j=0;j<r.nFx;++j)if(r.fx[j].kind==Chain){
            auto& f=r.fx[j];
            assert(f.c.x==hop&&f.p.x==(hop?3*hop-1:0)&&f.b.x==3*hop+2);
            ++hop;
        }
        for(int j=0;j<4;++j){
            auto& e=r.enemies[j];assert(e.hp==(j<3?4958:5000));
            assert(e.burn==(j<3?4:0)&&!e.mark&&!e.chill);
        }
        assert(hop==3);
        start(r,profile,77,k);
        targets(r,1);r.enemies[0].p={2,0};
        Input cast{};cast.cast=true;cast.hasTarget=true;cast.target={2,0};
        beginPower(r,cast);
        for(int i=0;i<Powers[k].ticks;++i)advancePower(r);
        if(k==8)technique(r,{});
        assert(r.enemies[0].hp<5000&&events(PowerWave)>0&&events(PowerCast)==1);
        if(k==6)assert(events(PowerWave)==4&&r.enemies[0].chill>0);
    }
    for(int k:{0,4,8}){
        start(r,profile,44,k);r.fire=30;targets(r,2);r.perks[45]=1;
        r.enemies[0].p={auraRadius(r),0};r.enemies[1].p={auraRadius(r)+.6f,0};
        pilot(r,{});
        assert(events(EmberPulse)==1&&r.enemies[0].burn==3&&r.enemies[1].burn==0);
        assert(r.enemies[0].hp==5000-(k==4?55:27)&&r.enemies[1].hp==5000);
    }
    start(r,profile,33,2);targets(r,1);auto& burning=r.enemies[0];
    burning.warn=10;ignite(r,burning,4);ignite(r,burning,3);
    assert(burning.burn==4);burning.hp=100;
    for(int i=0;i<60;++i)foes(r,Dt);
    assert(std::abs(burning.hp-89.5f)<.01f);
    for(int hot=0;hot<2;++hot)for(int perk=0;perk<2;++perk){
        start(r,profile,77,2);targets(r,3);r.perks[35]=perk;
        r.enemies[2].p={6,1};
        r.enemies[0].hp=0;r.enemies[0].burn=float(hot);defeat(r);
        assert(events(Detonate)==hot*perk&&r.enemies[0].hp==5000-23*hot*perk&&r.enemies[1].hp==5000);
    }
    start(r,profile,11,8);prepare(r,1,0);targets(r,1);
    r.perks[26]=r.perks[31]=1;r.skill.minions[0].wait=0;
    technique(r,{});
    assert(r.hp==r.maxHp-48&&events(PetStrike)==1&&r.enemies[0].chill==4&&!r.enemies[0].mark&&!r.enemies[0].burn);
    for(int i=1;i<45;++i)technique(r,{});
    assert(events(PetStrike)==1);
    technique(r,{});
    assert(events(PetStrike)==2&&r.hp==r.maxHp-48);
    r.skill.minions[0].life=Dt;technique(r,{});
    assert(events(PetEnd)==1&&!events(BoneBurst));
    start(r,profile,56,8);
    float priorPressure=0;
    for(int w=1;w<=100;++w){
        r.wave=w;
        assert(pressure(r)>=priorPressure&&pressure(r)-priorPressure<.10f);
        if(w<=5)assert(!pressure(r));
        priorPressure=pressure(r);
        r.route.active=1;assert(!pressure(r));r.route.active=0;
    }
    std::cout<<"PASS consecutive strikes 45 ticks, no repeat heal, gradual Survival pressure, no Campaign pressure\n";
    for(int seats:{2,4}){
        int ids[]={8,8,8,8};
        int mask=(1<<seats)-1;
        squad.begin(718,ids);squad.count=seats;squad.connected=mask;
        for(int i=0;i<seats;++i){
            prepare(squad.heroes[i],3,2);
            squad.heroes[i].perks[45]=1;
            squad.controls[i].skill=true;
        }
        auto& w=squad.world;w=squad.heroes[0];targets(w,150);
        w.waiting=1;w.spawn=30;
        squad.tick(mask);
        int n=0;
        for(int j=0;j<w.nFx;++j)n+=w.fx[j].kind==BoneBurst;
        assert(n==3*seats&&w.enemies[0].hp==5000-780*seats&&w.enemies[1].hp==5000);
        squad.tick(mask);
        assert(w.enemies[0].hp==5000-780*seats);
        for(int i=0;i<seats;++i)assert(squad.heroes[i].skill.uses==1);
        std::cout<<"PASS "<<seats<<" simultaneous casters, "<<n<<" blasts, damage="<<5000-w.enemies[0].hp<<"\n";
    }
    std::cout<<"PASS 9 powers, ice hits, lightning path and status, aura edge, burn refresh and frequency, death blast conditions, minion perk and expiry\n";
}
