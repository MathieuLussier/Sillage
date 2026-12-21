#include "Flight.cpp"
#include <cassert>
#include <cstdio>
using namespace flight;
static Run sim;
static Team party;

static Enemy& target(Run& r,V offset,int type=1){
    auto& e=r.enemies[r.nEnemies++];
    e={};e.hp=e.maxHp=10000;e.p=r.p+offset;e.uid=++r.serial;e.r=.4f;
    e.type=type;e.age=10;e.clock=2;e.elite=-1;
    return e;
}
static void setup(int id){
    start(sim,{},662,id);beginAct(sim);sim.nEnemies=0;sim.nShots=0;
}
static void blink(){
    for(int n=0;n<=3;++n)for(int initial:{0,58,60}){
        setup(3);auto& r=sim;r.shield=float(initial);r.fire=2;
        for(int i=0;i<n;++i)target(r,{.8f+3.f*i,0});
        Input in{};in.cast=in.hasTarget=true;in.target=r.p+V{8,0};
        pilot(r,in);
        assert(r.shield==lower(60,initial+lower(2,n)*3));
        const float shown=r.shield;
        while(r.power.ticks)advancePower(r);
        assert(shown==r.shield);
    }
    setup(3);sim.pending=9;target(sim,{1,0});beginPower(sim,{});advancePower(sim);
    assert(sim.shield==0);
    for(int seat=0;seat<4;++seat){
        const int ids[]={3,3,3,3};
        party.begin(662,ids);party.enterAct();party.count=4;party.connected=15;
        for(auto& h:party.heroes){h.shield=0;h.fire=1;h.p=party.world.p;}
        party.world.nEnemies=0;target(party.world,{1,0});target(party.world,{3,0});
        party.controls[seat].cast=true;
        party.tick(15);
        for(int i=0;i<4;++i)assert(party.heroes[i].shield==(i==seat?6:0));
    }
    puts("PASS Astral Step 0/1/2/3 targets, cap, oath, four owners");
}
static void reach(){
    for(int id=0;id<9;++id){
        setup(id);auto& r=sim;
        auto& e=target(r,{id==7?12.f:1.5f,0});
        fire(r,{});
        if(id==7){
            printf("Reaper at 12 m fired=%d shots=%d\n",r.fire>0,r.nShots);
            assert(!r.nShots&&r.fire<=0);
            e.p=r.p+V{8.5f,0};fire(r,{});
        }
        assert(r.fire>0);
        for(int j=0;j<60&&r.nShots;++j)projectiles(r,Dt);
        assert(e.hp<e.maxHp);
    }
    puts("PASS nine weapons, real hits and scythe at 12 m");
}
static void skeletons(){
    auto& r=sim;
    for(int rank=1;rank<=3;++rank){
        setup(8);r.artRank(6)=uint8_t(rank);
        auto& foe=target(r,{1,0});
        signatureDash(r);assert(len2(foe.vel)==0);
        auto& pet=r.skill.minions[0];pet.p=r.p+V{3,0};pet.life=5;
        auto& other=r.skill.minions[1];other.p=r.p+V{-3,0};other.life=5;
        auto& far=target(r,{-3,float(r.art(6))+.2f});
        auto& border=target(r,{3,float(r.art(6))});
        auto& guard=target(r,{1.1f,0},11);r.act.origins[3]=2;
        auto& boss=target(r,{2,0},20);
        signatureDash(r);
        assert(foe.vel.x>0&&foe.vel.y==0&&border.vel.y<0&&!len2(far.vel));
        assert(!len2(boss.vel)&&!len2(guard.vel));
        pet.life=0;signatureDash(r);assert(foe.vel.x<0);
    }
    setup(8);r.path=4;r.skill.cooldown=3;
    auto& mark=target(r,{1,0});auto& victim=target(r,{6,0});
    beginPower(r,{});assert(!r.skill.cooldown&&mark.vel.x>0&&victim.vel.x<0);
    for(int i=0;i<18;++i)foes(r,Dt);
    assert(len2(victim.p-r.skill.minions[0].p)<sq(legion(r).radius));
    Input shift{};shift.skill=true;technique(r,shift);
    assert(victim.hp<victim.maxHp&&r.skill.uses==1);
    setup(8);r.artRank(7)=1;r.fire=2;
    auto& pet=r.skill.minions[0];pet.life=6;pet.wait=2;pet.p=r.p+V{0,6};
    Input dodge{};dodge.dash=true;dodge.move={1,0};
    pilot(r,dodge);assert(r.shield==3&&pet.wait>0);
    for(int i=0;i<45&&r.dashTime>0;++i)pilot(r,{});
    assert(!r.dashTime&&pet.wait==0&&len2(pet.p-r.p)<sq(1.5f));
    puts("PASS three pull ranks, nearest live skeleton, wardens, Legion then Ossuary and Muster");
}
static void movement(){
    for(int type:{1,11,15,16,17,18,20}){
        setup(0);auto& r=sim;auto& e=target(r,{6,0},type);
        const V before=e.p;
        const auto expected=enemyDrift(e,{-1,0},36,{-1,0},true);
        const float oldRate=(1.f+lower(.9f,.18f*difficulty(r)))*(1+.14f*pressure(r)+.065f*r.rules.challenge);
        foes(r,Dt);
        assert(len2(expected)>0&&len2(e.p-before-expected*(Dt*oldRate*1.10f))<1.e-9f);
        assert(std::abs(e.clock-(2-Dt))<.0001f);
        e.rush=.5f;e.warn=0;e.dir={1,0};
        const auto startPos=e.p;foes(r,Dt);
        assert(std::abs(e.p.x-startPos.x-(type>=15?25.f:21.f)*1.10f*Dt)<.0001f);
    }
    puts("PASS +10% enemy stride and rush, unchanged attack clock");
}
static void exploration(){
    const int ids[]={3,8,7,2};
    for(auto origin:{Discovery::Tale,Discovery::Hunt,Discovery::Vault})
    for(int n:{2,3,4}){
        auto& t=party;const int mask=(1<<n)-1;
        t.begin(662,ids);t.enterAct();t.count=n;t.connected=mask;
        ChoiceClock clock;
        for(int i=0;i<n;++i){
            earnDiscovery(t.heroes[i].act,origin);
            t.dealPersonal(i);
            t.controls[i].cast=true;
        }
        assert(waitingSeats(t,mask)==mask&&clock.hold(t,mask,0));
        const int card=t.heroes[0].choice[0];
        const uint32_t token=handNumber(t.heroes[0].act);
        assert(clock.submit(t,0,token,0,true,1));
        assert(clock.hold(t,mask,2)&&clock.ready==1&&!t.heroes[0].stack(card));
        assert(clock.submit(t,0,token,0,false,3)&&!clock.ready);
        for(int i=1;i<n;++i){
            assert(!t.controls[i].cast);
            assert(clock.submit(t,i,handNumber(t.heroes[i].act),1,true,4));
        }
        assert(clock.hold(t,mask,5)&&waitingSeats(t,mask)==mask);
        assert(clock.submit(t,0,token,0,true,6)&&clock.hold(t,mask,7));
        assert(!clock.hold(t,mask,8)&&!clock.submit(t,0,token,0,true,9));
        assert(t.heroes[0].stack(card)==1&&!clock.ready&&!t.automatic);
        for(int i=0;i<n;++i)assert(!t.heroes[i].reward&&dealtDiscoveries(t.heroes[i].act)==discoveryBit(origin));
    }
    puts("PASS Tale, Hunt, Vault 2/3/4, reversible confirmations, one receipt per seat");
}
static void outbound(){
    for(int perk:{0,1,2,3})for(int oath:{0,2}){
        setup(7);
        auto& r=sim;r.perks[10]=uint8_t(perk);r.pending=oath;
        auto& e=target(r,{0,1});
        const auto weapon=attackProfile(r);
        const float end=autoReach(r,weapon)+e.r;
        const float limit=lower(end,19.f); // acquisition may be shorter than the physical reach
        r.p=land(r.act).sites[4].p-V{limit*.5f,0};
        e.p=r.p+V{limit+.04f,0};r.dir={0,1};fire(r,{});
        assert(!r.nShots&&r.fire<=0);
        if(limit<19)assert(r.dir.x>.99f);
        // Keep long-range tests in open ground.
        e.p=r.p+V{limit-.04f,0};fire(r,{});
        assert(r.nShots&&r.fire>0);
        for(int i=0;r.nShots&&i<120&&e.hp==e.maxHp;++i)projectiles(r,Dt);
        assert(e.hp<e.maxHp);
    }
    puts("PASS scythe outbound boundary with range cards and shortened lifetime");
}
int main(){blink();reach();skeletons();movement();exploration();outbound();}
