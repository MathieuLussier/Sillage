// Compare the same inputs on two builds with -Source and -ArgsTest report.
#include "Flight.cpp"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace flight;
static Team team;
static Run view;
static void choreography(){
#if __has_include("FenRulers.inl")
    start(view,{},81273,1);beginAct(view);
    const V centre=land(view.act).sites[4].p;
    view.act.done=view.act.started=14;
    view.p=centre;
    Enemy king{};
    king.p=centre+V{7,0};king.dir={-1,0};king.type=20;king.hp=king.maxHp=10000;
    // Third chapter returns along the exact previous row, in reverse order.
    king.action=1;funeralMarch(view,king);
    assert(view.nZones==5);
    for(int i=0;i<5;++i)assert(view.zones[i].kind==Mine&&view.zones[i].total>=1);
    view.nZones=0;king.phase=1;king.hp=2100;funeralMarch(view,king);
    assert(view.nZones==10);
    for(int i=0;i<5;++i){
        const Zone& second=view.zones[i*2+1];
        assert(len2(second.a-view.zones[i*2].a)<.001f);
        assert(second.total>view.zones[i*2].total);
        if(i)assert(second.total<view.zones[i*2-1].total);
    }
    // The crown's opening is a walkable, unmarked escape from its centre.
    view.nZones=0;king.action=4;funeralMarch(view,king);
    const V gap=king.p+king.dir*6.8f;
    assert(view.nZones==7&&onTrail(view.act,gap,.4f));
    for(int j=0;j<view.nZones;++j){
        const auto& z=view.zones[j];
        assert(len2(gap-z.a)>sq(dangerRadius(z)));
    }
    assert(view.zones[0].time>dangerRadius(view.zones[0])/5.6f+.35f);
    // Standing in a wound costs life. 0.30 s perception and the slowest
    // walk still suffice to leave it without a dash.
    for(int move=0;move<2;++move){
        view.p=centre;view.nZones=0;view.hp=view.maxHp;view.invuln=0;
        king.action=3;king.phase=0;king.hp=10000;funeralMarch(view,king);
        assert(view.nZones==1&&view.zones[0].kind==Drain);
        for(int i=0;i<90;++i){
            if(move&&i>=18)view.p=walkRoom(view,view.p,view.p+V{0,5.6f*Dt},.4f);
            areas(view,Dt);
        }
        assert((view.hp==view.maxHp)==bool(move));
    }
    // A Banshee opens on a real vortex and a delayed epicentre, never on
    // a zero-budget spawn. A sorceress begins a readable three-step curse.
    view.nZones=0;king.type=17;king.action=1;fenRuler(view,king);
    assert(view.nZones==2&&view.zones[0].kind==Vortex&&view.zones[1].kind==Blast);
    assert(view.zones[1].time>dangerRadius(view.zones[1])/(7.f-3.25f)+.35f);
    view.nZones=0;king.type=11;wardenHex(view,king);
    assert(view.nZones==3&&view.zones[0].time<view.zones[1].time&&view.zones[1].time<view.zones[2].time);
    // An abandoned site must not target an adventurer on a different bank.
    start(view,{},81273,1);beginAct(view);
    assert(enlist(view,5,16,land(view.act).sites[5].p));
    for(int t=0;t<600;++t)foes(view,Dt);
    assert(view.nZones==0&&view.nShots==0&&!view.enemies[0].action);
    // Both splitters count against the original encounter. No early chest.
    start(view,{},81273,1);beginAct(view);
    view.p=land(view.act).sites[2].p;
    view.act.started=6;view.act.done=2;view.act.progress[2]=1;
    assert(enlist(view,2,3,view.p));
    view.enemies[0].hp=0;defeat(view);
    assert(view.act.live[2]==2&&view.nEnemies==2&&!(view.act.done&4));
    view.enemies[0].hp=view.enemies[1].hp=0;defeat(view);
    assert(!view.act.live[2]&&!view.nEnemies&&(view.act.done&4));
    puts("PASS three crown patterns, safe gap, walk vs idle, Banshee, witch, disengage and splitters");
#endif
}
static int crossing(int pilot,bool manual,int sign){
    start(view,{},11213,pilot);beginAct(view);
    view.p=land(view.act).sites[1].p;
    view.waiting=1;
    spawn(view,9,view.p+V{7.75f,0});
    auto& target=view.enemies[0];
    target.uid=sign>0?1:2;
    target.clock=9;
    Input in;in.manual=manual;in.aim={1,0};
    fire(view,in);
    for(int j=0;j<40;++j){
        foes(view,Dt);projectiles(view,Dt);
        if(target.hp<target.maxHp)return 1;
    }
    return 0;
}
static void contracts(){
    const int ids[]={5,8,6,4};
    for(int n=1;n<=4;++n){
        team.begin(4252,ids);team.enterAct();
        for(auto& h:team.heroes)h.p=land(h.act).sites[1].p;
        team.world.p=land(team.world.act).sites[1].p;
        const int mask=(1<<n)-1;
        team.tick(mask);
        auto& w=team.world;
        constexpr int firstPack[]={0,5,8,10,13};
        assert(w.act.live[1]==firstPack[n]);
        auto& e=w.enemies[0];
        const float full=e.maxHp;
        e.hp=full*.45f;
        team.tick(1);
        assert(std::abs(e.hp/e.maxHp-.45f)<.0001f);
        team.tick(mask);
        assert(std::abs(e.hp/full-.45f)<.0001f&&std::abs(e.maxHp-full)<.001f);
    }
    for(int site:{5,8})for(int n=2;n<=4;++n){
        team.begin(54321,ids);team.enterAct();
        const auto& map=land(team.world.act);
        for(auto& h:team.heroes){h.p=map.sites[site].p;h.fire=5;}
        team.world.p=team.heroes[0].p;team.world.fire=5;
        const int mask=(1<<n)-1;
        team.tick(mask);
        auto& mini=team.world.enemies[0];
        const float scaled=mini.maxHp;
        assert(scaled>1920&&guardianShot(team.world)<0);
        mini.hp=scaled*.73f;
        team.tick(1);
        const float single=mini.maxHp;
        assert(single<scaled&&single>=1920&&std::abs(mini.hp/single-.73f)<.001f);
        for(int i=1;i<n;++i)team.heroes[i].p=map.sites[1].p;
        team.tick(mask);
        assert(std::abs(mini.maxHp-single)<.01f&&std::abs(mini.hp/single-.73f)<.001f);
        for(int i=1;i<n;++i)team.heroes[i].p=map.sites[site].p;
        team.tick(mask);
        assert(std::abs(mini.maxHp-scaled)<.01f&&std::abs(mini.hp/scaled-.73f)<.001f);
    }
    puts("OK both mini-bosses scale at 2/3/4 and restore HP capacity across reconnect");
    start(view,{},54321,0);beginAct(view);
    view.p=land(view.act).sites[6].p;
    step(view,{});
    assert((view.act.taken&64)&&view.shield>0);
    view.shield=0;
    step(view,{});
    assert(view.shield==0);
    start(view,{},54321,0);beginAct(view);
    view.act.done=view.act.started=view.act.taken=14;
    view.p=land(view.act).sites[4].p;
    step(view,{});
    assert(view.act.live[4]==1&&guardianShot(view)>=0&&view.nZones==0);
    const float full=view.enemies[0].hp;
    for(int j=0;j<160;++j){
        hit(view,view.enemies[0],999);hurt(view,999,20);
        step(view,{});
        assert(view.nZones==0&&view.hp==view.maxHp&&view.enemies[0].hp==full);
    }
    for(int j=0;j<40;++j)step(view,{});
    assert(guardianShot(view)<0&&view.nZones>=3);
    for(int id:{5,8}){
        for(int wave:{1,4}){
            start(view,{},3012031168u,7);beginAct(view);
            view.p=land(view.act).sites[id].p;view.wave=wave;
            step(view,{});
            assert(guardianShot(view)<0&&view.act.live[id]==1&&view.enemies[0].maxHp>=1480);
            const float hp=view.enemies[0].maxHp;
            int frames=0;
            for(;frames<2400&&view.act.live[id]&&!view.dead;++frames){
                Input in=autopilot(view);in.move=normal(side(view.p-land(view.act).sites[id].p)+V{.1f,.05f});
                if(len2(view.p-land(view.act).sites[id].p)>25)in.move=normal(land(view.act).sites[id].p-view.p);
                step(view,in);
            }
            printf("mini site=%d wave=%d hp=%.0f duration=%.2f heroAlive=%d defeated=%d\n",id,wave,hp,frames*Dt,!view.dead,!view.act.live[id]);
            assert(frames>120);
        }
    }
    printf("OK opening density 5/8/10/13, reconnect HP, single pickup, guardian opening\n");
}
static bool journey(int n,int id,int seed){
    int heroes[]={id,8,6,4};
    team.begin(seed,heroes);team.enterAct();
    int mask=(1<<n)-1;
    auto& r=team.world;
    int roadFrames=0,quietFrames=0,firstOffer=0,lastOffer=0;
    int active=0,empty=0,total=0,peak=0,guardian=0,begin=0;
    for(int frame=0;frame<60*610&&!r.route.ending;++frame){
        bool up=false;
        for(int i=0;i<n;++i){
            team.view(i,view);
            if(!view.dead)up=true;
            if(view.reward&&!view.dead)assert(team.pick(i,handNumber(view.act),0,true));
            team.controls[i]=autopilot(view,i);
        }
        if(!up)break;
        const int oldLevel=r.level;
        team.tick(mask);
        if(r.level>oldLevel){
            if(!firstOffer)firstOffer=frame+1;
            lastOffer=frame+1;
        }
        if(frame%120==0){team.view(0,view);assert(valid(view));}
        if((r.act.started&~r.act.done)&14){
            ++active;int alive=r.act.live[1]+r.act.live[2]+r.act.live[3];
            total+=alive;if(!alive)++empty;
            if(peak<alive)peak=alive;
        }
        if(!(r.act.started&16)&&!((r.act.started&~r.act.done)&14)){
            ++roadFrames;
            bool nearby=false;
            for(int j=0;j<r.nEnemies;++j)for(int i=0;i<n;++i)
                if(!team.heroes[i].dead&&len2(team.heroes[i].p-r.enemies[j].p)<sq(15.f))nearby=true;
            if(!nearby)++quietFrames;
        }
        if(r.act.started&16){if(!guardian)begin=frame;++guardian;}
    }
    printf("team=%d pilot=%d seed=%d win=%d kills=%d level=%d seconds=%d active=%d empty=%.1f%% density=%.2f peak=%d boss=%.2f arrival=%d\n",
        n,id,seed,int(r.act.won()),r.kills,r.level,r.seconds,active/60,100.*empty/(active+1),double(total)/(active+1),peak,guardian/60.,begin/60);
    printf("xp players=%d pilot=%d first=%.2f meanGap=%.2f\n",n,id,firstOffer/60.,
        r.level>2?(lastOffer-firstOffer)/60./(r.level-2):0.);
    printf("road team=%d pilot=%d time=%.2f quiet=%.2f events=%d\n",n,id,roadFrames/60.,quietFrames/60.,bits(r.act.beat[5]>>4));
    return r.act.won();
}
int main(int argc,char** argv){
    bool report=argc>1&&std::strcmp(argv[1],"report")==0;
    int predicted=0,manual=0;
    for(int sign:{-1,1})for(int pilot:{0,2,5,6}){
        predicted+=crossing(pilot,false,sign);
        manual+=crossing(pilot,true,sign);
    }
    printf("lateral hits %d/8, fixed manual aim %d/8\n",predicted,manual);
    if(!report){assert(predicted==8&&manual==4);contracts();choreography();}
    for(int n=1;n<=4;++n){
        journey(n,5,24918+n);
        journey(n,2,24918+n);
        journey(n,0,24918+n);
    }
}
