// Targeted boundary tests, deliberately injected states. Never count these
// as a Windows play-through, a navigation proof or a human usability test.
#define SILLAGE_STUDY 1
#include "Flight.cpp"
#include <cassert>
#include <bit>
#include <cstdio>
#include <cstring>
using namespace flight;
static Run hero,copy;
static Team groupTest,restored;
static constexpr CampaignId session{1,2,3,4};
static void saveCopy(const Run& a,Run& b){
    assert(valid(a));std::memcpy(&b,&a,sizeof(a));assert(valid(b));
}
static void guardian(Run& r){
    auto& a=r.act;
    a.done=a.started=a.taken=14;
    r.p=land(a).sites[4].p;a.patrol=45;
    marchStep(r);assert(a.live[4]==1&&r.nEnemies>=1);
    r.enemies[0].hp=0;
}
static void draw(Run& r,int id){
    ++r.level;++r.act.offered;r.choice[0]=id;r.choice[1]=2;r.choice[2]=3;
    r.gift=Normal;r.reward=true;choose(r,0);assert(!r.reward);
}
static void lastHit(){
    auto& r=hero;start(r,{},81,6);beginCampaign(r,session,{});
    guardian(r);r.xp=r.need-.5f;
    const float expected=(r.xp+2.f*.615f*ActXPScale)-r.need;
    step(r,{});
    assert(r.act.won()&&!r.route.ending&&r.level==2&&r.reward&&!r.campaign.cleared);
    assert(std::abs(r.xp-expected)<.00001f);
    Collection bag;Deliveries receipts;
    assert(!bankAct(r,bag,receipts,0));
    saveCopy(r,copy);
    const int tick=r.tick;const auto rng=r.rng;const int id=r.choice[0];
    step(r,{});assert(r.tick==tick&&r.rng==rng&&r.choice[0]==id);
    choose(r,0);assert(!r.reward&&r.campaign.halt()&&!r.route.ending&&r.campaign.size==1);
    choose(r,0);assert(r.campaign.size==1&&r.campaign.journal[0].id==id);
    assert(bankAct(r,bag,receipts,0)==4);
    choose(copy,0);assert(copy.campaign.halt()&&!bankAct(copy,bag,receipts,0));
    assert(!leaveHalt(r,prepare(r),1));
    Profile account;
    r.kills=81;r.coins=75;
    settleAccount(account,r);settleAccount(account,r);
    assert(r.campaign.budget==1&&account.mastery[r.pilot]==81&&account.coins==75&&valid(r));
    const auto credit=account.coins;
    finish(account,r);
    assert(account.mastery[r.pilot]==81&&account.kills==81&&account.coins==credit+5*std::popcount(uint32_t(account.goals)));
    printf("PASS killing hit level 2, %.7f/%.7f, pending hand, one choice and receipt, no provisional win\n",r.xp,r.need);
    start(r,{},81,6);beginCampaign(r,session,{});guardian(r);
    earnDiscovery(r.act,Discovery::Hunt);
    r.xp=r.need+60.f/1.12f+63.f/1.12f+1.f;
    step(r,{});
    assert(r.level==4&&r.act.offered==2&&r.reward&&r.xp>2.f&&r.xp<2.2f);
    for(int i=0;i<4;++i){
        assert(r.reward&&!r.campaign.cleared);saveCopy(r,copy);choose(r,0);choose(copy,0);
        assert(copy.campaign.size==r.campaign.size&&r.campaign.size==i+1);
    }
    assert(r.campaign.halt()&&r.campaign.journal[1].kind==ChoiceEntry::Passive&&
           r.campaign.journal[3].source()==int(Discovery::Hunt));
    puts("PASS three thresholds, then one discovery, exact overflow retained");
}
static void continuous(int pilot,bool change){
    Profile p;p.pilots=511;p.mastery[pilot]=6000;
    Collection bag;auto& rack=bag.rack;rack.prepare();
    auto& r=hero;start(r,p,917,pilot);
    beginCampaign(r,session,prepare(p,rack,pilot));
    Deliveries log;const uint32_t seed=r.seed;
    draw(r,47);r.hp=59;r.power.cooldown=3;
    for(int act=1;act<=4;++act){
        if(act==2||act==4)draw(r,47);
        guardian(r);step(r,{});
        while(r.reward)choose(r,0);
        assert(r.campaign.cleared==act&&r.campaign.chapter==act&&r.campaign.halt()==(act<4));
        assert(bool(r.route.ending)==(act==4));
        assert(bankAct(r,bag,log,0)==4&&bankAct(r,bag,log,0)==0&&log.sound(rack));
        assert(log.find(session,act,0)->mask()==30&&log.receipts.size()==size_t(act));
        if(act==4)break;
        if(act==1){r.level=r.act.offered=8;r.need=78;r.xp=37.5f;}
        saveCopy(r,copy);
        const auto plan0=prepare(r);
        auto plan=plan0;
        if(change){
            const int cell=rack.locate(log.receipts.back().finds[3].stamp.serial);
            assert(cell>=0&&rack.assign(pilot,cell,gearSlotOf(rack.at(cell).index)));
            assert(train(p,pilot,RefundTraits)&&train(p,pilot,act==2?0:1));
            plan=prepare(p,rack,pilot);
            auto invalid=plan;invalid.skills.rank=11;
            assert(!leaveHalt(r,invalid,4)&&!std::memcmp(&copy,&r,sizeof(r)));
        }
        const int tick=r.tick;const auto rng=r.rng;const float hp=r.hp,cooldown=r.power.cooldown;
        for(int i=0;i<8;++i)step(r,{});
        assert(r.rng==rng&&r.tick==tick&&r.hp==hp&&r.power.cooldown==cooldown);
        assert(leaveHalt(r,plan,4)&&!leaveHalt(r,plan,4));
        assert(r.need==copy.need&&r.level==copy.level&&r.xp==copy.xp&&r.act.offered==copy.level);
        assert(!r.act.started&&!r.act.done&&!r.act.taken&&!r.loot.dropped&&!r.reward&&!r.route.ending);
        assert(r.campaign.size==copy.campaign.size&&!std::memcmp(r.campaign.journal,copy.campaign.journal,sizeof(r.campaign.journal)));
        assert(r.pilot==pilot&&r.seed==seed&&r.rng==rng&&r.hp<=hp&&r.power.cooldown==cooldown);
        assert(r.maxHp==baseLife(r)+r.rankValue(47)&&r.talents==int(plan.skills.talents));
        assert(!std::memcmp(&r.imprint,&plan.imprint,sizeof(r.imprint))&&!std::memcmp(&r.gear,&plan.gear,sizeof(r.gear)));
        saveCopy(r,copy);
        step(r,{});assert(valid(r)&&!r.reward&&r.xp==copy.xp&&r.need==copy.need);
    }
    assert(r.stack(47)==3&&!leaveHalt(r,prepare(r),5)&&valid(r));
    assert(r.campaign.journal[0].chapter()==1&&r.campaign.journal[1].chapter()==2&&r.campaign.journal[2].chapter()==4);
    assert(r.campaign.journal[2].rank==3);
    assert(log.receipts.size()==4&&rack.emptyCell()==-1);
    start(r,p,seed,pilot);beginCampaign(r,{2,3,4,5},prepare(p,rack,pilot));
    assert(r.level==1&&!r.xp&&!r.campaign.size&&!r.stack(47)&&!r.campaign.cleared&&!r.route.ending);
    assert(!log.waiting()&&rack.emptyCell()==-1);
}
static void capacity(){
    Profile p;Collection bag;Deliveries log;
    auto& a=bag.rack;a.prepare();
    for(int i=0;i<16;++i)assert(!a.deposit(0,packGear(1,4)));
    start(hero,p,917,0);beginCampaign(hero,session,prepare(p,a,0));
    guardian(hero);step(hero,{});
    assert(bankAct(hero,bag,log,1)==-1&&log.receipts.empty());
    assert(bankAct(hero,bag,log,0)==4&&log.waiting()==4&&log.sound(a));
    auto original=log.receipts[0].finds[0];
    assert(!log.claim(a)&&!bankAct(hero,bag,log,0)&&!p.coins);
    for(int i=0;i<4;++i)assert(a.work(i,true,p.coins));
    assert(log.claim(a)==4&&!log.waiting()&&!log.claim(a)&&log.sound(a));
    assert(a.locate(original.stamp.serial)==0&&a.at(0).piece==original.copy.piece);
    assert(!std::memcmp(&a.wardrobe.items[0],&original.stamp,sizeof(RelicCopy))&&a.sound());
    hero.campaign.id.a++;assert(bankAct(hero,bag,log,0)==4&&log.waiting()==4);
    puts("PASS full vault, no conversion, exact serial and traits, same seed new session");
}
// Two settled lots, one more carried in the open field. These are
// injected boundaries. Only CampaignTour exercises the UI and disk write.
static void unfinishedThird(bool fallen,bool full){
    Profile owner;
    Collection book;auto& vault=book.rack;vault.prepare();
    if(full)for(int i=0;i<16;++i)assert(!vault.deposit(0,packGear(1,4)));
    Deliveries log;
    auto& r=hero;
    start(r,owner,917,0);beginCampaign(r,session,prepare(owner,vault,0));
    for(int chapter=1;chapter<=2;++chapter){
        guardian(r);step(r,{});
        while(r.reward)choose(r,0);
        assert(r.campaign.halt()&&r.campaign.chapter==chapter);
        assert(bankAct(r,book,log,0)==4);
        settleAccount(owner,r);
        assert(leaveHalt(r,prepare(owner,vault,0),4));
    }
    assert(r.campaign.chapter==3&&r.campaign.cleared==2&&log.receipts.size()==2);
    assert(log.waiting()==(full?8:0)&&log.sound(vault));
    const auto& first=log.receipts[0];const auto& second=log.receipts[1];
    assert(first.mask()==30&&second.mask()==30&&first.finds[3].stamp.serial!=second.finds[3].stamp.serial);
    const auto saved=log;
    unsigned char equipment[sizeof(vault)],sealed[2*sizeof(Delivery)];
    std::memcpy(equipment,&vault,sizeof(vault));
    std::memcpy(sealed,log.receipts.data(),sizeof(sealed));
    const int paid=owner.coins;
    r.act.taken=r.act.started=r.act.done=14;
    assert(r.loot.held(r.act)==14);
    r.coins+=13;r.kills+=7;
    if(fallen){
        r.hp=1;r.shield=r.invuln=0;
        hurt(r,50,3);
    }
    assert(r.dead==fallen&&!r.route.ending&&!r.act.won());
    saveCopy(r,copy);
    assert(!bankAct(copy,book,log,0));
    settleAccount(owner,copy);
    assert(owner.coins==paid);
    finish(owner,copy);
    assert(owner.runs==1&&owner.kills==r.kills&&owner.mastery[0]==r.kills);
    assert(owner.coins==paid+13+5*std::popcount(uint32_t(owner.goals)));
    assert(log.receipts.size()==2&&!log.find(session,3,0)&&!log.find(session,4,0));
    assert(!std::memcmp(equipment,&vault,sizeof(vault)));
    assert(!std::memcmp(sealed,log.receipts.data(),sizeof(sealed)));
    assert(!bankAct(copy,book,log,0)&&log.sound(vault));
    // A conflict on the second receipt cannot consume the next serial.
    log.receipts[1].finds[3].copy.piece=0;
    assert(bankAct(copy,book,log,0)==-1&&!std::memcmp(equipment,&vault,sizeof(vault)));
    log=saved;
    start(r,owner,917,0);beginCampaign(r,{9,1,8,2},prepare(owner,vault,0));
    assert(!r.campaign.cleared&&!r.act.taken&&r.campaign.chapter==1&&r.level==1&&log.sound(vault));
    assert(!bankAct(r,book,log,0)&&log.receipts.size()==2&&log.waiting()==(full?8:0));
}
static void multiplayer(int seats){
    auto& t=groupTest;int ids[]={8,8,5,6};int mask=(1<<seats)-1;
    Preparation plans[4]{};
    t.begin(91,ids);t.enterCampaign(session,mask,plans);
    t.tick(mask);auto& w=t.world;
    for(int i=0;i<4;++i)t.heroes[i].act.taken=14;
    guardian(w);w.xp=w.need-.1f;
    t.heroes[1].dead=true;t.heroes[1].hp=0;
    t.tick(mask);assert(w.level==2&&w.act.won()&&!w.route.ending);
    ChoiceClock clock;assert(clock.hold(t,mask,0));
    for(int i=0;i<seats;++i){
        const auto token=handToken(t.heroes[i]);
        assert(clock.submit(t,i,token,0,true,1)&&clock.submit(t,i,token,1,false,2));
        assert(clock.submit(t,i,token,0,true,3));
    }
    assert(clock.hold(t,mask,4));t.tick(mask);assert(w.campaign.halt()&&w.campaign.ready==0);
    restored=t;
    Collection bags[4]{};Deliveries logs[4]{};
    for(int i=0;i<seats;++i){
        restored.view(i,copy);assert(valid(copy)&&!copy.dead&&copy.level==2&&copy.campaign.size==1);
        assert(bankAct(copy,bags[i],logs[i],i)==4);
        assert(!restored.pick(i,handToken(copy),0,true));
        assert(restored.confirmHalt(i,1,prepare(copy),true));
    }
    assert(restored.confirmHalt(0,1,{},false)&&!restored.depart(mask,4));
    assert(restored.confirmHalt(0,1,prepare(restored.heroes[0]),true));
    assert(restored.depart(mask,4)&&!restored.depart(mask,4));
    assert(!restored.confirmHalt(0,1,{},true));
    for(int i=0;i<seats;++i){
        restored.view(i,copy);assert(valid(copy)&&copy.level==w.level&&copy.xp==w.xp&&copy.need==w.need);
        assert(copy.campaign.chapter==2&&copy.campaign.size==1&&copy.act.offered==2);
        assert(!bankAct(copy,bags[i],logs[i],i));
    }
    assert(t.confirmHalt(0,1,prepare(t.heroes[0]),true)&&t.depart(1,4));
    t.tick(mask);t.view(1,hero);assert(valid(hero)&&hero.campaign.size==1&&!hero.reward);
    printf("PASS %d seats, shared level, downed hero, votes, checkpoint, no double departure, absent guest\n",seats);
}
static void guardianPairs(){
    for(int chapter=1;chapter<=ActCount;++chapter){
        unsigned seen=0;
        for(uint32_t seed=1;seed<=4096&&seen!=511u;++seed){
            const auto triple=itinerary(seed,chapter,3,3);
            const auto single=itinerary(seed,chapter,3,1);
            assert(single.guardian==1&&single.region==triple.region&&single.layout==triple.layout);
            assert(triple.region>=1&&triple.region<=3&&triple.guardian>=1&&triple.guardian<=3);
            Campaign c{};
            c.chapter=uint8_t(chapter);
            c.region=uint8_t(triple.region);
            c.guardian=uint8_t(triple.guardian);
            assert(c.ruler()==3*(chapter-1)+triple.guardian-1);
            seen|=1u<<(3*(triple.region-1)+triple.guardian-1);
        }
        assert(seen==511u);
    }
    std::puts("PASS 36 distinct region and guardian pairs, unchanged layout when the pool grows");
}
// Reload a pre-existing expedition against the next catalogue. The
// campaign key and the current drawing belong to the saved game. A first
// visit to the next map uses the pool available at its own departure.
static void laterCatalogues(){
    const int original6=chapterStudyStage;
    int matched6=0,changed6=0,unlocked6=0;
    for(int old6=1;old6<ChapterEntries;++old6){
        const int next6=old6+1;
        int changedThis6=0;
        for(uint32_t seed6:{917u,68381u,15744u,62334u}){
            chapterStudyStage=old6;
            Profile account6;
            Collection chest6;
            Deliveries delivered6;
            chest6.rack.prepare();
            start(hero,account6,seed6,3);
            beginCampaign(hero,session,prepare(account6,chest6.rack,3));
            const int last6=playableActs();
            for(int act6=1;act6<=last6;++act6){
                const auto& c6=hero.campaign;
                const int oldPool6=drawnVariants(act6);
                const auto expected6=itinerary(seed6,act6,act6==1?3:oldPool6,oldPool6);
                assert(c6.chapter==act6&&c6.region==expected6.region&&c6.guardian==expected6.guardian);
                assert(c6.ruler()==3*(act6-1)+expected6.guardian-1);
                assert(province(hero.act)==c6.place()&&chapterActive(c6.ruler()));
                const int terrain6=provinceKey(hero.act);
                const auto* map6=&land(hero.act);
                saveCopy(hero,copy);
                step(hero,{});
                chapterStudyStage=next6;
                const int newPool6=drawnVariants(act6);
                const auto other6=itinerary(seed6,act6,act6==1?3:newPool6,newPool6);
                if(other6.region!=expected6.region||other6.guardian!=expected6.guardian)++changedThis6;
                assert(valid(copy));
                step(copy,{});
                assert(valid(copy)&&copy.seed==hero.seed&&copy.rng==hero.rng&&copy.tick==hero.tick&&
                       copy.seconds==hero.seconds&&copy.level==hero.level&&copy.xp==hero.xp&&
                       copy.need==hero.need&&copy.p.x==hero.p.x&&copy.p.y==hero.p.y&&
                       terrain6==provinceKey(copy.act)&&map6==&land(copy.act)&&
                       !std::memcmp(&hero.campaign,&copy.campaign,sizeof(Campaign))&&
                       !std::memcmp(&hero.act,&copy.act,sizeof(Act)));
                ++matched6;
                chapterStudyStage=old6;
                if(act6==ActCount)break;
                guardian(hero);
                step(hero,{});
                for(int due6=0;hero.reward&&due6<20;++due6)choose(hero,0);
                assert(hero.campaign.halt()&&bankAct(hero,chest6,delivered6,0)==4);
                settleAccount(account6,hero);
                const auto ready6=prepare(account6,chest6.rack,3);
                saveCopy(hero,copy);
                if(last6==act6){
                    assert(!leaveHalt(hero,ready6)&&!std::memcmp(&hero,&copy,sizeof(Run)));
                    chapterStudyStage=next6;
                    assert(valid(copy)&&bankAct(copy,chest6,delivered6,0)==0);
                    assert(leaveHalt(copy,ready6)&&!leaveHalt(copy,ready6));
                    assert(valid(copy)&&copy.campaign.chapter==act6+1&&copy.campaign.cleared==act6&&
                           copy.level==hero.level&&copy.xp==hero.xp&&copy.need==hero.need&&
                           copy.campaign.size==c6.size&&copy.campaign.id==c6.id&&
                           !std::memcmp(copy.campaign.journal,c6.journal,sizeof(c6.journal))&&
                           delivered6.receipts.size()==size_t(act6)&&delivered6.sound(chest6.rack));
                    ++unlocked6;
                }else assert(leaveHalt(hero,ready6));
            }
        }
        if(next6>ActCount)assert(changedThis6>0);
        changed6+=changedThis6;
    }
    chapterStudyStage=original6;
    assert(matched6==152&&unlocked6==12);
    std::printf("PASS 11 catalogue changes, %d restored maps (%d different fresh draws), %d reopened halts\n",
                matched6,changed6,unlocked6);
}
int main(){
    setvbuf(stdout,nullptr,_IONBF,0);
    printf("Run=%zu Campaign=%zu Team=%zu\n",sizeof(Run),sizeof(Campaign),sizeof(Team));
    lastHit();
    for(int i=0;i<NPilots;++i){continuous(i,false);continuous(i,true);}
    puts("PASS 9 classes x 2 paths, 3 halts, 4 banks, 1 ending, then clean start");
    capacity();
    for(bool fallen:{false,true})for(bool full:{false,true})unfinishedThird(fallen,full);
    puts("PASS failed and abandoned III, empty and full vault, two earlier lots, conflicting replay rejected");
    for(int n=2;n<=4;++n)multiplayer(n);
    guardianPairs();
    laterCatalogues();
}
