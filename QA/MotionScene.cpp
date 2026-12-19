#include "Flight.cpp"
#include "MotionScene.h"
#include <cassert>
#include <iostream>

int main(){
    using namespace sillage::motion;
    static flight::Run r;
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
