// The first terrain keeps the alpha.25 draw. Three disjoint hash domains
// ensure a new guardian does not move a path, an item or a later act.
static void personal(Run& to,const Run& from);
Itinerary itinerary(uint32_t seed,int chapter,int regions,int guardians){
    if(chapter<1||chapter>ActCount||regions<1||regions>3||guardians<1||guardians>3)return {};
    const auto key=seed^(uint32_t(chapter)*0x9e3779b9u);
    const int region=chapter==1&&regions==3?rolledCrossing(seed):1+int(scramble(key^0xdd940759u)%regions);
    const int guardian=1+int(scramble(key^0x51d7348du)%guardians);
    return {region,guardian,scramble(key^0xf1c6ce1du)};
}
uint32_t handToken(const Run& r){
    return uint32_t(handNumber(r.act))+(r.campaign.chapter>1?uint32_t(r.campaign.chapter-1)<<20:0u);
}
static int initialArt(const Run& r,int artId){
    for(int n=12;n<TraitCount;++n)if(seedArt(n)==artId&&r.talent(n))return 1;
    return 0;
}
Preparation prepare(const Run& r){
    Preparation plan{training(r),r.gear,r.imprint};
    plan.skills.rank=r.campaign.budget;plan.mastery=r.campaign.mastery;
    for(int i=0;i<Slots;++i)plan.copies[i]=r.campaign.copies[i];
    return plan;
}
Preparation prepare(const Profile& p,const Arsenal& a,int hero){
    if(hero<0||hero>=NPilots)return {};
    Preparation plan{training(p,hero),a.kit(hero),a.imprint(hero)};
    plan.mastery=uint32_t(lower(Ranks[MaxTraining-1],p.mastery[hero]));
    for(int i=0;i<Slots;++i){
        const int cell=a.equipped(hero,i);
        if(cell>=0)plan.copies[i]=a.wardrobe.items[cell].serial;
    }
    return plan;
}
bool admissible(const Run& r,const Preparation& p){
    if(!validTraining(p.skills)||p.skills.forge!=training(r).forge||
        p.skills.rank>r.campaign.budget||!valid(p.gear)||!p.imprint.sound(p.gear))return false;
    if(p.gear.blade!=r.gear.blade||p.gear.cloak!=r.gear.cloak)return false;
    for(int i=0;i<Slots;++i){
        if(!p.gear.pieces[i]&&p.copies[i])return false;
        if(p.gear.pieces[i]&&!p.copies[i]&&
            (r.campaign.copies[i]||p.gear.pieces[i]!=r.gear.pieces[i]))return false;
        for(int j=0;j<i;++j)if(p.copies[i]&&p.copies[i]==p.copies[j])return false;
    }
    return true;
}
static void noteChoice(Run& r,ChoiceEntry::Kind kind,int id,int rank,int source=-1){
    auto& c=r.campaign;
    if(!c.chapter||c.size>=Campaign::Capacity)return;
    if(kind==ChoiceEntry::Card&&classArt(id))++c.levels[id-NPerks];
    const int event=source<0?int(discovery(r.act)):source;
    c.journal[c.size++]={uint16_t(r.act.offered),uint8_t(id),uint8_t(rank),kind,uint8_t(16*c.chapter+event)};
}
static void openCampaign(Run& r,CampaignId id,int seats,const Preparation& plan){
    auto& c=r.campaign;c={};
    c.id=id;c.chapter=1;c.roster=uint8_t(seats);c.budget=uint8_t(plan.skills.rank);
    // Only the initial remainder is provided by the owner. Further points
    // come from host-simulated kills, never from a halt command.
    const auto floor=c.budget?uint32_t(Ranks[c.budget-1]):0u;
    const auto ceiling=c.budget<MaxTraining?uint32_t(Ranks[c.budget]-1):floor;
    c.mastery=higher(floor,lower(ceiling,plan.mastery));
    c.region=uint8_t(higher(1,crossing(r.act)));
    c.guardian=uint8_t(itinerary(r.seed,1,3,drawnVariants(1)).guardian);
    for(int i=0;i<Slots;++i)c.copies[i]=plan.copies[i];
}
void beginCampaign(Run& r,CampaignId id,const Preparation& plan,int study){
    if(r.act.active||!id.live()||!validTraining(plan.skills)||!valid(plan.gear)||!plan.imprint.sound(plan.gear))return;
    r.gear=plan.gear;r.imprint=plan.imprint;
    r.campaign.id=id;
    beginAct(r,0,study);
    openCampaign(r,id,1,plan);
}
void Team::enterCampaign(CampaignId id,int roster,const Preparation* plans,int study){
    if(world.act.active||!id.live()||!plans||roster<1||roster>15||!(roster&1))return;
    for(int i=0;i<4;++i)if(!validTraining(plans[i].skills)||!valid(plans[i].gear)||
       !plans[i].imprint.sound(plans[i].gear))return;
    for(int i=0;i<4;++i){
        heroes[i].gear=plans[i].gear;heroes[i].imprint=plans[i].imprint;
    }
    world.campaign.id=id;
    for(auto& participant:heroes)participant.campaign.id=id;
    enterAct(study);
    for(int i=0;i<4;++i)openCampaign(heroes[i],id,roster,plans[i]);
    world.campaign=heroes[0].campaign;
}
void importCampaign(Run& r,CampaignId id,int roster,int budget){
    if(!r.act.active||r.campaign.chapter||r.route.ending||!id.live())return;
    Preparation plan{training(r),r.gear,r.imprint};
    plan.skills.rank=higher(uint32_t(plan.skills.rank),uint32_t(lower(budget,MaxTraining)));
    openCampaign(r,id,roster,plan);
    auto& c=r.campaign;c.imported=1;c.guardian=1; // the only encounter present in the old save
    // The original file has no timestamps. Do not retroactively invent an
    // act, a level, or a source, and exclude ranks loaned by a talent.
    auto prior=[&](ChoiceEntry::Kind k,int key,int rank){
        c.journal[c.size++]={0,uint8_t(key),uint8_t(rank),k,0};
    };
    for(int i=0;i<CardCount;++i){
        int n=r.stack(i);
        if(classArt(i)){
            n=higher(0,n-initialArt(r,i-NPerks));
            c.levels[i-NPerks]=uint8_t(n);
        }
        if(n)prior(ChoiceEntry::Card,i,n);
    }
    for(int passive:r.resonance.passives)if(passive)prior(ChoiceEntry::Passive,passive,1);
    if(r.spec)prior(ChoiceEntry::Specialization,r.spec-1,1);
    if(r.path)prior(ChoiceEntry::EvolutionPath,r.path-1,1);
    if(r.pending)prior(ChoiceEntry::Oath,r.pending,1);
}
static void closeChapter(Run& h,const Run& scene){
    auto& c=h.campaign;
    for(int j=1;j<SiteCount;++j)if(h.loot.held(h.act)&(1<<j)){
        int slot=0;
        const auto item=expeditionPiece(h,j,slot);
        c.spoils[c.chapter-1][j-1]={item,uint8_t(slot)};
    }
    c.cleared=c.chapter;c.ready=0;
    c.purse[c.chapter-1]=scene.coins;
    if(&h!=&scene)count(c.purse[c.chapter-1],h.shards.collected);
    while(c.budget<MaxTraining&&c.mastery+uint32_t(scene.kills)>=uint32_t(Ranks[c.budget]))++c.budget;
    h.route.completed=c.chapter;h.route.ending=c.final()?1:0;
    h.level=scene.level;h.xp=scene.xp;h.need=scene.need;
    h.nShots=h.nZones=h.nEnemies=0;
    for(auto& n:h.act.live)n=0;
    h.queued=0;
}
static void settleSolo(Run& r){
    if(r.dead||r.campaign.halt()||r.route.ending||r.reward)return;
    draft(r);
    if(!r.reward&&r.act.offered==r.level&&!outstanding(r.act))closeChapter(r,r);
}
void Team::settleVictory(int mask){
    auto& w=world;
    if(!w.act.won()||!w.campaign.chapter||w.campaign.halt()||w.route.ending)return;
    bool waiting=false;
    for(int i=0;i<4;++i)if(w.campaign.roster&(1<<i)){
        auto& h=heroes[i];
        // A downed adventurer returns once when the encounter is won. This
        // cannot run again on opening the vault or withdrawing a ready vote.
        if(h.dead){h.dead=false;h.hp=h.maxHp*.4f;rescues[i]={};}
        dealPersonal(i);
        if(!(mask&(1<<i))){
            // Apply the council fallback only for absent seats. Preserve their
            // normal progression and never spend their account's resources.
            const int prior=connected;connected|=1<<i;
            for(int n=0;h.reward&&n<Campaign::Capacity;++n){
                const uint32_t token=handToken(h);
                const int slot=votes[i]>=0?votes[i]:int((h.seed+token+i)%options(i));
                if(!pick(i,token,slot,true))break;
            }
            connected=prior;
        }
        waiting|=h.reward||h.act.offered!=w.level||outstanding(h.act)!=0;
    }
    personal(w,heroes[0]);
    if(waiting)return;
    for(int i=0;i<4;++i){
        if(!(w.campaign.roster&(1<<i))){
            heroes[i].act.offered=w.level;heroes[i].reward=false;heroes[i].act.beat[0]=0;
        }
        closeChapter(heroes[i],w);
    }
    w.campaign=heroes[0].campaign;
    w.route.completed=w.campaign.chapter;w.route.ending=w.campaign.final()?1:0;
    w.nShots=w.nZones=w.nEnemies=w.queued=0;
    for(auto& n:w.act.live)n=0;
}
void settleAccount(Profile& owner,Run& hero){
    auto& c=hero.campaign;
    if(!c.halt()&&!c.final())return;
    count(owner.mastery[hero.pilot],hero.kills-c.paidKills);
    count(owner.coins,hero.coins-c.paidCoins);
    c.paidKills=hero.kills;c.paidCoins=hero.coins;
    c.budget=uint8_t(training(owner,hero.pilot).rank);
}
void previewPreparation(Run& r,const Preparation& plan){
    auto& c=r.campaign;
    if(c.copies[0]!=plan.copies[0]||r.gear.pieces[0]!=plan.gear.pieces[0])r.resonance.strikes=0;
    if(c.copies[2]!=plan.copies[2]||r.gear.pieces[2]!=plan.gear.pieces[2])r.resonance.rampart=0;
    r.gear=plan.gear;r.imprint=plan.imprint;
    for(int i=0;i<Slots;++i)c.copies[i]=plan.copies[i];
    r.talents=int(plan.skills.talents);
    for(int i=0;i<ClassCards;++i)
        r.artRank(i)=uint8_t(lower(MaxRank,int(c.levels[i])+initialArt(r,i)));
    r.maxHp=baseLife(r)+r.rankValue(47);
    r.hp=lower(r.hp,r.maxHp);
    r.shield=lower(r.shield,r.shieldCap());
    if(r.pilot==5)r.skill.active=lower(r.skill.active,float(4+r.art(10)));
}
static void nextChapter(Run& r,const Preparation& plan){
    auto& c=r.campaign;
    const auto oldSurvey=r.survey;
    const uint32_t oldLoot=r.loot.revision;
    const int used=r.act.beat[0]&Redrawn,shards=r.shards.collected;
    const int seat=r.act.seat;
    previewPreparation(r,plan);
    ++c.chapter;c.ready=0;c.pending={};
    const int pool=drawnVariants(c.chapter);
    const auto path=itinerary(r.seed,c.chapter,pool,pool);
    c.region=uint8_t(path.region);c.guardian=uint8_t(path.guardian);
    beginAct(r,seat,path.region);
    r.loot.revision=(oldLoot+1u)&PersonalLoot::RevisionMask;
    r.shards.collected=shards;
    for(int j=0;j<5;++j)r.survey.factor[j]=oldSurvey.factor[j];
    r.survey.enabled=oldSurvey.enabled;r.survey.revision=oldSurvey.revision;r.survey.actor=oldSurvey.actor;
    r.act.beat[0]=used;
    r.nEnemies=r.nZones=r.nShots=r.nFx=r.queued=r.waiting=r.stage=0;
    r.reward=r.premium=false;r.heat=0;r.gift=Normal;
    r.event=-1;r.waveTime=r.rest=r.eventTime=0;
    r.velocity={};r.dashTime=0;r.power.ticks=0;
    r.line.target=0;r.line.cursor=0;
    for(auto& point:r.line.nodes)point={};
    for(auto& wound:r.signature.wounds)wound={};
    r.signature.origin=r.signature.anchor=r.p;
    for(auto& pet:r.skill.minions)if(pet.life>0)pet.p=r.p;
}
bool leaveHalt(Run& r,const Preparation& plan,int available){
    if(!r.campaign.halt()||r.campaign.chapter>=available||r.reward||!admissible(r,plan))return false;
    nextChapter(r,plan);
    return true;
}
bool Team::confirmHalt(int seat,int chapter,const Preparation& plan,bool ready){
    auto& c=world.campaign;
    if(!c.halt()||chapter!=c.chapter||seat<0||seat>=4||!(c.roster&connected&(1<<seat)))return false;
    c.ready&=uint8_t(~(1<<seat));
    if(!ready)return true;
    auto& h=heroes[seat];
    if(!admissible(h,plan))return false;
    h.campaign.pending=plan;c.ready|=uint8_t(1<<seat);
    return true;
}
bool Team::depart(int mask,int available){
    const auto& c=world.campaign;
    if(!c.halt()||c.chapter>=available||!(mask&1)||(mask&~c.roster)||(mask&c.ready)!=mask)return false;
    for(int i=0;i<4;++i)if((mask&(1<<i))&&!admissible(heroes[i],heroes[i].campaign.pending))return false;
    const auto first=heroes[0].campaign.pending;
    for(int i=0;i<4;++i){
        auto& h=heroes[i];
        h.level=world.level;h.xp=world.xp;h.need=world.need;
        h.survey=world.survey;
        const auto plan=mask&(1<<i)?h.campaign.pending:prepare(h);
        nextChapter(h,plan);
        controls[i]={};votes[i]=-1;rescues[i]={};
    }
    nextChapter(world,first);
    world.campaign=heroes[0].campaign;
    current=answered=automatic=0;personal(world,heroes[0]);++turn;
    return true;
}
bool campaignSound(const Run& r){
    const auto& c=r.campaign;
    if(!c.chapter)return !c.id.live()&&!c.cleared&&!c.size;
    if(r.pilot<0||r.pilot>=NPilots||r.level<1||!(r.xp>=0&&r.xp<float(MaxCounter))||!(r.need>=1&&r.need<float(MaxCounter)))return false;
    if(!c.id.live()||!r.act.active||c.chapter>ActCount||c.cleared>c.chapter||
        c.cleared+1<c.chapter||c.region<1||c.region>3||c.guardian<1||c.guardian>3||
        c.paidKills<0||c.paidKills>r.kills||c.paidCoins<0||c.paidCoins>r.coins||
        c.mastery>uint32_t(Ranks[MaxTraining-1])||c.budget>MaxTraining||c.roster<1||c.roster>15||!(c.roster&1)||(c.ready&~c.roster)||
        (c.ready&&!c.halt())||c.imported>1||c.size>Campaign::Capacity||r.level>Campaign::Capacity-32||
        r.route.completed!=c.cleared||r.route.ending!=int(c.final())||
        (c.cleared==c.chapter&&(!r.act.won()||r.reward||outstanding(r.act)||r.act.offered!=r.level)))return false;
    if(r.act.terrain>=ProvinceBase&&(!usableProvince(r.act)||province(r.act)!=c.place()))return false;
    if(!admissible(r,prepare(r)))return false;
    for(int i=0;i<ActCount;++i){
        if(i<c.cleared&&(!(c.secured(i+1)&16)||c.purse[i]<0||c.purse[i]>MaxCounter||c.rewardAt(i+1)<0))return false;
        if(i>=c.cleared&&c.purse[i])return false;
        for(const auto item:c.spoils[i])if(item.piece&&(i>=c.cleared||item.index>=PieceCount||
            design(item.piece)!=gearHouseOf(item.index)||!validPiece(item.piece,gearSlotOf(item.index))))return false;
    }
    for(int n:c.levels)if(n>MaxRank)return false;
    for(int i=0;i<c.size;++i){
        const auto e=c.journal[i];
        if(e.level>r.level||e.chapter()>c.chapter||e.source()>4||!e.rank||
           (!e.chapter()&&(!c.imported||e.level))||(e.chapter()&&!e.level))return false;
        switch(e.kind){
        case ChoiceEntry::Card:if(e.id>=CardCount||e.rank>cardCap(e.id))return false;break;
        case ChoiceEntry::Passive:if(!e.id||e.id>=PassiveEnd)return false;break;
        case ChoiceEntry::Specialization:case ChoiceEntry::EvolutionPath:if(e.id>3)return false;break;
        case ChoiceEntry::Oath:if(!e.id||e.id>WindCount)return false;break;
        default:return false;
        }
    }
    return true;
}
