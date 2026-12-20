#include "Flight.cpp"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace flight;
static Run r,v;
static Team party,checkpoint;
static Profile book;
static int events(const Run& run,int k){
    int n=0;for(int i=0;i<run.nFx;++i)n+=run.fx[i].kind==k;return n;
}
// Reproduce four approaches to the real camp dummy. Plan 178 puts the
// same absolute coordinates in the marsh. A book preview uses plan 51.
static void trainingGround(){
    const V targetAt{-4,0};
    for(int hero=0;hero<NPilots;++hero){
        for(V point: {V{-2.15f,.32f},V{-3,2},V{-4.9f,1},V{-6,0}}){
            startTrained(r,{},671,hero);beginAct(r);
            startTrained(v,{},301,hero);beginAct(v);
            const V startAt=r.p,reference=v.p;
            assert(!onTrail(r.act,point,.4f)||!onTrail(r.act,targetAt,.4f));
            int swings=0;
            for(int frame=0;frame<120;++frame){
                Input input{};
                input.cast=frame==55;input.skill=frame==96;
                spar(r,point,targetAt,input);
                spar(v,reference,reference+(targetAt-point),input);
                swings+=events(r,Fire);
                assert(len2(r.p-startAt)<.000001f);
                assert(len2((r.enemies[0].p-startAt)-(targetAt-point))<.000001f);
                if(frame==50)assert(swings>0&&r.dealt>0&&v.dealt>0);
                if(hero==4)assert(!r.nShots&&!v.nShots);
            }
            assert(r.casts==1&&r.skill.uses==1&&!r.kills&&!r.coins&&!r.reward&&!r.xp);
            assert(v.casts==1&&v.skill.uses==1&&!v.kills&&!v.coins&&!v.reward&&!v.xp);
        }
    }
    std::puts("PASS Act I dummy, 9 heroes x 4 local positions, both scenes, no loot or XP");
}
static void paths(){
    for(int hero=0;hero<9;++hero){
        book.mastery[hero]=1200;
        for(int lane=0;lane<3;++lane)for(int ending:{6,9,15,18}){
            int last=ending+lane;
            assert(!train(book,hero,last)&&!train(book,hero,3+lane));
            for(int id:{lane,prerequisite(last),last}){
                assert(traitText(hero,id).name[0]&&traitText(hero,id).desc[0]);
                assert(train(book,hero,id)&&!train(book,hero,id));
            }
            assert(!train(book,hero,rival(last)));
            auto left=study(r,hero,last);
            auto right=study(v,hero,last);
            assert(left.damage>0&&left.damage==right.damage&&left.shield==right.shield);
            assert(r.talents==book.talents[hero]&&r.casts>0&&r.skill.uses>0);
            assert(points(book,hero)==1&&train(book,hero,(lane+1)%3));
            assert(!train(book,hero,(lane+2)%3)&&validTraining(training(book,hero)));
            assert(train(book,hero,RefundTraits)&&points(book,hero)==5);
        }
    }
    for(int i=0;i<(1<<TraitCount);++i){
        int n=traitSpent(i);bool ok=n<=MaxTraining;
        for(int j=3;j<TraitCount;++j)if(i&(1<<j)){
            if(!(i&(1<<prerequisite(j))))ok=false;
            if(i&(1<<rival(j)))ok=false;
        }
        assert(validTraining({0,uint32_t(i),MaxTraining})==ok);
    }
    std::puts("PASS all 2097152 masks, 9 heroes, 108 capstones, repeatable dummy, free refund, original actions");
}
static Enemy& target(Run& w){
    auto& e=w.enemies[w.nEnemies++];e={};
    e.uid=++w.serial;e.p=w.p+V{1,0};e.hp=e.maxHp=6000;e.age=2;e.r=.5f;
    return e;
}
static void pairs(){
    for(int k:{SteamBurst,StarPrison,SoulFire}){
        start(r,{},111,2);
        auto& e=target(r);
        auto& near=target(r);near.p.y+=3;
        auto& far=target(r);far.p.y+=3.51f;
        if(k!=StarPrison)ignite(r,e,3);
        if(k!=SoulFire)e.chill=2;
        if(k!=SteamBurst)e.mark=2;
        fuse(r,e);
        assert(events(r,k)==1&&r.resonance.lock==96&&near.hp<6000&&far.hp==6000);
        if(k==SteamBurst)assert(near.vel.y>0&&near.hp==5952);
        if(k==StarPrison)assert(near.chill==3&&near.hp==5974);
        if(k==SoulFire)assert(near.burn==3&&near.hp==5980&&r.shield==4);
        float total=r.dealt;
        fuse(r,e);assert(r.dealt==total&&events(r,k)==1&&pairing(e)==k);
        r.fire=20;
        for(int n=0;n<95;++n){pilot(r,{});if(e.reactionTime)--e.reactionTime;}
        fuse(r,e);assert(events(r,k)==1);
        pilot(r,{});fuse(r,e);assert(events(r,k)==2);
    }
    std::puts("PASS 3 pairs, radius + target body, primary effects retained, bounded retrigger");
}
static void cross(){
    int ids[]={4,6,3,8};
    for(int seats:{2,4}){
        Training kits[4]={{0,73,4},{0,292,4},{0,1042,4},{0,2084,4}};
        for(const auto& t:kits)assert(validTraining(t));
        party.begin(111,ids,kits);party.enterAct();
        party.count=seats;party.connected=(1<<seats)-1;
        group=&party;
        auto& w=party.world;
        auto& e=target(w);
        // A Paladin ignites with a hammer, a guest Oracle finishes with ice.
        swing(w,{1,0},{3,1},false);assert(e.burn>0);
        party.select(1);
        e.p=w.p+V{1,0};
        Input in{};in.hasTarget=true;in.target=e.p;
        beginPower(w,in);advancePower(w);
        assert(events(w,SteamBurst)==1&&e.burn>0&&e.chill>0);
        assert(party.attacker[0]==1&&party.igniter[0]==0&&party.scores[1].damage>0);
        party.select(0);
        float before=e.hp;
        fuse(w,e);
        assert(e.hp==before&&e.reactionTime==48&&events(w,SteamBurst)==1);
        group=nullptr;
        assert(party.heroes[1].resonance.lock&&!party.heroes[0].resonance.lock);
        checkpoint=party;
        checkpoint.view(1,v);
        assert(v.talents==int(kits[1].talents)&&v.resonance.fusion==1);
        checkpoint.select(1);
        float hp=checkpoint.world.enemies[0].hp;
        fuse(checkpoint.world,checkpoint.world.enemies[0]);
        assert(checkpoint.world.enemies[0].hp==hp);
    }
    std::puts("PASS 2/4 heroes, cross-seat fusion and attribution, reconnect preserves tree and lockout");
}
static void warning(){
    for(int kind:{Blast,Beam,Mine,Drain})for(float edge:{-.005f,.005f}){
        start(r,{},88,0);
        r.invuln=0;
        zone(r,kind,{0,0},2,.01f,1,{4,0});
        auto& z=r.zones[0];z.total=1;
        r.p={kind==Beam?2.f:0.f,2.f+(kind==Drain?0.f:.24f)+edge};
        if(kind==Drain)z.time=.2f;
        const float hp=r.hp;
        areas(r,Dt);
        assert((r.hp<hp)==(edge<0));
    }
    std::puts("PASS four hazard families, inside and outside visual radius at 5 mm");
}
int main(){trainingGround();paths();pairs();cross();warning();}
