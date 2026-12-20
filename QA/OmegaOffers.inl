// Look at every normal alternative on a real hand, including declined cards.
// Two isolated continuations take exactly the same inputs as the traveller.
// The second copy lacks only the new rank. End the comparison at the next
// level, death, end of act or first observable difference. No feedback to
// selection, AI, random draws or the reference run.
namespace Offers {
struct Reading {
    int eligible=0,appeared=0,reshown=0,picked=0,linked=0,usable=0;
    int trials=0,changed=0,automatic=0,withCore=0,linkedEffect=0,pickedEffect=0;
};
static Reading readings[54][CardCount];
struct Option {
    Run selected,control;
    int id=-1;
    Reading* sample=nullptr;
    bool linked=false,chosen=false;
};
static Option trial[3];
static bool enabled=false;
static int differences[54][4]{},effectsInHand=0;
static int hands[54]{},empty[54]{},multi[54]{},again[54]{},numPicks[54]{};
static void record(const Run& r,int index,const int* original,int pick){
    if(r.gift!=Normal||overdrive(r))return;
    ++hands[index];
    auto& data=readings[index];
    const bool refreshed=std::memcmp(original,r.choice,3*sizeof(int))!=0;
    again[index]+=refreshed;
    const int elementsHere=elements(r);
    for(int id=0;id<CardCount;++id)data[id].eligible+=readyForHand(r,r,id,elementsHere,0);
    int autonomous=0;
    for(int slot=0;slot<3;++slot){
        const int first=original[slot],id=r.choice[slot];
        assert(first>=0&&first<CardCount&&id>=0&&id<CardCount);
        auto& sample=data[id];
        ++data[first].appeared;
        if(refreshed&&id!=first)++sample.reshown;
        sample.picked+=slot==pick;
        numPicks[index]+=slot==pick;
        sample.linked+=connects(r,id);
        sample.usable+=freeScore(r,id)>0;
        autonomous+=freeScore(r,id)>0;
        assert(readyForHand(r,r,id,elementsHere,0));
        assert(readyForHand(r,r,first,elementsHere,0));
        assert(r.stack(id)<cardCap(id));
        assert(id!=r.choice[(slot+1)%3]);
    }
    empty[index]+=!autonomous;
    multi[index]+=autonomous>=2;
}
static const char* difference(const Run& a,const Run& b){
    if(a.maxHp!=b.maxHp)return "capacity";
    if(a.dead!=b.dead||a.invuln!=b.invuln||a.slow!=b.slow)return "defense";
    if(a.fire!=b.fire||a.dashTime!=b.dashTime)return "cadence";
    if(Witness::differs(a.p,b.p))return "movement";
    if(const auto* event=Witness::difference(a,b))return event;
    for(int i=0;i<a.nShots;++i){
        const auto& u=a.shots[i];
        const auto& v=b.shots[i];
        if(Witness::differs(u.vel,v.vel)||u.dmg!=v.dmg||u.r!=v.r||u.crit!=v.crit||
           u.pierce!=v.pierce||u.life!=v.life||u.hostile!=v.hostile)return "missile";
    }
    return nullptr;
}
static void observe(Option& q,int index,bool core){
    if(difference(q.selected,q.control)){
        ++q.sample->changed;
        q.sample->linkedEffect+=q.linked;
        q.sample->pickedEffect+=q.chosen;
        assert(effectsInHand<3);
        --differences[index][effectsInHand];
        ++differences[index][++effectsInHand];
        q.sample->automatic+=index%6==5;
        q.sample->withCore+=core;
        q.id=-1;
    }
}
static void begin(const Run& r,int index,int core,int pick){
    effectsInHand=0;
    if(r.gift==Normal&&!overdrive(r))++differences[index][0];
    for(int i=0;i<3;++i){
        auto& q=trial[i];
        const int id=r.choice[i];q.id=-1;
        if(r.gift!=Normal||overdrive(r))continue;
        q.linked=connects(r,id);
        q.chosen=pick==i;
        q.id=id;q.sample=&readings[index][id];++q.sample->trials;
        q.selected=r;
        choose(q.selected,i);
        assert(!q.selected.reward&&q.selected.stack(id)==r.stack(id)+1);
        q.control=q.selected;
        if(id<NPerks)--q.control.perks[id];
        else if(classArt(id))--q.control.artRank(id-NPerks);
        else q.control.rules.reserved[1]=r.rules.reserved[1];
        assert(q.control.stack(id)==r.stack(id));
        // Replay the old post-pick heal even for class arts. A new
        // Overheal conversion could already matter during the purchase.
        q.control.hp=r.hp;q.control.maxHp=r.maxHp;
        q.control.shield=r.shield;q.control.healing=r.healing;
        if(r.perks[54])heal(q.control,float(r.rankValue(54)));
        observe(q,index,r.art(core)>0);
    }
}
static void compare(Input input,int index,int core){
    for(auto& q:trial)if(q.id>=0){
        step(q.selected,input);step(q.control,input);
        observe(q,index,q.selected.art(core)>0);
        if(q.control.reward||q.selected.reward||q.selected.dead||q.control.dead||
            q.selected.route.ending||q.control.route.ending)q.id=-1;
    }
}
static void clear(){for(auto& q:trial)q.id=-1;}
static void report(){
    for(int i=0;i<54;++i){
        assert(hands[i]==numPicks[i]);
        std::printf("HANDS %d %d %d %d %d %d\n",i/6,i%6,hands[i],empty[i],multi[i],again[i]);
        const auto& counts=differences[i];
        assert(counts[0]>=0&&counts[1]>=0&&counts[2]>=0&&counts[3]>=0);
        assert(hands[i]==counts[0]+counts[1]+counts[2]+counts[3]);
        std::printf("RESULTS %d %d %d %d %d %d\n",i/6,i%6,counts[0],counts[1],counts[2],counts[3]);
        for(int id=0;id<CardCount;++id){
            auto& a=readings[i][id];
            if(!a.eligible&&!a.appeared&&!a.trials)continue;
            assert(a.changed<=a.trials&&a.automatic<=a.changed&&a.withCore<=a.changed);
            std::printf("CARD %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d\n",i/6,i%6,id,
                a.eligible,a.appeared,a.reshown,a.picked,a.linked,a.usable,a.trials,a.changed,a.automatic,a.withCore,a.linkedEffect,a.pickedEffect);
        }
    }
}
}
