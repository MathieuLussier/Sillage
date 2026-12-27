#define SILLAGE_STUDY 1
// Actual combat inputs. No player, map, choice, encounter, reward or clock injection.
#include "Flight.cpp"
#include "RoutePilot.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace flight;
namespace {
Team party;
Run solo,view,before[4];
Profile players[4];
Collection vault[4];
Deliveries received[4];
int check(int count,unsigned seed,bool edit,int scope,bool streets){
    int seen6=0;
    const CampaignId session{seed,0x917u,0x703u,uint32_t(count)};
    const int mask=(1<<count)-1;
    const int* ids=journeytest::players;
    Preparation plans[4]{};
    ChoiceClock decision;
    for(int i=0;i<4;++i){
        players[i]={};vault[i]={};received[i]={};
        plans[i]=prepare(players[i],vault[i].rack,ids[i]);
    }
    if(count==1){
        start(solo,players[0],seed,ids[0]);
        beginCampaign(solo,session,plans[0]);
    }else{
        party.begin(seed,ids);
        party.enterCampaign(session,mask,plans);
    }
    const Run& w=count==1?solo:party.world;
    auto inspect=[&](int i)->const Run&{
        if(count==1)return solo;
        party.view(i,view);return view;
    };
    int closed=0,startSecond=0;
    int lastAlive=0;float incoming[4]{},atDoor[4]{};
    int opening=0;
    int targetStep=0,lastChange=0,timeMoving=0,timeFighting=0,oldChoices=0;
    int maxRanks=0,postCap=0;
    const char* routes[]={"direct","normal","complete"};
    for(int tick=0;tick<60*3600;++tick){
        const double now=tick/60.;
        bool alive=false;int standing=0;
        if(!opening&&(w.act.started&16)){
            opening=w.seconds;
            for(int i=0;i<count;++i)atDoor[i]=inspect(i).hp;
        }
        for(int i=0;i<count;++i){
            const auto& h=inspect(i);
            if(!(tick%97)||h.act.won()){
                if(!valid(h)){
                    std::printf("INVALID seed=%u n=%d seat=%d tick=%d act=%d sites=%d lvl=%d choices=%d hp=%.2f/%g ending=%d campaign=%d\n",
                        seed,count,i,tick,h.campaign.chapter,h.act.done,h.level,h.campaign.size,h.hp,h.maxHp,h.route.ending,int(campaignSound(h)));
                    return -1;
                }
                assert(h.level==w.level&&h.xp==w.xp&&h.need==w.need&&h.seed==seed&&h.pilot==ids[i]);
            }
            alive|=!h.dead;
            if(!h.dead)standing|=1<<i;
            if((lastAlive&(1<<i))&&h.dead){
                float remaining=0;
                for(int j=0;j<h.nEnemies;++j)if(h.enemies[j].type==20)remaining=100*h.enemies[j].hp/h.enemies[j].maxHp;
                std::printf("DOWN n=%d seat=%d seconds=%d entering=%d hp=%.1f from=%d dealt=%.1f incoming=%.1f boss=%.1f%%\n",
                    count,i,h.seconds,opening,atDoor[i],h.lastHit,count>1?party.scores[i].damage:0.f,h.incoming-incoming[i],remaining);
                incoming[i]=h.incoming;
            }
        }
        lastAlive=standing;
        if(w.campaign.cleared>closed){
            ++closed;
            std::printf("CLEAR n=%d seed=%u region=%d guardian=%d act=%d seconds=%d lvl=%d xp=%.9g need=%.9g\n",
                count,seed,w.campaign.region,w.campaign.guardian,closed,w.seconds-startSecond,w.level,w.xp,w.need);
            if(scope){
                int supplies=0,tales=0,secrets=0,roads=0;
                for(int k=0;k<supplyCount(w.act);++k)supplies+=int(bool(w.act.beat[0]&(1<<k)));
                for(int k=0;k<encounterCount(w.act);++k)tales+=int(bool(w.act.beat[0]&encounterFlag(k)));
                for(int k:{6,7})secrets+=int(bool(w.act.beat[0]&chamberFlag(k)));
                for(int k=0;k<10;++k)roads+=int(bool(w.act.beat[5]&roadsideFlag(k)));
                const int required=scope==2?510:190;
                std::printf("VISIT plan=%s act=%d sites=%d secured=%d supplies=%d/%d events=%d/%d rooms=%d roads=%d travel=%.3f combat=%.3f choices=%d maxima=%d after=%d\n",
                    routes[scope],closed,w.act.done,w.campaign.secured(closed),supplies,supplyCount(w.act),tales,encounterCount(w.act),
                    secrets,roads,timeMoving/60.,timeFighting/60.,w.campaign.size-oldChoices,maxRanks,postCap);
                assert((w.campaign.secured(closed)&required)==required);
                assert(scope!=2||(supplies==supplyCount(w.act)&&tales==encounterCount(w.act)&&secrets==1));
                assert(w.campaign.size>oldChoices);
                timeMoving=timeFighting=targetStep=0;oldChoices=w.campaign.size;
            }
            startSecond=w.seconds;opening=0;
            for(int i=0;i<count;++i){
                const auto& h=inspect(i);
                assert(valid(h)&&!h.reward&&h.act.offered==h.level&&h.campaign.cleared==closed);
                auto& book=vault[i];auto& log=received[i];
                const int n=bankAct(h,book,log,i);
                assert(n>=1&&n<=8&&bankAct(h,book,log,i)==0&&log.sound(book.rack));
                const auto* lot=log.find(session,closed,i);
                assert(lot&&(lot->mask()&16)&&lot->mask()==h.campaign.secured(closed));
                assert(h.coins==h.campaign.purse[closed-1]);
                std::printf("  owner=%d coins=%d delta=%d kills=%d items=%d held=%d choices=%d serial=%u\n",
                    i,h.coins,h.campaign.rewardAt(closed),h.kills,n,log.waiting(),h.campaign.size,lot->finds[3].stamp.serial);
                before[i]=h;
                if(closed==ActCount)continue;
                plans[i]=prepare(h);
                if(edit){
                    const auto& item=lot->finds[3];
                    auto& bag=book.rack;
                    const int cell=bag.locate(item.stamp.serial);
                    assert(cell>=0&&bag.assign(h.pilot,cell,gearSlotOf(item.copy.index)));
                    plans[i]=prepare(players[i],bag,h.pilot);
                }
                assert(admissible(h,plans[i]));
                if(count>1)assert(party.confirmHalt(i,closed,plans[i],true));
            }
            assert(bool(w.route.ending)==(closed==ActCount));
            if(closed==playableActs())break;
            if(count==1){settleAccount(players[0],solo);assert(leaveHalt(solo,plans[0]));}
            else assert(party.depart(mask)&&!party.depart(mask));
            for(int i=0;i<count;++i){
                const auto& h=inspect(i);const auto& last=before[i];
                assert(valid(h)&&h.campaign.chapter==closed+1&&h.level==last.level&&h.xp==last.xp&&h.need==last.need);
                assert(h.campaign.size==last.campaign.size&&!std::memcmp(h.campaign.journal,last.campaign.journal,sizeof(h.campaign.journal)));
                assert(!std::memcmp(h.campaign.copies,plans[i].copies,sizeof(plans[i].copies)));
                assert(h.hp<=last.hp&&h.pilot==last.pilot&&h.seed==last.seed&&h.power.cooldown==last.power.cooldown);
                assert(!h.reward&&!h.route.ending&&!h.act.done);
            }
            continue;
        }
        if(!alive||w.seconds-startSecond>840)break;
        if(count==1){
            if(solo.reward){
                const int previous=solo.campaign.size;
                choose(solo,journeytest::pick(solo));
                if(scope){
                    if(maxRanks>=2&&solo.campaign.size>previous)++postCap;
                    maxRanks=0;
                    for(int i=0;i<NPerks+ClassCards;++i)if(solo.stack(i)>=MaxRank)++maxRanks;
                }
            }else{
                if(scope){
                    const auto task=journeytest::detour(w,scope);
                    const int key=task.site*10000+task.kind*1000+task.number*100+int(w.act.taken);
                    if(key!=targetStep){
                        std::printf("TASK t=%d act=%d site=%d kind=%d part=%d at=%.2f,%.2f to=%.2f,%.2f hp=%.2f\n",w.seconds,
                            w.campaign.chapter,task.site,task.kind,task.number,w.p.x,w.p.y,task.mark.x,task.mark.y,w.hp);
                        targetStep=key;lastChange=w.seconds;
                    }
                    if(w.seconds-lastChange>140){
                        std::printf("STUCK t=%d done=%d started=%d held=%d hand=%d alive=%d beat=%d progress=%.3f pos=%.2f,%.2f to=%.2f,%.2f\n",
                            w.seconds,w.act.done,w.act.started,w.act.taken,w.reward,w.act.live[task.site],w.act.beat[task.site],
                            w.act.progress[task.site],w.p.x,w.p.y,task.mark.x,task.mark.y);
                        return -1;
                    }
                    bool busy=false;
                    for(int i=0;i<w.nEnemies;++i)busy|=journeytest::distance2(w.p,w.enemies[i].p)<196;
                    for(int i=0;i<w.nZones;++i)busy|=(timedDamage(w.zones[i])||w.zones[i].kind==Beam||
                        w.zones[i].kind==Drain)&&journeytest::boundary(w.zones[i],w.p)<3;
                    if(busy)++timeFighting;else ++timeMoving;
                }
                step(solo,journeytest::walk(solo,0,nullptr,scope));
            }
        }else if(decision.hold(party,mask,now)){
            // When hold applies the last ballot it may expose a new hand.
            // Its clock starts on the next host frame, never on this one.
            if(!decision.end)continue;
            for(int i=0;i<count;++i)if(waitingSeats(party,mask)&(1<<i)){
                const auto& h=inspect(i);
                if(!decision.submit(party,i,handToken(h),journeytest::pick(h),true,now)){
                    std::printf("REJECT token=%u seat=%d options=%d choice=%d last=%.2f now=%.2f\n",
                        handToken(h),i,party.options(i),journeytest::pick(h),decision.end,now);
                    return -1;
                }
            }
        }else{
            journeytest::Rescues fallen;
            for(int i=0;i<count;++i){
                fallen.positions[i]=party.heroes[i].p;
                fallen.marker[i]=party.rescues[i];
            }
            if(streets&&standing==3){
                const auto& hero6=inspect(0);
                const int sample6=journeytest::streetMilestone(hero6,fallen.positions[0],fallen.positions[1]);
                if(sample6==seen6+1){
                    ++seen6;
                    std::printf("Streets step=%d t=%d:%d sites=%d metres=%.2f\n",seen6,w.seconds,w.tick,w.act.done,
                        std::sqrt(journeytest::distance2(fallen.positions[0],fallen.positions[1])));
                }
            }
            for(int i=0;i<count;++i)party.controls[i]=journeytest::walk(inspect(i),i,&fallen,0,streets);
            party.tick(mask);
        }
    }
    std::printf("ROUTE n=%d seed=%u normal=1 done=%d/%d seconds=%d sites=%d enemies=%d level=%d ending=%d position=%.1f,%.1f\n",
        count,seed,closed,playableActs(),w.seconds,w.act.done,w.nEnemies,w.level,w.route.ending,w.p.x,w.p.y);
    return closed==playableActs()&&(!streets||seen6==2);
}
}
int main(int argc,char** argv){
    std::setvbuf(stdout,nullptr,_IONBF,0);
    const unsigned seed=argc>1?unsigned(std::strtoul(argv[1],nullptr,10)):917;
    const int first=argc>2?std::atoi(argv[2]):1;
    const int last=argc>2?first:4;
    const bool edit=argc<=3||std::atoi(argv[3])!=0;
    if(first<1||last>4||!seed)return 3;
    if(argc>4){
        const int stage=std::atoi(argv[4]);
        if(stage<flight::PublishedChapterStage||stage>flight::ChapterEntries)return 3;
        flight::chapterStudyStage=stage;
    }
    const int scope=argc>5?std::atoi(argv[5]):0;
    if(scope<0||scope>2||(scope&&(first!=1||last!=1||edit)))return 3;
    const bool streets=argc>6&&std::atoi(argv[6])!=0;
    if(streets&&(scope||first!=2||last!=2))return 3;
    int successes=0;
    for(int i=first;i<=last;++i){
        const int result=check(i,seed,edit,scope,streets);
        if(result<0)return 2;
        successes+=result;
    }
    return successes==last-first+1?0:1;
}
