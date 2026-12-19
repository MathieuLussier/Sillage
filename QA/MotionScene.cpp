#include "Flight.cpp"
#include "MotionScene.h"
#include "ContactResponse.h"
#include <cassert>
#include <iostream>

static void contacts(flight::Run& r){
    using namespace flight;
    namespace contact=sillage::contact;
    // A real arrow, aimed away from the only enemy, through its last step.
    start(r,{},603711,2);
    r.nEnemies=r.serial=1;
    auto& e=r.enemies[0];
    sillage::motion::Unit(e,10,1);
    e.p={r.p.x,r.p.y+3};
    r.fire=0;r.nFx=0;
    Input aim;aim.manual=true;aim.aim={1,0};
    fire(r,aim);
    assert(r.nShots&&r.nFx&&r.fx[0].kind==Fire);
    for(int i=0;i<100;++i){
        for(int j=0;j<r.nFx;++j)assert(!contact::impact(r.fx[j])&&r.fx[j].kind!=FrostBreak);
        r.nFx=0;
        projectiles(r,Dt);
    }
    assert(!r.nShots&&!r.nFx&&e.hp==e.maxHp);

    // A transverse frost arrow records two independent directions.
    r.perks[6]=1;
    shoot(r,{e.p.x-1,e.p.y},{48,0},25,1);
    projectiles(r,Dt);
    assert(r.nFx>=2&&contact::victim(r.fx[0])==1);
    const auto first=r.fx[0];
    assert(first.p.x==e.p.x&&first.p.y==e.p.y&&first.c.x==0&&first.c.y==1);
    const auto& fragment=r.fx[1];
    assert(fragment.kind==FrostBreak&&fragment.p.x==e.p.x&&fragment.p.y==e.p.y);
    assert(fragment.b.x==1&&fragment.b.y==0&&!contact::impact(fragment));
    r.perks[6]=0;
    auto zero=first;zero.value=0;
    auto tiny=first;tiny.kind=Supplement;
    auto missing=first;missing.b.y=0;
    auto invalid=first;invalid.b.y=1.5f;
    assert(!contact::impact(zero)&&!contact::impact(tiny)&&!contact::victim(missing)&&!contact::victim(invalid));
    auto pet=first;pet.family=MinionHit;pet.c={-1,0};
    auto crit=first;crit.kind=Critical;
    auto remote=crit;remote.owner=1;remote.b.x=1;remote.c={0,-1};
    contact::Response order;
    assert(order.start(pet,1,0)&&order.start(crit,1,0)&&!order.start(pet,1,0));
    assert(order.advance(e,Dt,false)>0&&!order.start(crit,1,0));
    assert(order.advance(e,5*Dt,false)>0&&order.start(crit,1,0));
    for(int seat:{0,1}){
        order={};
        assert(order.start(first,1,seat));
        assert(order.start(remote,1,seat)==(seat==1));
        assert(order.advance(e,Dt,false)>0&&order.axis.y==(seat?-1:1));
        assert(!order.start(pet,1,seat));
        assert(order.advance(e,Dt,false)>0&&order.age==2*Dt);
    }

    contact::Response body;
    body.start(missing,1);
    assert(!body.advance(e,Dt,false)&&!body.axis.y);
    body.start(crit,1);
    const float peak=body.advance(e,Dt,false);
    assert(peak>0&&body.axis.y==1);
    assert(body.advance(e,0,false)==peak);
    float last=peak;
    for(int j=1;j<=9;++j){
        const float weight=body.advance(e,Dt,false);
        assert(weight>=0&&weight<=last);
        last=weight;
    }
    assert(!body.axis.y&&body.advance(e,Dt,false)==0);
    body.start(crit,1);
    assert(body.advance(e,Dt,true)==peak*.25f);
    // A full effects queue can refuse or evict the visual mark. Even with
    // no mark, the local impact owns the body for the rest of its lifetime.
    contact::Response held;
    auto opposite=pet;opposite.owner=1;opposite.b.x=1;opposite.c={0,-1};
    assert(held.start(crit,1,0));
    assert(held.advance(e,Dt,false)>0);
    assert(!held.start(opposite,.38f,0));
    const float continued=held.advance(e,Dt,false);
    std::cout<<"Without mark: personal axis +1, after allied pet "<<held.axis.y<<", age "<<held.age<<std::endl;
    assert(continued>0&&held.axis.y==1&&held.age==2*Dt);
    for(int j=2;j<8;++j)assert(held.advance(e,Dt,false)>0);
    assert(!held.start(opposite,.38f,0)&&!held.advance(e,Dt,false));
    assert(!held.uid&&held.rank<0);
    assert(held.start(opposite,.38f,0));
    assert(held.advance(e,Dt,false)>0&&held.axis.y==-1);
    // The same body can age in place. A replacement, including one seen
    // before the next draw, is free to take a weaker first hit immediately.
    for(int change=0;change<3;++change){
        auto actor=e;
        contact::Response fresh;
        fresh.observe(actor);
        assert(fresh.start(crit,1,0));
        actor.age+=Dt;
        assert(!fresh.observe(actor)&&!fresh.start(opposite,.38f,0));
        if(change==0)actor.age=0;
        if(change==1)actor.breed=3;
        if(change==2)actor.type=2;
        assert(fresh.observe(actor)&&!fresh.uid&&fresh.rank<0);
        assert(fresh.start(opposite,.38f,0));
        assert(fresh.advance(actor,Dt,false)>0&&fresh.axis.y==-1&&fresh.age==Dt);
    }
    for(int id:{14,28,30,42}){
        sillage::motion::Unit(e,id,1);
        body.observe(e);
        assert(body.start(crit,1));
        const float weight=body.advance(e,Dt,false);
        assert(weight>0&&weight<peak);
        e.warn=.45f;
        assert(!body.advance(e,Dt,false));
        e.warn=0; // An interrupted warning must not replay a muted reaction.
        assert(!body.advance(e,Dt,false));
        e.rush=.2f;body={};
        body.start(crit,1);
        assert(!body.advance(e,Dt,false));
    }
    sillage::motion::Unit(e,41,1);
    e.warn=.6f;
    r.nFx=0;
    hit(r,e,12);
    assert(!e.warn&&e.mark>0&&r.nFx&&contact::victim(r.fx[0])==1);
    body.observe(e);
    body.start(r.fx[0],1);
    assert(body.advance(e,Dt,false)>0);
    sillage::motion::Unit(e,10,2);
    assert(!body.advance(e,Dt,false)&&!body.axis.y);

    // One melee arc, two overlapping silhouettes. Only the front target
    // lies inside the arc. Removing it swaps the other actor into its slot.
    start(r,{},603711,4);
    r.nEnemies=r.serial=2;r.nFx=0;
    sillage::motion::Unit(e,10,1);
    sillage::motion::Unit(r.enemies[1],10,2);
    e.p={r.p.x+2,r.p.y};
    r.enemies[1].p={r.p.x+2,r.p.y+.4f};
    swing(r,{1,0},{2.45f,.1f},true);
    assert(r.nFx==1&&contact::victim(r.fx[0])==1&&r.fx[0].c.x==1);
    body.observe(e);
    body.start(r.fx[0],1);
    assert(body.advance(e,Dt,false)>0);
    e=r.enemies[--r.nEnemies];
    assert(e.hp==e.maxHp&&!body.advance(e,Dt,false));
    e.uid=1;e.hp=0;
    body.observe(e);
    assert(body.start(r.fx[0],1));
    assert(!body.advance(e,Dt,false)&&!body.uid);
    std::cout<<"Arrow miss, recorded axis, contact priority, warning, interruption, melee, replacement and expiry OK"<<std::endl;
}
int main(){
    using namespace sillage::motion;
    static flight::Run r;
    contacts(r);
    for(int id=0;id<Count;++id){
        Scene shot;
        shot.Begin(r,id,false,0);
        if(id==Lamp){
            int available=0;
            for(int site:{0,1,3,5,6,7,8}){
                if(flight::dungeon(r.act,site))continue;
                const auto& island=flight::land(r.act).sites[site];
                for(int side:{-1,1}){
                    const float angle=side*(site%2?1.34f:1.73f);
                    V p{island.p.x+std::cos(angle)*(island.radius+1.28f),
                        island.p.y+std::sin(angle)*(island.radius+1.28f)};
                    if(!flight::onTrail(r.act,p,-.65f)&&!flight::onTrail(r.act,{p.x+1.5f,p.y},-.6f))++available;
                }
            }
            std::cout<<"Lanterns: "<<available<<" viable banks"<<std::endl;
            assert(available);
        }
        float travelled=0,settled=0;
        for(int k=0;k<Duration;++k){
            auto old=shot.at;
            auto section=shot.Tick(r,k);
            const auto delta=std::hypot(shot.at.x-old.x,shot.at.y-old.y);
            travelled+=delta;
            if(k>325)settled+=delta;
            if(section==Stop)assert(delta==0);
            if(id<9)assert(r.pilot==id);
            if(id==9)assert(r.skill.minions[0].life>0);
            if(id>=10&&id<=34)assert(r.enemies[0].type==id-10);
            if(id>=39&&id<=46)assert(int(r.enemies[0].breed)==id-38);
            if(id>=47&&id<=52)assert(int(r.enemies[0].breed)==9+(id-47)%2&&r.enemies[0].type==16+(id-47)/2);
            if(id==Echo)assert(r.pilot==0&&(r.skill.minions[0].life>0)==(k<203||k>=210));
            if(id>=Champion&&id<Bird)assert((r.act.beat[8]>>7)==r.enemies[0].uid);
            if(id==Entrance||id==Procession)assert((flight::guardianShot(r)>=0)==(k<180));
        }
        assert(settled==0);
        if(id==Obstacle){
            std::cout<<"Obstacle: "<<travelled<<" m, then stationary"<<std::endl;
            assert(travelled>2&&travelled<3);
        }else if(id!=Entrance&&id<Bird)assert(travelled>12);
    }
    for(int n:{1,43,flight::MaxEnemies}){
        Scene shot;
        shot.Begin(r,8,false,n);
        for(int k=0;k<Duration;++k)shot.Tick(r,k);
        assert(r.nEnemies==n&&r.enemies[n-1].uid==n&&r.enemies[n-1].action>0);
    }
    for(int id=0;id<9;++id){
        Scene shot;
        shot.Begin(r,id,true,0);
        int attacks=0,impacts=0;
        for(int k=0;k<Duration;++k){
            shot.Tick(r,k);
            for(int i=0;i<r.nFx;++i){
                const int kind=r.fx[i].kind;
                attacks+=kind==flight::Fire;
                impacts+=kind==flight::Impact||kind==flight::Critical;
            }
        }
        std::cout<<"Combat H"<<id<<": "<<attacks<<" attacks, "<<impacts<<" impacts, "<<r.casts<<" casts, "<<r.skill.uses<<" skills"<<std::endl;
        assert(attacks&&impacts&&r.casts&&r.skill.uses);
    }
    std::cout<<Count<<" model/transition fixtures, 3 crowd sizes and 9 live combat rehearsals OK"<<std::endl;
}
