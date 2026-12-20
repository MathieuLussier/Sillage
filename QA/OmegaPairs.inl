// Test actual pairs independently of the 54 plans. Hold the travel policy
// and the seeds fixed across edges. Require both differences AFTER the
// second acquisition. A lack of activation is recorded even in a victory.
// This is evidence of two uses, not a claim of a multiplicative bonus.
namespace PairStudy {
static int chooseSlot(int a,int b,int pref){
    if(r.gift!=Normal)return int(r.seed%3);
    auto score=[&](int id){
        const int art=id-NPerks;
        if(art==a||art==b)return (r.art(art)?4:10)+(art==pref);
        return int(classArt(id))+int(cardRole(r.pilot,id)==CardRole::Defense);
    };
    auto top=[&]{
        int slot=0;
        for(int j=1;j<3;++j)if(score(r.choice[j])>score(r.choice[slot]))slot=j;
        return slot;
    };
    int slot=top();
    if((!r.art(a)||!r.art(b))&&score(r.choice[slot])<10&&!redrawn(r.act)&&redraw(r,slot))slot=top();
    return slot;
}
static void measure(int h,int a,int b,int sample){
    const unsigned seed=48267+1549*sample;
    const int pref=sample%2?b:a;
    // Alternate direct exposure and cautious movement, without modifying
    // health, enemy attacks, hand composition or damage.
    const bool exposure=(sample/2)%2;
    start(r,{},seed,h);beginAct(r);
    Witness::clear({a,b,-1,-1});
    int frame=0,first=-1,acquired=-1,atLevel=0;
    V move{};
    for(;frame<960*60&&!r.dead&&!r.route.ending;++frame){
        if(r.reward){
            const int slot=chooseSlot(a,b,pref);
            choose(r,slot);
            assert(!r.reward);
            if(first<0&&(r.art(a)||r.art(b)))first=r.art(a)?a:b;
            if(r.art(a)&&r.art(b)){
                if(acquired<0){acquired=frame;atLevel=r.level;}
                Witness::begin(r);
                Witness::trial[2].tracking=false; // No alternate. Slot three is the unchanged control.
            }
        }
        Input in=autopilot(r);
        if(frame%21==0)move=exposure&&r.hp>.45f*r.maxHp?in.move:footwork(r,in.move,move);
        in.move=move;
        const int uses=int(r.skill.uses);
        const bool tribute=h==8&&a==10&&b==11&&acquired>=0;
        const int army=tribute?legionStatus(r).active:0;
        const float shield=r.shield;
        step(r,in);
        if(tribute&&int(r.skill.uses)>uses)
            std::printf("TRIBUTE %u %d %d %d %.3f %.3f %.3f %d %d\n",seed,frame,army,legionStatus(r).active,
                shield,r.shield,r.shieldCap(),r.art(11),int(legion(r).keep));
        if(acquired>=0)Witness::compare(r,in,frame);
        if(frame%101==0)assert(valid(r));
    }
    const auto& left=Witness::trial[0];
    const auto& right=Witness::trial[1];
    assert(valid(r)&&(r.dead||r.route.ending));
    assert(!left.observed||(acquired>=0&&left.observed>acquired));
    assert(!right.observed||(acquired>=0&&right.observed>acquired));
    std::printf("PAIR %d %d %d %u %d %d %d %d %d %d %d %d %s %d %s\n",
        h,a,b,seed,int(exposure),first,atLevel,acquired,frame,int(r.act.won()),r.kills,
        left.observed,left.channel?left.channel:"none",right.observed,right.channel?right.channel:"none");
}
static void study(int count){
    assert(count>0&&count<=300);
    for(int h=0;h<NPilots;++h)
        for(int a=0;a<ClassCards;++a)for(int b=a+1;b<ClassCards;++b)
            if(linkedArts(h,a,b)){
                for(int i=0;i<count;++i)measure(h,a,b,i);
                std::fflush(stdout);
            }
}
}
