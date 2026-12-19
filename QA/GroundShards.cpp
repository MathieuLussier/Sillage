// No game profile or network. Drive the actual kill, collection, team and playback paths.
#include "Flight.cpp"
#include <cassert>
#include <cstdio>
#include <iostream>
using namespace flight;
#include "TimelineTest.inl"

static Run r,view;
static Team team,resume;
static int gains(const Run& run,int owner){
    int n=0;
    for(int i=0;i<run.nFx;++i)if(run.fx[i].kind==ShardGain){
        assert(int(run.fx[i].owner)==owner);++n;
    }
    return n;
}
static void fell(Run& world,V at){
    world.kills=12;world.nEnemies=1;
    auto& e=world.enemies[0];e={};e.type=1;e.uid=++world.serial;
    e.p=at;e.maxHp=30;e.hp=0;world.act.origins[0]=0;
    defeat(world);
}
static void solo(){
    start(r,{},603711,0);beginAct(r);
    const V origin=r.p;
    fell(r,origin+V{3.25f,0});
    assert(!r.coins&&r.shards.size==1&&r.xp>0&&!gains(r,0));
    const auto xp=r.xp;
    gatherShards(r);
    assert(!r.coins);
    r.p.x+=.1f;
    gatherShards(r);gatherShards(r);
    assert(!r.shards.size&&r.coins==1&&gains(r,0)==1&&r.xp==xp);
    r.shards.drop(origin,4);r.shards.drop(origin,6);
    assert(r.shards.size==1);
    r.dead=true;gatherShards(r);assert(r.coins==1);
    r.dead=false;gatherShards(r);assert(r.coins==11);
    r.p=Portcullis+V{-1.3f,4};
    r.shards.drop(Portcullis+V{1.3f,4},7);
    gatherShards(r);assert(r.coins==11&&r.shards.size==1);
    r.p=Portcullis+V{1.3f,5};
    gatherShards(r);assert(r.coins==18&&!r.shards.size);
    ShardPouch field;
    for(int i=0;i<ShardPouch::Capacity;++i)field.drop({float(i),0},1);
    field.drop({190,0},5);
    int total=0;
    for(auto pile:field.piles)total+=pile.amount;
    assert(total==ShardPouch::Capacity+5&&field.sound());
    field.piles[0].amount=-1;assert(!field.sound());
    field.size=ShardPouch::Capacity+1;assert(!field.sound());
}
static void moving(bool dash){
    start(r,{},603711,0);beginAct(r);
    const V from=r.p;
    view=r;
    r.shards.drop(from+V{2.5f,2.7f},3);
    int signals=0;
    for(int frame=0;frame<35;++frame){
        Input input{};input.move={1,0};input.dash=dash&&frame==0;
        step(r,input);step(view,input);
        assert(len2(r.p-view.p)==0&&r.xp==view.xp);
        signals+=gains(r,0);
        if(!frame)assert(r.coins==0);
    }
    assert(r.p.x>from.x+1&&r.coins==3&&!r.shards.size&&signals==1);
}
static void seats(int mask){
    const int classes[4]={0,1,7,8};
    team.begin(603711,classes);team.enterAct();team.connected=mask;
    team.count=bits(mask);
    auto& w=team.world;
    const auto here=w.p;
    for(int i=1;i<4;++i)team.heroes[i].p=here+V{0,5};
    group=&team;
    fell(w,here);team.select(0);gatherShards(w);group=nullptr;
    assert(w.coins==0);
    for(int i=0;i<4;++i){
        team.view(i,view);
        assert(view.coins==(i==0)&&gains(view,i)==(i==0));
        assert(view.shards.size==int(i!=0&&(mask&(1<<i))));
    }
    // The disconnected second seat cannot collect remotely but its pile survives.
    team.connected=mask&~2;team.heroes[1].p=here;
    group=&team;gatherShards(w);group=nullptr;
    team.view(1,view);assert(view.shards.size==1&&!view.coins);
    resume=team;
    resume.connected=mask;
    resume.world.nFx=0;
    for(int i=1;i<4;++i)resume.heroes[i].p=here;
    group=&resume;gatherShards(resume.world);gatherShards(resume.world);group=nullptr;
    for(int i=0;i<4;++i)if(mask&(1<<i)){
        resume.view(i,view);
        assert(view.coins==1&&!view.shards.size&&gains(view,i)==int(i!=0));
    }
}
static void guest(){
    using namespace playback_test;
    static Playback timeline;
    static State s;
    sail::Cabin c;c.seat=1;
    s.run.nFx=3;s.effectEnd=3;
    for(int i=0;i<3;++i){s.run.fx[i]={ShardGain};s.run.fx[i].owner=i;}
    timeline.push(s,10);
    timeline.render(s,c,view,1,{},0,true,10.1);
    assert(view.nFx==1&&gains(view,1)==1);
    timeline.render(s,c,view,1,{},0,false,10.2);
    assert(!view.nFx);
}
int main(){
    solo();moving(false);moving(true);seats(3);seats(15);guest();
    puts("PASS personal ground shards, reach, wall, walking, dodge, XP, stacks, 2/4 seats, reconnect, guest feedback");
}
