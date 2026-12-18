// Regression checks for input, burst boundaries, damage ownership and visual events.
#include "Flight.cpp"
#include "ActMusic.h"
#include <cassert>
#include <cstdio>
using namespace flight;
static Team squad;
static Run r;
static Enemy& dummy(Run& w,float x,float radius=.5f){
    Enemy& e=w.enemies[w.nEnemies++];
    e={};e.uid=w.nEnemies;e.p={x,0};e.hp=e.maxHp=8000;e.r=radius;
    return e;
}
static int waves(const Run& w,int hero,float reach){
    int n=0;
    for(int j=0;j<w.nFx;++j){
        auto& f=w.fx[j];
        if(f.kind==PowerWave&&f.c.x==hero+1&&std::abs(f.value-reach)<.0001f)++n;
    }
    return n;
}
static void edge(int k,int spec,float body,bool report){
    start(r,{},236,k);r.spec=spec;
    // Characterise only the base footprint, independent of collateral
    // damage from a frost + mark reaction on the dwarf's first path.
    r.resonance.fusion=2;r.resonance.lock=1;
    const float radius=k==1?8.f:k==6||spec==2?10.f:7.f;
    auto& inner=dummy(r,radius-.1f,body);
    auto& rim=dummy(r,radius+body-.01f,body);
    auto& outer=dummy(r,radius+body+.01f,body);
    if(k==6)rim.chill=3;
    if(k==7)rim.mark=3;
    Input in{};in.skill=true;
    technique(r,in);
    if(report){
        if(k==6&&spec==0&&body==.5f)std::printf("Oracle r10, body .5: inner=%.0f overlap=%.0f outside=%.0f redundant_r2=%d\n",8000-inner.hp,8000-rim.hp,8000-outer.hp,waves(r,k,2));
        return;
    }
    assert(inner.hp==8000-(k==1?(spec==2?160:60):k==6?45:66));
    assert(rim.hp==8000-(k==1?(spec==2?160:60):k==6?(spec==2?290:135):(spec==2?480:297)));
    assert(outer.hp==8000&&waves(r,k,radius)==1&&!waves(r,k,2));
    if(k==6&&spec==1)assert(rim.chill==4&&outer.chill==0);
    const float total=r.dealt;
    technique(r,in);assert(r.skill.uses==1&&r.dealt==total);
}
static void cast(int k,int pathId,int rank){
    start(r,{},93,k);r.path=pathId;r.perks[25]=uint8_t(rank);
    const auto stats=powerStats(r);
    auto& foe=dummy(r,1);
    Input in{};in.hasTarget=in.cast=true;in.target={1,0};
    beginPower(r,in);
    int beats=0;
    for(int t=0;t<Powers[k].ticks;++t){
        if(k==8)technique(r,{});
        advancePower(r);
        for(int i=0;i<r.nFx;++i){
            const Fx& f=r.fx[i];
            if(f.kind!=PowerWave||k==8)continue;
            assert(f.c.x==k+1&&std::abs(f.value-stats.radius*(k==1&&beats==5?1.52f:1.f))<.001f);
            ++beats;
        }
        r.nFx=0;
    }
    assert(k==8||beats==stats.beats);
    assert(foe.hp<8000&&r.powerDamage>0&&r.casts==1);
    beginPower(r,in);assert(r.casts==1);
    if(k==6){
        assert(std::abs(8000-foe.hp-stats.damage*stats.beats)<.01f);
        assert(foe.chill>0);
    }
}
static void shift(int k,int spec){
    start(r,{},53,k);r.spec=spec;r.hp-=40;
    auto& foe=dummy(r,1);
    Input in{};in.skill=true;in.target={1,0};in.hasTarget=true;
    technique(r,in);
    assert(r.skill.uses==1&&r.skill.cooldown==techniqueDelay(r));
    if(k==0)assert(r.shield==(spec==1?32:18)&&r.skill.active==3);
    if(k==2)assert(r.nShots==(spec==1?5:spec==2?18:9));
    if(k==3)assert(foe.hp<8000);
    if(k==4)assert(r.hp==r.maxHp-40+(spec==1?32:20));
    if(k==5)assert(r.frenzy==4&&r.skill.active==4);
    if(k==8)assert(foe.hp==8000-(spec==2?160:80));
    technique(r,in);assert(r.skill.uses==1);
}
static void coop(int seats){
    int ids[]={0,0,0,0};ids[seats-1]=6;
    squad.begin(483,ids);squad.count=seats;squad.connected=(1<<seats)-1;
    auto& w=squad.world;w.waveTime=1;w.fire=20;
    for(auto& h:squad.heroes)h.fire=20;
    squad.heroes[seats-1].p={0,0};
    dummy(w,10.4f).chill=3;dummy(w,10.6f);
    squad.controls[seats-1].skill=true;
    squad.tick(squad.connected);
    assert(squad.scores[seats-1].damage==135&&squad.scores[0].damage==0);
    assert(squad.heroes[seats-1].skill.uses==1);
    assert(waves(w,6,10)==1&&!waves(w,6,2));
    squad.tick(squad.connected);assert(squad.scores[seats-1].damage==135);
}
int main(int argc,char** argv){
    bool report=argc>1&&argv[1][0]=='r';
    for(int k:{1,6,7})for(int s=0;s<3;++s)for(float body:{.5f,1.2f,1.85f})edge(k,s,body,report);
    if(report)return 0;
    for(int k=0;k<NPilots;++k){
        for(int j=0;j<4;++j)for(int n=0;n<4;++n)cast(k,j,n);
        for(int j=0;j<3;++j)shift(k,j);
    }
    for(int seats:{2,3,4})coop(seats);
    start(r,{},753,6);beginAct(r);
    r.xp=r.need;step(r,{});
    assert(r.act.offered==2&&r.reward);
    const int first=r.choice[0];
    Input pressed{};pressed.move={0,1};pressed.skill=true;
    const auto y=r.p.y;
    for(int j=3;j<=5;++j){r.xp=r.need;step(r,pressed);}
    assert(r.skill.uses==1&&r.p.y>y&&r.reward&&r.choice[0]==first&&r.level==5&&r.act.offered==2);
    assert(valid(r));
    for(int j=3;j<=5;++j){
        choose(r,0);step(r,{});
        assert(r.act.offered==j&&r.reward&&valid(r));
        assert(r.gift==(j==3?Attunement:j==5?Calling:Normal));
    }
    const int selectedSpec=r.choice[0]+1;
    choose(r,0);step(r,{});
    assert(r.spec==selectedSpec&&!r.reward&&valid(r));
    std::puts("PASS solo actions while choosing, deferred levels 2 through 5 resolved once in order");
    Act original=r.act;original.terrain=0;
    const auto next=marchWaypoint(original,Backwater[1],3);
    assert(next.y>Backwater[1].y&&next.x< -20);
    for(int site:{1,2,3,4}){
        r.act.done=14;r.act.next[3]=0;
        for(int i=0;i<SiteCount;++i){
            auto p=land(r.act).sites[i].p;
            for(int j=0;j<1100&&len2(p-land(r.act).sites[site].p)>sq(actRadius(site));++j){
                auto dir=normal(marchWaypoint(r.act,p,site)-p);
                p=walkRoom(r,p,p+dir*.45f,.4f);
            }
            assert(len2(p-land(r.act).sites[site].p)<=sq(actRadius(site)));
        }
    }
    std::puts("PASS wayfinding from all nine sites to all four main objectives");
    FActMusic left,right;
    start(r,{},3,2);beginAct(r);r.act.done=8;r.act.next[3]=0;
    for(int i=0;i<SiteCount;++i){
        r.p=land(r.act).sites[i].p;
        for(int f=0;f<30;++f)left.update(r,true,false,Dt);
        assert(left.site==i);
        r.p=land(r.act).sites[0].p;assert(right.update(r,true,false,Dt)==0);
    }
    r.p=land(r.act).sites[3].p;
    assert(left.update(r,true,false,Dt)==8);
    assert(left.update(r,false,true,Dt)==9);
    left.cursor[9]=192000;assert(left.update(r,false,true,Dt)==-1);
    assert(left.update(r,false,false,Dt)==-1);
    assert(left.update(r,false,true,Dt)==9&&left.cursor[9]==0);
    std::puts("PASS 9 locations, separate listeners, transition dwell, one-shot ending, replay");
    std::puts("PASS 144 casts, 27 Shift variants, 27 edge cases, Oracle guest ownership in 2/3/4 seats");
}
