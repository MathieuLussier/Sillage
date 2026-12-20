#pragma once
#include "Flight.h"

// Deterministic QA fixtures. These functions write only the scratch Run created
// for -SkyTest -MotionStudy, never a player profile or a network snapshot.
namespace sillage::motion {
using flight::V;
using flight::Run;
using flight::Enemy;
enum Section { Idle, Walk, RunFast, Turn, Stop, Strafe, Dodge, Attack, Wall, Live, Sections };
constexpr int Duration=360, Legion=9, BeastPage=35, Obstacle=59, Entrance=60, Echo=61,
    Reinforcement=62, OldElite=69, Champion=71, Bird=74, Pond=75, Glow=76,
    Lamp=77, Procession=78, Count=79;
static_assert(flight::NTypes==25&&flight::NPilots==9);
inline Section Phase(int k){
    return k<24?Idle:k<84?Walk:k<124?RunFast:k<155?Turn:k<195?Stop:k<233?Strafe:
        k<245?Dodge:k<266?Stop:k<335?Attack:Stop;
}
inline void Unit(Enemy& e,int model,int uid){
    e={};e.uid=uid;e.hp=e.maxHp=4000;e.age=6;
    e.type=model>=10&&model<=34?model-10:model==Entrance||model==Procession||model==BeastPage?20:0;
    if(model==38){e.type=6;e.phase=1;e.r=.47f;return;}
    if(model==36||model==37){e.phase=1;e.r=model==36?.52f:.92f;return;}
    if(model>=39&&model<=46){
        constexpr float radius[]={.68f,.72f,.52f,.9f,.57f,.56f,.65f,.50f};
        e.breed=model-38;e.r=radius[model-39];return;
    }
    if(model>=47&&model<=52){e.type=16+(model-47)/2;e.breed=9+(model-47)%2;}
    if(model>=53&&model<=58){
        e.elite=model-53;
        if(e.elite==1)e.type=4;
        if(e.elite==3)e.type=5;
    }
    if(model>=Reinforcement&&model<OldElite){
        constexpr int summoned[]={0,1,4,5,6,10,12};
        e.type=summoned[model-Reinforcement];
    }
    if(model>=OldElite&&model<Champion)e.elite=6+model-OldElite;
    if(model>=Champion&&model<Bird){
        const int slot=model-Champion;
        e.type=slot==0?14:slot==1?12:5;e.elite=slot==0?4:slot==1?1:3;
        e.r=.86f;e.ward=1;return;
    }
    e.r=e.type>=20?1.85f:e.type>=15?1.2f:e.type==4||e.type==6?.36f:
        e.type==5||e.type==7||e.type==11?.72f:.52f;
    if(e.elite>=0)e.r*=1.33f;
}
struct Scene {
    V centre{},at{},dir{0,1};
    int model=0,crowd=0;
    bool combat=false;
    void Begin(Run& r,int id,bool real,int population){
        model=id;combat=real;crowd=population;
        const bool arriving=id==Entrance||id==Procession;
        flight::start(r,{},603711,id<9?id:id==Echo?0:8);
        flight::beginAct(r);
        centre=flight::land(r.act).sites[arriving?4:1].p;
        r.act.patrol=100;
        r.act.started=arriving?16:2;
        r.act.done=arriving?0:2;
        r.p=centre;
        r.dir={0,1};
        at={centre.x,centre.y-2.65f};
        if(id==Obstacle){
            const auto& box=flight::land(r.act).solids[0];
            dir=box.axis;
            at={box.p.x-dir.x*(box.half.x+3),box.p.y-dir.y*(box.half.x+3)};
        }else if(combat){
            // Live step(), actual cooldowns, projectiles, damage and mixer.
            // The two durable initial targets survive the opening barrage.
            r.nEnemies=2;r.serial=2;
            for(int j=0;j<2;++j){
                auto& e=r.enemies[j];Unit(e,j?12:10,j+1);
                e.p={centre.x+j*1.6f,centre.y+3+2*j};e.dir={0,-1};
                e.clock=.7f+j*.4f;
            }
        }else if(crowd){
            r.nEnemies=r.serial=crowd;
            for(int j=0;j<crowd;++j){
                const int role=j==0?10:(j%17==0?39+j/17%8:j%11==0?12:10+(j%7));
                Unit(r.enemies[j],role,j+1);
            }
        }else if(id>=Bird&&id<Procession){
            at=centre;
        }else if(id>=10&&id!=Echo){
            r.nEnemies=r.serial=1;
            Unit(r.enemies[0],id,1);
            if(arriving){r.p.x-=7;at=centre;}
            if(id>=Champion&&id<Bird)r.act.beat[8]=1<<7;
        }
    }
    void Populate(Run& r,int k){
        for(int j=0;j<crowd;++j){
            auto& e=r.enemies[j];
            const float angle=2.39996f*j+.004f*k;
            const float radius=3.25f+.74f*std::sqrt(float(j));
            e.p={centre.x+radius*std::cos(angle),centre.y+radius*std::sin(angle)};
            e.dir={-std::cos(angle),-std::sin(angle)};e.age+=flight::Dt;
            const int part=(k+17*j)%99;
            e.clock=(99-part)*flight::Dt;
            e.warn=j%13==0&&part>=67?e.clock:0;
            if(!part)++e.action;
        }
    }
    Section Tick(Run& r,int k){
        r.nFx=0;
        if(combat){
            flight::Input in{};
            in.move=k<45?V{.44f,0}:k<109?V{-.46f,0}:k>=260&&k<322?V{.45f,0}:V{};
            in.cast=k==87;in.skill=k==190;in.dash=k==244;
            flight::step(r,in);at=r.p;return Live;
        }
        r.seconds=k/60;r.tick=k%60;
        if(crowd){Populate(r,k);return Live;}
        if(model==Obstacle){
            const V goal{at.x+.066f*dir.x,at.y+.066f*dir.y};
            at=flight::walkRoom(r,at,goal,.4f);
            r.dir=dir;r.p=at;return Wall;
        }
        if(model>=Bird&&model<Procession)return Idle;
        if(model==Entrance||model==Procession){auto& e=r.enemies[0];e.age=k*flight::Dt;e.dir={-1,0};e.p=at;return Idle;}
        const auto section=Phase(k);
        const float speed=section==Walk?2.25f:section==RunFast?5.3f:section==Turn?-4.3f:
            section==Strafe?-3.6f:section==Dodge&&k<239?42.f:section==Attack&&k<300?-1.8f:0.f;
        if(k==124)dir={0,-1};
        if(k==195)dir={-1,0};
        if(k==233)dir={0,1};
        at.y+=speed*flight::Dt;
        const bool fire=k==115||k==283||k==304;
        const float wait=(k<115?115-k:k<283?283-k:k<304?304-k:410-k)*flight::Dt;
        if(model<9){
            r.p=at;r.velocity={0,speed};r.dir=dir;r.fire=wait;
            r.dashTime=k>=233&&k<239?(239-k)*flight::Dt:0.f;
            r.dashDir={0,1};r.flash=k>=151&&k<157?(157-k)*flight::Dt:0;
            if(fire){
                auto& release=r.fx[r.nFx++];
                release={flight::Fire,r.p,r.dir,{},float(model)};
                release.attack=flight::weaponBeat(r);
                if(model==5)r.signature.strikes=1-r.signature.strikes;
                if(model==0)r.signature.strikes=(r.signature.strikes+1)%3;
            }
            if(k==181){++r.casts;r.fx[r.nFx++]={flight::PowerCast,r.p,{}, {float(model+1),0},2};}
            if(k==314)++r.skill.uses;
        }else if(model==Legion||model==Echo){
            r.p.x=centre.x-2.45f;
            auto& pet=r.skill.minions[0];
            pet={at,dir,12-k*flight::Dt,wait<.75f?wait:.75f};
            if(model==Echo){
                pet.life=k<203?(203-k)*flight::Dt:k<210?0.f:(409-k)*flight::Dt;
                if(k==210)pet.p.y+=2.f;
            }
        }else{
            auto& e=r.enemies[0];
            e.p=at;e.dir=dir;e.age+=flight::Dt;e.clock=wait;
            if(model>=Reinforcement&&model<OldElite)e.age=k*flight::Dt;
            if(model>=Champion&&model<Bird&&k==194){e.hp=1500;e.ward=0;}
            if(fire)++e.action;
            e.flash=k>=151&&k<157?(157-k)*flight::Dt:0;
            e.warn=k>=257&&k<283?(283-k)*flight::Dt:0;
            e.rush=k>=233&&k<239?(239-k)*flight::Dt:0;
        }
        return section;
    }
};
}
