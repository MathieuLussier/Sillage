// Compile with QA/CombatCheck.ps1 -Suite Marches. Does not open a profile.
#include "Flight.cpp"
#include <cassert>
#include <cstdio>
using namespace flight;
static Team team,restored;
static Run view;
static void foundation(int seats){
    const int mask=(1<<seats)-1;
    const int pilots[]={5,8,6,0};
    team.begin(782,pilots);team.enterAct();
    team.tick(mask);
    team.world.xp=team.world.need;
    team.tick(mask);
    assert(!team.world.reward&&team.heroes[0].reward&&team.heroes[1].reward);
    const int saved=team.heroes[1].choice[0];
    assert(team.pick(0,2,1,false)&&team.pick(0,2,-1,false)&&team.pick(0,2,2,true));
    assert(!team.pick(0,2,0,true)&&!team.pick(0,2,3,true));
    team.controls[0].move={1,0};
    for(int i=0;i<48;++i)team.tick(mask);
    assert(team.heroes[0].p.x>land(team.world.act).sites[0].p.x+1.f);
    team.world.xp=team.world.need;
    team.tick(mask);
    assert(team.heroes[0].gift==Attunement&&team.heroes[1].choice[0]==saved);
    team.tick(mask&~2);
    assert(!team.pick(1,2,0,true));
    restored=team;
    restored.tick(mask);
    restored.view(1,view);
    assert(view.reward&&view.choice[0]==saved&&valid(view));
    assert(restored.pick(1,2,0,true)&&restored.heroes[1].gift==Attunement);
    assert(!restored.pick(1,2,0,true)&&restored.pick(1,3,2,true));
    assert(restored.heroes[1].resonance.passives[0]);
    for(int i=0;i<seats;++i){restored.view(i,view);assert(valid(view));}
    printf("phase1 %d players: move during draft, queue, stale/replay, drop and resume OK\n",seats);
}
static void rewardsAndChoices(){
    const int ids[]={5,8,4,3};
    team.begin(54321,ids); // seed with the quiet reliquary
    team.enterAct();
    assert(!drownedVault(team.world.act));
    team.world.p=team.heroes[0].p=land(team.world.act).sites[6].p;
    team.tick(15);
    assert(team.heroes[0].act.taken==64);
    for(int i=1;i<4;++i)assert(team.heroes[i].act.taken==0);
    Collection book;Profile p;int receipt=0;
    team.view(0,view);
    assert(!bankAct(view,book,p,receipt)&&!receipt&&!book.rack.last);
    team.world.xp=team.world.need;
    team.tick(15);
    const int held=team.heroes[3].choice[1];
    assert(team.pick(3,2,1,false));
    assert(team.pick(1,2,0,true));
    for(int n=0;n<46*60;++n){
        for(int i=0;i<4;++i){
            team.view(i,view);
            team.controls[i]=autopilot(view,i);
        }
        team.tick(15);
    }
    team.view(3,view);
    assert(view.seconds>=46&&view.reward&&view.choice[1]==held&&view.stack(held)==0);
    restored=team;
    restored.tick(7);
    restored.tick(15);
    restored.view(3,view);
    assert(view.choice[1]==held&&view.reward);
    if(view.dead){
        // The split route can now down the unupgraded hero during the 46 s wait.
        // Preserve the actual restriction, then let a living ally revive them.
        assert(!restored.pick(3,2,1,true));
        int helper=0;
        while(helper<3&&restored.heroes[helper].dead)++helper;
        assert(helper<3&&restored.rescues[3].time>2);
        auto& ally=restored.heroes[helper];
        ally.p=view.p;ally.dashTime=0;
        for(auto& c:restored.controls)c={};
        restored.controls[helper].revive=true;
        for(int n=0;n<121;++n)restored.rescue(15);
        restored.view(3,view);
        assert(!view.dead&&view.reward&&view.choice[1]==held);
        puts("PASS downed guest must be revived before confirming the preserved hand");
    }
    assert(restored.pick(3,2,1,true)&&!restored.pick(3,2,1,true));
    restored.view(0,view);
    assert(view.act.taken&64);
    assert(!bankAct(view,book,p,receipt)&&!receipt&&!p.coins);
    puts("phase3: personal pickup, pending gear and 46s unconfirmed hand survive drop and restore, duplicate refused");
}
static void personalLoot(int seats){
    const int pilots[]={5,5,5,5},mask=(1<<seats)-1;
    team.begin(54321,pilots);team.enterAct();
    auto& world=team.world;
    auto& owner=team.heroes[0];
    world.p=owner.p=land(world.act).sites[6].p;
    team.tick(mask);
    assert(owner.act.taken==64);
    team.view(0,view);
    assert(valid(view)&&!view.reward);
    const auto drop=view.loot.order(6,false);
    int slot=0;const auto piece=expeditionPiece(view,6,slot);
    const V cache=world.act.cache[6];
    assert(!team.moveLoot(1,drop)&&!team.moveLoot(-1,drop)&&!team.moveLoot(4,drop));
    assert(team.moveLoot(0,drop)&&!team.moveLoot(0,drop));
    assert(len2(cache-world.act.cache[6])==0);
    team.tick(mask);
    team.view(0,view);
    assert(valid(view)&&view.loot.dropped==64&&!view.loot.held(view.act)&&canRetrieve(view,view.act,6));
    const auto take=view.loot.order(6,true);
    for(int i=1;i<seats;++i){
        team.view(i,view);
        assert(!view.loot.dropped&&!len2(view.loot.ground[5])&&(view.act.loot&64));
        assert(!team.moveLoot(i,take));
    }
    // A drop survives restoration. Same site, separate copy for the second player.
    restored=team;
    restored.heroes[1].p=cache;
    restored.tick(mask);
    restored.view(1,view);
    assert((view.loot.held(view.act)&64)&&!view.loot.dropped&&!canRetrieve(view,view.act,6));
    restored.view(0,view);
    assert(valid(view)&&view.loot.dropped==64);
    const V old=view.p;
    view.p=old+V{8,0};
    assert(!moveLoot(view,view.act,take));
    view.p=old;
    view.act.started|=2;view.act.done|=2;view.act.taken|=2;
    assert(view.loot.held(view.act)==2);
    const auto shield=view.shield,hp=view.hp,xp=view.xp,haste=view.frenzy;
    const auto rng=view.rng;
    assert(moveLoot(view,view.act,take)&&!moveLoot(view,view.act,take)&&!moveLoot(view,view.act,drop));
    assert(view.loot.held(view.act)==66&&expeditionPiece(view,6,slot)==piece);
    assert(view.shield==shield&&view.hp==hp&&view.xp==xp&&view.frenzy==haste&&view.rng==rng);
    assert(moveLoot(view,view.act,view.loot.order(6,false)));
    Collection book;Profile profile;int receipt=0;
    assert(!bankAct(view,book,profile,receipt)&&!receipt);
    view.act.started=view.act.done=view.act.taken=510;view.route.ending=1;
    assert(!moveLoot(view,view.act,view.loot.order(6,true)));
    assert(bankAct(view,book,profile,receipt)&&receipt==(510&~64)&&!bankAct(view,book,profile,receipt));
    view.loot.dropped|=16;assert(!valid(view));
    printf("PASS %d seats: private drop, own copy, range, restore, no replay or bonus, held gear at victory only\n",seats);
}
int main(){
    personalLoot(2);personalLoot(4);
    rewardsAndChoices();
    for(int n=2;n<=4;++n)foundation(n);
    start(view,{},43,0);beginAct(view);
    assert(valid(view)&&!onTrail(view.act,{80,0}));
    Run gate{};beginAct(gate);
    for(int dy=-12;dy<=12;++dy){
        const auto start=Portcullis+V{-4,float(dy)},end=Portcullis+V{8,float(dy)};
        gate.act.done=0;
        assert(walkRoom(gate,start,end,.4f).x<Portcullis.x-1);
        gate.act.done=14;gate.act.next[3]=.1f;
        assert(walkRoom(gate,start,end,.4f).x<Portcullis.x-1);
        gate.act.next[3]=0;
        assert((walkRoom(gate,start,end,.4f).x>Portcullis.x)==(std::abs(dy)<=2));
        assert((walkRoom(gate,end,start,.4f).x<Portcullis.x)==(std::abs(dy)<=2));
    }
    assert(crossesWall(gate.act,Portcullis+V{-3,6},Portcullis+V{3,0},.4f));
    gate.act.terrain=0; // The old crossing remains playable on a restored alpha.5 save.
    assert(!onTrail(gate.act,{-5,-13})&&!onTrail(gate.act,{-20,-18})&&!onTrail(gate.act,{8,-29}));
    for(int i=1;i<4;++i)for(int j=0;j<=20;++j)
        assert(onTrail(gate.act,Backwater[i-1]+(Backwater[i]-Backwater[i-1])*(j*.05f),.4f));
    // Exercise actual player inputs as well as the geometry helper.
    for(int hero:{3,7})for(int flank:{-4,0,4})for(int open=0;open<2;++open){
        start(view,{},3012031168u,hero);beginAct(view);
        view.act.started=view.act.taken=view.act.done=open?14:2;
        view.p=Portcullis+V{-3.f,float(flank)};
        Input in;in.move={1,0};in.target=view.p+V{10,0};in.hasTarget=true;
        for(int tick=0;tick<60;++tick){
            in.cast=hero==3&&!tick;in.dash=hero==7&&!tick;
            step(view,in);
            if(!open||flank){
                assert(view.p.x<Portcullis.x-1&&!(view.act.started&16));
            }
        }
        assert((view.p.x>Portcullis.x)==(open&&!flank));
    }
    start(view,{},43,0);beginAct(view);
    view.p=SitesAct[4].p;step(view,{});
    assert(view.p.x<Portcullis.x-1&&view.act.live[4]==0);
    printf("OK 12 dash/blink approaches and recovery from an invalid position\n");
    printf("OK wall sweep, closed/lifting/open centre, return and hidden ford\n");
    for(auto road:land(view.act).spans){
        auto p=land(view.act).node[road.a],q=land(view.act).node[road.b];
        for(int j=0;j<=100;++j){
            V at=p+(q-p)*(.01f*j);
            assert(onTrail(view.act,at,.4f)&&len2(constrainRoom(view,at,.4f)-at)<.001f);
        }
    }
    for(int i=-196;i<=80;++i)for(int j=-134;j<=134;++j){
        V at=constrainRoom(view,{float(i),float(j)},.4f);
        assert(onTrail(view.act,at,.399f));
    }
    const int pilots[]={5,8,6,0};
    team.begin(1,pilots);team.enterAct();
    team.heroes[0].p=team.world.p=land(team.world.act).sites[1].p;
    team.heroes[1].p=land(team.world.act).sites[5].p;
    team.tick(3);
    assert((team.world.act.started&34)==34);
    assert(team.world.act.live[1]&&team.world.act.live[5]);
    team.begin(91321,pilots);team.enterAct();
    team.world.act.done=team.world.act.started=14;
    team.heroes[0].p=team.world.p=land(team.world.act).sites[4].p;
    team.heroes[1].p=land(team.world.act).sites[5].p;
    team.controls[1].move={0,1};
    for(int j=0;j<30;++j)team.tick(3);
    team.view(0,view);
    assert(guardianShot(view)>0&&view.act.live[4]&&view.act.live[5]);
    team.view(1,view);
    assert(guardianShot(view)<0&&view.p.y>land(team.world.act).sites[5].p.y+1);
    const float life=view.hp;
    hurt(view,20,16);
    assert(view.hp<life);
    printf("OK split party, local guardian shot, remote mini-boss mobile and vulnerable\n");
    printf("phase2: 34 mapped spans, 74513 projections, simultaneous separated encounters OK\n");
}
