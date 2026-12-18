// Deterministic isolated combat tests. No Unreal, real profiles or network accounts.
#include "Flight.cpp"
#include <cassert>
#include <iostream>
using namespace flight;
static Run r,v;
static Team t;
static void setup(int hero,int card,int rank=1){
    start(r,{},409,hero);r.waveTime=1;r.stage=2;r.spawn=20;r.waiting=3;r.fire=20;
    if(card>=0)r.line.ranks[card]=uint8_t(rank);
    for(int i=0;i<2;++i){
        spawn(r,0,{float(i*3+1),0});
        auto& e=r.enemies[i];e.hp=e.maxHp=10000;e.r=.5f;
    }
}
static void advance(int ticks){while(ticks--)advanceArts(r);}
static int traces(){int n=0;for(auto& node:r.line.nodes)n+=node.life>0;return n;}
static void compare(int k,int a,int rank){
    const float n=float(r.art(a));
    assert(n>0&&n==Arts[k][a].amount[rank-1]);
    Input in{};in.hasTarget=true;in.target={1,0};in.skill=true;
    auto& e=r.enemies[0];
    const V origin{};
    switch(4*k+a){
    case 0:riposte(r);riposte(r);assert(r.dealt==2*n);break;
    case 1:case 17:case 27:r.dashDir={1,0};dashArts(r);assert(traces()==3);advance(38);assert(!traces()&&r.dealt>=n);break;
    case 2:beginPower(r,in);assert(e.mark>0&&r.shield==n*2);break;
    case 3:case 12:case 14:
        if(k==0){
            shiftArts(r,in);assert(!r.dealt&&!r.line.ember);
            parryArts(r);swing(r,{1,0},{2,1},false);assert(!r.line.ember&&e.mark>0);
        }else if(a==0)beginPower(r,in);else dashArts(r);
        assert(r.dealt>0);break;
    case 4:swing(r,{1,0},{2,1},false);assert(r.line.guard>0&&r.enemies[1].hp<10000);break;
    case 5:r.shield=17;beginPower(r,in);assert(r.shield==5&&r.line.ember==12);break;
    case 6:dashArts(r);assert(e.mark>0&&e.vel.x<0);break;
    case 7:shiftArts(r,in);advance(50);assert(r.dealt==2*n);break;
    case 8:{
        e.p={8,0};shoot(r,e.p,{0,0},100,2);
        r.shots[0].crit=false;r.shots[0].dmg=100;projectiles(r,Dt);
        assert(std::abs(r.dealt-(100+n))<.01f);break;
    }
    case 9:beginPower(r,in);assert(r.enemies[1].vel.x<0);break;
    case 10:dashArts(r);advance(38);assert(e.chill>0&&r.dealt>=n);break;
    case 11:e.mark=2;e.hp=0;defeat(r);assert(r.nShots==int(n));break;
    case 13:beginPower(r,in);assert(traces()==1);advance(50);assert(r.dealt==n*2);break;
    case 15:lightning(r,r.p,1,1);assert(e.chill>=n&&e.mark>0&&r.resonance.fusion==2);break;
    case 16:heal(r,10);assert(std::abs(r.shield-.1f*n)<.01f);break;
    case 18:shiftArts(r,in);assert(e.mark==4&&e.burn==4);break;
    case 19:beginPower(r,in);r.p={12,0};e.p=r.p;advancePower(r);assert(r.dealt>=n);break;
    case 20:r.hp=12;swing(r,{1,0},{2,1},false);assert(r.shield==n);break;
    case 21:for(int j=0;j<5;++j)swing(r,{1,0},{2,1},false);assert(r.line.streak==3);advance(122);assert(r.line.streak==0);break;
    case 22:r.hp=10;shiftArts(r,in);assert(r.hp==10+n);break;
    case 23:r.hp=5;dashArts(r);assert(r.dealt==4*n);break;
    case 24:beginPower(r,in);advance(62);assert(r.dealt>=n&&e.chill);break;
    case 25:shiftArts(r,in);assert(r.dealt==2*n&&e.chill);break;
    case 26:e.chill=1;shiftArts(r,in);assert(r.shield==n);break;
    case 28:swing(r,{1,0},{2,1},false);assert(r.enemies[1].hp==10000-n);break;
    case 29:e.hp=0;defeat(r);assert(r.nEnemies==1&&r.enemies[0].mark==n);break;
    case 30:r.hp=10;e.mark=2;shiftArts(r,in);assert(r.hp==10+n);break;
    case 31:dashArts(r);advance(38);assert(e.mark&&r.dealt>=n);break;
    case 32:traceAt(r,origin,8);advance(1);assert(r.shield==n&&!traces());break;
    case 33:traceAt(r,origin,8);shiftArts(r,in);assert(!traces()&&r.dealt==2*n);break;
    case 34:beginPower(r,in);assert(r.shield==n*3&&e.mark);break;
    case 35:shiftArts(r,in);assert(r.nShots==int(n));break;
    default:assert(false);
    }
}
int main(){
    for(int k=0;k<9;++k)for(int a=0;a<4;++a)for(int rank=1;rank<=3;++rank){
        setup(k,a,rank);
        compare(k,a,rank);
        if(rank==3)for(int j=0;j<30;++j){
            r.premium=(j%2)!=0;dealCards(r);
            for(int c:r.choice)assert(c!=NPerks+a);
        }
    }
    std::cout<<"PASS 36 class cards at 3 ranks, triggers, retirement from both pools\n";
    setup(6,0);r.line.ranks[3]=1;traceAt(r,{0,0},1);traceAt(r,{0,0},.6f,true);
    advance(38);
    // Hail marks its one chilled victim. Star Prison deals 26 to both,
    // with a 50% bonus on the marked one. The prism follows during lockout.
    assert(r.resonance.fusion==2&&r.dealt==34+39+26);
    advance(24);assert(r.dealt==34+39+26+57);
    setup(8,0);r.line.ranks[1]=1;
    traceAt(r,{2,0},8);traceAt(r,r.p,8);advance(2);
    assert(traces()==1&&r.shield==4);shiftArts(r,{});assert(!traces()&&r.dealt==136);
    traceAt(r,{2,0},8);advance(482);assert(!traces()&&r.dealt==136);
    std::cout<<"PASS overlapping crystal types, bone pickup versus detonation and expiry\n";
    for(int charm:{0,6,7,8}){
        setup(8,-1);r.charm=charm;beginPower(r,{});
        assert(legion(r).size==(charm==6?2:3));
        for(auto& pet:r.skill.minions)if(pet.life)pet.p={1,0};
        technique(r,{});
        if(charm==6)assert(r.enemies[1].hp<10000);
        else assert(r.enemies[1].hp==10000);
        if(charm==7){
            for(auto& pet:r.skill.minions)if(pet.life)pet.life=Dt;
            technique(r,{});technique(r,{});assert(r.nShots==6);
        }
        Input i{};i.skill=true;technique(r,i);
        assert((r.enemies[0].burn>0)==(charm==8));
        for(int k=0;k<8;++k){
            setup(k,-1);r.charm=charm;
            castArts(r,r.p,{1,0});shiftArts(r,i);
            if(charm==6)assert(r.dealt==192);
            if(charm==7)assert(r.nShots==6);
            if(charm==8)assert(r.enemies[0].burn==5);
        }
    }
    setup(0,-1);
    for(int w=1;w<=25;++w){
        r.wave=w;r.rest=1;
        assert(legacyTrophies(r)==(w<10?0:w<15?32:w<20?96:224));
    }
    r.route.active=1;r.route.completed=10;r.route.tier=1;assert(legacyTrophies(r)==96);
    std::cout<<"PASS 3 late trophies, all 9 heroes, no trophy control, Survival and Campaign gates\n";
    int heroes[]={8,8,8,8};t.begin(102,heroes);t.connected=15;t.count=4;
    for(int i=0;i<4;++i){
        auto& h=t.heroes[i];h.line.ranks[i]=2;
        traceAt(h,{float(i+1),0},7);
        if(!i)personal(t.world,h);
    }
    for(int i=0;i<4;++i){
        t.select(i);t.view(i,v);
        for(int j=0;j<4;++j)assert(v.stack(60+j)==2*int(i==j));
        assert(v.line.nodes[0].p.x==i+1&&valid(v));
    }
    v.line.ranks[0]=4;assert(!valid(v));v.line.ranks[0]=0;v.line.cursor=4;assert(!valid(v));
    std::cout<<"PASS independent ranks and ground state, 4 same-class players, invalid rank and cursor rejected\n";
}
