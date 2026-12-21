// Act I encounter director. No rendering, no player profile, no network.
#include "Flight.cpp"
#include <cassert>
#include <cstdio>
using namespace flight;
static Run r{},view{};
static Profile profile{};
static Team team{};
static int planOf[TaleCount],slotOf[TaleCount];
static void reset(int k){
    start(r,profile,13,6);beginAct(r);r.act.plan=uint8_t(k);
    assert(wideFen(r.act)&&valid(r));
}
static void walkTo(V from,V to){
    for(int step=0;step<150&&len2(from-to)>sq(.24f);++step)
        from=walkRoom(r,from,from+normal(to-from)*.21f,.48f);
    assert(len2(from-to)<=sq(.24f));
}
static void layouts(){
    reset(1);
    int cards=0,secret=0,families[4]{},nights=0,off=0,near=0,tight=0,blocked=0;
    for(int k=1;k<=255;++k){
        auto& a=r.act;a.plan=uint8_t(k);
        assert(encounterCount(a)>=3&&encounterCount(a)<=5&&supplyCount(a)>=2&&supplyCount(a)<=4);
        int seen=0,roads=0,duels=0;
        for(int i=0;i<encounterCount(a);++i){
            const auto& pick=invitation(a,i);
            const int kind=pick.kind;
            planOf[kind]=k;slotOf[kind]=i;
            assert(!(seen&(1<<kind))&&!(roads&(1<<pick.road)));
            seen|=1<<kind;roads|=1<<pick.road;
            ++cards;duels+=encounterDuel(kind)||mimicChest(a,i);nights+=kind==FalseNight;
            auto prev=pick.centre;
            for(int stage=0;stage<=3;++stage){
                if(stage==3&&kind==ElderHeart)break;
                taleStage(a,i,stage);
                const V p=encounterGoal(a,i);
                if(!onTrail(a,p,.6f)){
                    if(++off<=8)std::printf("off plan=%d slot=%d kind=%d step=%d at %.2f,%.2f\n",k,i,kind,stage,p.x,p.y);
                }
                if(crossesWall(a,prev,p,.5f))++blocked;
                walkTo(prev,p);
                prev=p;
            }
            taleStage(a,i,0);
            for(int j=0;j<i;++j)if(len2(pick.centre-encounterPoint(a,j))<sq(12.f))++near;
            for(int j=0;j<supplyCount(a);++j)if(len2(pick.centre-supplyAt(a,j))<sq(5))++tight;
        }
        assert(duels<=1);
        if(dungeon(a,6))assert(hallFamily(a,6)!=hallFamily(a,7));
        for(int j:{6,7})if(dungeon(a,j)){
            ++families[hallFamily(a,j)];
            if(secretHall(a,j)){
                ++secret;assert(onTrail(a,hiddenRoom(a,j),.6f));
                walkTo(chamber(a,j,1),hiddenRoom(a,j));
                walkTo(hiddenRoom(a,j),chamber(a,j,1));
            }
        }
        auto legacy=a;legacy.terrain=0x6fea;
        assert(!encounterCount(legacy)&&!secretHall(legacy,7));
    }
    std::printf("255 maps, %d tales, %d eclipses, %d galleries, families %d/%d/%d/%d. Off=%d near=%d tight=%d blocked=%d\n",cards,nights,secret,families[0],families[1],families[2],families[3],off,near,tight,blocked);
    assert(!off&&!near&&!tight&&!blocked&&nights>0&&nights<50);
    for(int k:planOf)assert(k);
    for(int k:families)assert(k);
}
// Exercise the actual spawn, opening-hit limiter and both warning phases in
// independent copies. Leave the objective, loot receipt and replay seed intact.
static int championChecks=0;
static void champion(){
    view=r;
    auto& foe=view.enemies[0];
    const float max=foe.maxHp;
    assert(foe.hp==max&&foe.ward&&max>=470.f);
    hit(view,foe,100.f*max);
    assert(!foe.ward&&foe.hp>=.8499f*max&&foe.hp<max);
    // Early and late chips must both deal damage. Only the early one tapers.
    foe.hp=.5f*max;foe.age=.8f;
    hit(view,foe,4);
    const float early=.5f*max-foe.hp;
    foe.hp=.5f*max;foe.age=6.f;
    hit(view,foe,4);
    assert(early>0&&early<.5f*max-foe.hp);
    for(int phase=0;phase<2;phase++){
        view=r;
        auto& enemy=view.enemies[0];
        enemy.age=.448f;enemy.hp=max*(phase?.4f:.9f);
        view.nZones=0;
        foes(view,Dt);
        int lanes=0,blasts=0;
        for(int j=0;j<view.nZones;j++){
            const auto& z=view.zones[j];
            lanes+=z.kind==Beam&&z.time>1&&len2(z.b-z.a)>100;
            blasts+=z.kind==Blast&&z.time>1.8f&&z.r>2.4f;
        }
        assert(lanes>=2&&blasts==phase);
    }
    ++championChecks;
}
static void solo(int plan,int slot){
    const int receipt=encounterFlag(slot);
    reset(plan);
    const int kind=encounterKind(r.act,slot);
    auto& a=r.act;
    a.beat[5]=0x3fff;a.beat[0]=a.beat[8]=127;
    const V startAt=encounterPoint(a,slot);
    r.p=startAt;
    for(int k=0;k<130;++k)encounterStep(r,false);
    assert(!encounterStage(a,slot)&&!encounterDelay(a,slot)&&r.nEnemies==0);
    for(int k=0;k<10;++k)encounterStep(r,true);
    assert(encounterDelay(a,slot)>0);
    encounterStep(r,false);
    assert(!encounterDelay(a,slot));
    if(kind==BloodAltar){
        r.hp=12;
        for(int k=0;k<120;++k)encounterStep(r,true);
        assert(r.hp==12&&!(a.beat[0]&receipt));
        r.hp=r.maxHp;
    }
    if(kind==FallenChampion||kind==DrownedBell){
        r.nEnemies=MaxEnemies;
        for(int k=0;k<35;++k)encounterStep(r,true);
        assert(!encounterStage(a,slot)&&r.nEnemies==MaxEnemies&&!r.nZones);
        r.nEnemies=0;
    }
    bool kill=false,resumed=false;
    for(int tick=0;tick<1400&&!(a.beat[0]&receipt);++tick){
        r.p=encounterGoal(a,slot);
        if(quarryReleased(kind,encounterStage(a,slot))){
            assert(r.nEnemies==1&&r.enemies[0].uid==encounterTarget(a));
            if(kind==FallenChampion){
                champion();
                assert(r.enemies[0].elite==packAffix(a,5));
                for(int i=0;i<5;++i)assert(r.enemies[0].elite!=packAffix(a,i));
            }
            const int stage=encounterStage(a,slot);
            encounterStep(r,false);assert(encounterStage(a,slot)==stage);
            r.enemies[0].hp=0;kill=true;
        }
        const bool checkpoint=!resumed&&encounterStage(a,slot)>0;
        if(checkpoint)view=r;
        encounterStep(r,true);
        if(checkpoint){
            encounterStep(view,true);
            assert(valid(view)&&view.rng==r.rng&&view.nEnemies==r.nEnemies&&view.nZones==r.nZones);
            assert(a.beat[5]==view.act.beat[5]&&a.beat[0]==view.act.beat[0]&&a.beat[8]==view.act.beat[8]);
            assert(encounterDelay(a,slot)==encounterDelay(view.act,slot));
            resumed=true;
        }
        assert(valid(r));
    }
    assert(kill==(encounterDuel(kind)||mimicChest(a,slot)));
    assert((a.beat[0]&receipt)&&!encounterTarget(a));
    if(kind==BloodAltar)assert(r.hp==r.maxHp-12&&r.frenzy>=12);
    else assert(encounterStage(a,slot)==6);
    assert((a.beat[0]&127)==127&&a.beat[8]==127&&(a.beat[5]&0x3fff)==0x3fff);
    const float expectedXP=kind==BloodAltar?0.f:10.8f;
    assert(!a.done&&!a.taken&&!a.loot&&!a.started&&std::abs(r.xp-expectedXP)<.0001f);
    const int mobs=r.nEnemies;
    const float hp=r.hp;
    r.shield=r.frenzy=0;r.p=startAt;
    for(int k=0;k<170;++k)encounterStep(r,true);
    assert(std::abs(r.xp-expectedXP)<.0001f);
    assert(r.hp==hp&&r.shield==0&&r.frenzy==0&&r.nEnemies==mobs);
    beginAct(r);
    assert(!r.act.beat[0]&&!r.act.beat[5]&&!r.act.beat[8]&&!encounterDelay(r.act,slot));
}
static void failure(){
    reset(planOf[ForbiddenRite]);
    const int slot=slotOf[ForbiddenRite];
    r.p=encounterPoint(r.act,slot);
    for(int i=0;i<600;++i)encounterStep(r,true);
    assert(encounterStage(r.act,slot)==7&&!(r.act.beat[0]&encounterFlag(slot)));
    assert(valid(r)&&!r.act.started&&!r.act.done);
}
static void company(int seats){
    const int ids[]={0,6,2,3},last=seats-1,mask=(1<<seats)-1;
    team.begin(14,ids);team.enterAct();
    auto& w=team.world;
    auto& a=w.act;
    a.plan=uint8_t(planOf[WispTrail]);a.patrol=100;
    const int slot=slotOf[WispTrail],receipt=encounterFlag(slot);
    const V at=encounterPoint(a,slot);
    team.heroes[last].p=at;
    team.controls[last].revive=true;
    for(int i=0;i<32;++i)team.tick(mask);
    assert(encounterStage(a,slot)==1);
    // The host and the guest may visit the same mark several ticks apart.
    team.controls[last].revive=false;
    team.tick(mask^(1<<last));
    assert(encounterStage(a,slot)==1);
    for(int i=1;i<=3;++i){
        team.heroes[last].p=encounterGoal(a,slot);
        for(int k=0;k<90&&encounterStage(a,slot)==i;++k)team.tick(mask);
        assert(encounterStage(a,slot)==(i==3?6:i+1));
    }
    assert(encounterStage(a,slot)==6);
    team.view(last,view);assert((view.act.beat[0]&receipt)&&valid(view)&&view.invuln>2.8f);
    team.view(0,view);assert(!(view.act.beat[0]&receipt)&&valid(view));
    team.tick(mask^(1<<last));
    w.p=team.heroes[0].p=at;
    team.heroes[last].p=at;team.heroes[last].invuln=0;
    team.tick(mask);
    team.view(last,view);assert((view.act.beat[0]&receipt)&&!view.invuln);
    team.view(0,view);assert((view.act.beat[0]&receipt)&&view.invuln>2.8f);
    // Giving first aid always has priority over an altar. A disconnected
    // player's progress cannot be used to pay with someone else's HP.
    team.begin(55,ids);team.enterAct();a.plan=uint8_t(planOf[BloodAltar]);a.patrol=100;
    const int altar=slotOf[BloodAltar];
    w.p=team.heroes[0].p=team.heroes[last].p=encounterPoint(a,altar);
    team.heroes[last].dead=true;team.rescues[last].time=25;
    team.controls[0].revive=true;
    for(int i=0;i<50;++i)team.tick(mask);
    assert(!encounterDelay(a,altar)&&team.rescues[last].progress>0);
    team.heroes[last].dead=false;team.controls[0].revive=false;
    team.controls[last].revive=true;
    for(int i=0;i<52;++i)team.tick(mask);
    assert(encounterDelay(a,altar)>.8f);
    team.controls[0].revive=true;
    for(int i=0;i<34;++i)team.tick(mask^(1<<last));
    assert(encounterDelay(a,altar)<.63f&&!(team.heroes[0].act.beat[0]&encounterFlag(altar)));
    for(int i=0;i<46;++i)team.tick(mask);
    assert((team.heroes[0].act.beat[0]&encounterFlag(altar))&&!(team.heroes[last].act.beat[0]&encounterFlag(altar)));
}
static void vaults(){
    int halls=0;
    for(int k=1;k<=255;++k)for(int site:{6,7}){
        reset(k);auto& a=r.act;
        if(!dungeon(a,site))continue;
        const int key=chamberFlag(site);
        if(secretHall(a,site)){
            r.p=hiddenRoom(a,site);encounterStep(r,false);
            assert(!(a.beat[0]&key));
        }
        for(int stage=0;stage<2;++stage){
            r.p=chamber(a,site,stage);r.nZones=0;
            wakeHall(r,site);
            assert(hallStep(a,site)==stage+1&&valid(r));
            if(stage)assert(r.nZones>=3&&r.nZones<=4);
        }
        int n=r.nEnemies;wakeHall(r,site);assert(r.nEnemies==n);
        if(secretHall(a,site)){
            r.p=hiddenRoom(a,site);r.shield=0;encounterStep(r,false);
            assert((a.beat[0]&key)&&r.shield>0);
            r.shield=0;encounterStep(r,false);assert(!r.shield);
        }
        assert(valid(r)&&!a.done&&!a.taken&&!a.loot);
        ++halls;
    }
    std::printf("%d dungeons, no duplicate gallery benefits.\n",halls);
}
// A gallery's minions inherit its objective, even after a split or
// a checkpoint. The king's entourage outlives him without moving his chest.
static void receipts(){
    for(int site:{6,7}){
        reset(3);auto& a=r.act;const int bit=1<<site;
        r.p=chamber(a,site,0);wakeHall(r,site);
        r.p=chamber(a,site,1);wakeHall(r,site);
        assert(hallStep(a,site)==2&&a.live[site]==r.nEnemies&&r.nEnemies>0);
        r.p=chamber(a,site,2);a.patrol=60;
        const auto origin=r.enemies[0].p;
        view=r;
        step(view,{});
        assert(valid(view)&&!(view.act.started&bit)&&!(view.act.loot&bit));
        assert(len2(view.enemies[0].p-origin)<sq(1));
        secureMarch(r,site,r.p);
        assert(!(a.done&bit)&&!(a.taken&bit)&&!(a.loot&bit));
        for(int i=0;i<r.nEnemies;++i)r.enemies[i].hp=0;
        r.enemies[0].type=3;
        defeat(r);
        assert(a.live[site]>=2&&!(a.done&bit));
        for(int i=0;i<r.nEnemies;++i)r.enemies[i].hp=0;
        defeat(r);marchStep(r);
        assert(!a.done&&a.live[site]>0&&(a.started&bit)&&!(a.loot&bit));
        if(site==7)assert(r.enemies[0].type==17);
    }
    for(int seats:{2,4}){
        const int ids[]={0,1,3,8},mask=(1<<seats)-1,bit=1<<7;
        team.begin(125,ids);team.enterAct();
        auto& w=team.world;auto& a=w.act;a.plan=3;a.patrol=100;
        team.heroes[1].p=chamber(a,7,0);
        team.tick(mask);
        assert(a.live[7]>0&&hallStep(a,7)==1);
        static Team saved{};
        saved=team;
        team.tick(1);
        team=saved;
        w.p=chamber(a,7,1);
        team.tick(1);assert(hallStep(a,7)==2);
        w.p=chamber(a,7,2);
        team.tick(mask);team.view(1,view);
        assert(valid(view)&&view.act.live[7]&&!(view.act.started&bit)&&!(view.act.taken&bit));
        team.begin(125,ids);team.enterAct();
        const int pack=1<<8;
        a.patrol=100;w.p=land(a).sites[8].p;
        team.tick(mask);
        assert(a.live[8]==1);
        const V kill=w.enemies[0].p;
        ratCourt(w,w.enemies[0],0);
        assert(a.live[8]>1);
        w.enemies[0].hp=0;
        team.tick(mask);
        assert(!(a.loot&pack)&&!(a.done&pack)&&a.live[8]>0&&a.progress[8]==1);
        w.p=land(a).sites[0].p;
        saved=team;team.tick(1);team=saved;
        for(int j=0;j<w.nEnemies;++j)w.enemies[j].hp=0;
        team.tick(1);
        assert((a.loot&pack)&&(a.done&pack)&&!a.live[8]&&len2(a.cache[8]-kill)<.01f);
        team.heroes[1].p=kill;team.tick(mask);
        team.view(1,view);assert(valid(view)&&(view.act.taken&pack)&&!(view.act.loot&pack));
        team.view(0,view);assert(valid(view)&&!(view.act.taken&pack)&&(view.act.loot&pack));
        team.heroes[1].frenzy=0;team.tick(1);team.tick(mask);
        team.view(1,view);assert(!view.frenzy&&!(view.act.loot&pack));
    }
    std::puts("PASS: gallery ownership and splits, keeper, rat court, drop point, 2/4 reconnect receipts.");
}
static void pact(){
    int seed=0,denCount=0,mimicCount=0;
    for(int plan=1;plan<=255;++plan){
        reset(plan);
        denCount+=twinsDen(r.act);
        for(int j=0;j<encounterCount(r.act);++j)mimicCount+=mimicChest(r.act,j);
        auto previous=r.act;previous.terrain=0x6fec;
        assert(!twinsDen(previous)&&!mimicAwake(previous)&&land(previous).spanCount==40);
        for(int j=0;j<encounterCount(previous);++j)assert(!mimicChest(previous,j));
    }
    assert(denCount==63&&mimicCount>0);
    while(fenPlan(++seed)%4){}
    for(int seat=0;seat<4;++seat){
        start(r,profile,seed,6);beginAct(r,seat);
        auto& a=r.act;
        assert(twinsDen(a));
        const V p=land(a).sites[6].p;
        r.p=p;a.patrol=60;
        for(int k=0;k<100;++k)marchStep(r,false);
        assert(!a.started&&!a.taken&&!r.nEnemies);
        for(int k=0;k<40;++k)marchStep(r,true);
        marchStep(r,false);assert(!a.next[6]);
        for(int k=0;k<70;++k)marchStep(r,true);
        assert(a.live[6]==1&&r.nEnemies==1&&a.progress[6]==.5f&&valid(r));
        const float life=r.enemies[0].maxHp;
        r.enemies[0].hp=life*.54f;
        view=r;marchStep(view);marchStep(r);
        assert(r.nEnemies==2&&a.live[6]==2&&!a.done&&view.rng==r.rng);
        assert(life+r.enemies[1].maxHp>frontCapacity(a,4,20,-1,1)*1.3f);
        r.enemies[seat%2].hp=0;defeat(r);
        assert(!a.done&&!a.loot&&!a.taken&&a.live[6]==1);
        r.p=p+V{6,0};
        r.enemies[0].hp=0;defeat(r);
        assert(a.done==64&&a.loot==64&&!a.taken&&!a.won()&&valid(r));
        r.p=p;collectMarch(r);
        int index=0;
        auto item=expeditionPiece(r,6,index);
        assert(a.taken==64&&grade(item)>=3&&a.quality[6]==grade(item)&&validPiece(item,gearSlotOf(index)));
        Collection book{};Profile ledger{};int receipt=0;
        assert(!bankAct(r,book,ledger,receipt));
        a.done=a.started=94;a.taken|=16;r.route.ending=1;
        receipt=16;
        assert(bankAct(r,book,ledger,receipt)&&receipt==80&&!bankAct(r,book,ledger,receipt));
        assert(book.rack.at(0).piece==item&&book.rack.at(0).index==index);
    }
    for(int n:{2,4}){
        const int ids[]={1,6,2,8};
        team.begin(seed,ids);team.enterAct();
        auto& w=team.world;
        w.act.patrol=60;
        const int mask=(1<<n)-1;
        const V p=land(w.act).sites[6].p;
        team.heroes[n-1].p=p;team.controls[n-1].revive=true;
        for(int step=0;step<70;++step)team.tick(mask);
        assert(w.act.live[6]==1&&!w.act.loot);
        w.enemies[0].hp=0;team.tick(mask);
        assert(!w.act.loot&&!w.act.done);
        team.tick(mask);assert(w.act.live[6]==1&&w.act.progress[6]==1);
        w.enemies[0].hp=0;team.tick(1);
        assert(w.act.loot==64&&!team.heroes[0].act.taken);
        team.tick(mask);team.view(n-1,view);assert(view.act.taken==64&&!view.act.loot&&valid(view));
        team.view(0,view);assert(!view.act.taken&&view.act.loot==64&&valid(view));
    }
    std::printf("PASS %d pacts and %d mimics, two kill orders, guest receipts, final banking and old terrain. Pact seed %d\n",denCount,mimicCount,seed);
}
int main(){
    std::setvbuf(stdout,nullptr,_IONBF,0);
    layouts();
    for(int k=1;k<=255;++k){
        reset(k);
        const int total=encounterCount(r.act);
        for(int i=0;i<total;++i)solo(k,i);
    }
    assert(championChecks>0);
    std::printf("PASS %d champions: ward, burst limit, early and late chip damage, two lanes and second-phase blast.\n",championChecks);
    failure();company(2);company(4);vaults();receipts();pact();
    std::printf("PASS: 12 events, solo and split 2/4 players, reconnect, rescue, bounded pools, legacy plans.\n");
}
