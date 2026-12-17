// Compile against either revision with QA/CombatCheck.ps1 -Suite Balance -Source ...
#include "Flight.cpp"
#include <iostream>
#include <iomanip>
using namespace flight;
static Team party;
static Run solo,view;
static int rankTrial=-1;
constexpr int paths[][10]={{0,13,8,2,3,11,7,55,5,4},{27,25,26,24,30,31,33,56,32,34},{0,27,13,26,30,8,7,56,31,3}};
static Input steer(Run& v,int seat,bool pause,int tick){
    Input in=autopilot(v,seat);
    if(pause&&tick%600>=360)return {};
    if(v.pilot==8){
        if(v.skill.minions[0].life>0&&v.skill.minions[0].life<6)in.skill=true;
    }else if(v.nEnemies&&v.skill.cooldown<=0&&v.vault.entrance<=0)in.skill=true;
    if(v.ritual.phase==1){
        auto point=seat?v.ritual.b:v.ritual.a;
        in.move=len2(point-v.p)>1?normal(point-v.p):V{};in.dash=false;
    }
    return in;
}
static void test(int seed,int k,int seats,int path,int stage,bool idle,bool fixed){
    int ids[]={k,k,k,k};
    Training train[4]{};
    for(auto& t:train)t={(1u<<NMeta)-1,45,4};
    if(seats==1)startTrained(solo,train[0],seed,k);else party.begin(seed,ids,train);
    auto& w=seats==1?solo:party.world;
    w.wave=stage;w.level=fixed?12:std::min(42,stage*2+1);
    w.need=999999;
    int n=fixed&&rankTrial>=0?rankTrial:fixed?8:std::min(10,stage+1);
    for(int i=0;i<seats;++i){
        auto& h=seats==1?solo:party.heroes[i];
        h.path=2;h.spec=2;
        for(int j=0;j<n;++j)h.perks[paths[path][j]]=1;
        if(!fixed&&stage>=10){
            h.armour=Aegis;h.weapon=Fang;
            for(int j:{20,21,22,43,44,45,46,47,50,52})h.perks[j]=1;
            h.maxHp+=35;h.hp=h.maxHp;
        }
    }
    if(seats>1){
        personal(w,party.heroes[0]);
        party.connected=3;party.count=2;
    }
    if(fixed){
        w.waveTime=1;w.stage=2;w.special=120;
        w.waiting=rankTrial>=0?1:18;
        group=seats==1?nullptr:&party;
        if(rankTrial>=0)spawn(w,16,{6,0});
        else for(int i=0;i<18;++i)spawn(w,(i%3)*2,angle(i*Tau/18)*float(4+i%5));
        group=nullptr;
    }
    int tick=0;bool died=false;
    float dealt0=0;
    for(;tick<5400&&!w.rest&&!died;++tick){
        if(w.reward){w.reward=false;w.gift=Normal;w.premium=false;w.heat=0;w.queued=0;}
        if(seats==1){step(w,steer(w,0,idle,tick));died=w.dead;}
        else{
            for(int i=0;i<seats;++i){
                party.view(i,view);party.controls[i]=steer(view,i,idle,tick);
            }
            party.tick(3);
            died=party.heroes[0].dead&&party.heroes[1].dead;
        }
        if(tick<180)dealt0=w.dealt;
    }
    std::cout<<seed<<','<<k<<','<<seats<<','<<path<<','<<stage<<','<<idle<<','<<fixed<<','<<n<<','<<tick/60.f<<','<<(w.rest>0)<<','<<died<<','<<w.kills<<','<<w.incoming/seats<<','<<w.blocked/seats<<','<<w.healing/seats<<','<<w.dealt/seats<<','<<w.powerDamage/seats<<','<<w.casts<<','<<dealt0/seats<<'\n';
}
int main(int argc,char** argv){
    bool breakdown=argc>1&&argv[1][0]=='r';
    std::cout<<"seed,hero,players,style,wave,idle,fixed,cards,seconds,clear,dead,kills,incoming,blocked,healed,damage,power,casts,burst\n";
    for(int seed:{321,562,713})for(int k:{2,5,6,8})for(int seats:{1,2})for(int style:{0,1,2}){
        if(breakdown){
            for(rankTrial=0;rankTrial<=10;++rankTrial)test(seed,k,seats,style,12,false,true);
            continue;
        }
        test(seed,k,seats,style,8,false,true);
        for(int stage:{4,10,18,30})for(bool idle:{false,true})test(seed,k,seats,style,stage,idle,false);
    }
}
