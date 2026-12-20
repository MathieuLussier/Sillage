// A hand that shows no difference before the next choice is not necessarily
// useless. Keep each option and its own rank-withdrawal witness running.
// These copies are never used in the main trial, even to choose a direction.
namespace Late {
static bool enabled=false;
struct Hand {
    int tick=0,level=0,ids[3]{},picked=0;
    bool automatic[3]{},pending=false;
};
static Hand hand;
static int checked[54]{};
enum Policy { Save, Continue, Exposure, Commands };
struct Result {
    int tick=0,picks=0;
    const char* observation="none";
};
static void open(const Run& source,int tick,int pick){
    assert(!hand.pending);
    if(source.gift!=Normal||overdrive(source))return;
    hand.tick=tick;
    hand.level=source.level;
    hand.picked=pick;
    for(int i=0;i<3;++i){
        hand.ids[i]=source.choice[i];
        hand.automatic[i]=freeScore(source,source.choice[i])>0;
    }
    hand.pending=true;
}
// Take only a later offer present in both hands. Never take another rank
// of the watched card. Keep a different choice stored if the hands diverge.
// A saturated hand may give a different final rank. Leave it untouched.
static bool common(Run& a,Run& b,Run& copy,int card){
    if(!a.reward||!b.reward||a.gift!=b.gift||overdrive(a)||overdrive(b))return false;
    for(int i=0;i<3;++i){
        const int next=a.choice[i];
        if(a.gift==Normal&&next==card)continue;
        for(int j=0;j<3;++j){
            if(b.choice[j]!=next)continue;
            if(a.gift==Caravan&&i!=j)continue;
            choose(a,i);choose(copy,i);choose(b,j);
            assert(!a.reward&&!b.reward&&!copy.reward);
            return true;
        }
    }
    return false;
}
static Result follow(const Offers::Option& q,int id,int tick,V last,bool automatic,Policy policy){
    static Run a,b,copy;
    a=q.selected;b=q.control;copy=a;
    const int rank=a.stack(id);
    assert(rank==b.stack(id)+1&&!Offers::difference(a,b));
    int picks=0;
    const auto compare=[&](){
        assert(a.stack(id)==rank&&b.stack(id)==rank-1);
        assert(!Offers::difference(a,copy)&&a.rng==copy.rng&&a.reward==copy.reward);
        return Offers::difference(a,b);
    };
    const bool passive=automatic&&policy!=Commands;
    const int starts=a.casts;
    const auto skills=a.skill.uses;
    for(int frame=tick;frame<60*960;++frame){
        if(a.dead||b.dead||a.route.ending||b.route.ending)return {frame,picks,"none"};
        if(policy==Continue&&a.reward&&common(a,b,copy,id)){
            ++picks;
            if(const char* delta=compare())return {frame,picks,delta};
        }
        Input in=autopilot(a);
        if(passive)in.cast=in.skill=in.dash=in.manual=false;
        if(!(frame%21))last=policy==Exposure&&a.hp>.45f*a.maxHp?in.move:footwork(a,in.move,last);
        in.move=last;
        step(a,in);step(copy,in);step(b,in);
        if(passive)assert(a.casts==starts&&a.skill.uses==skills&&!a.dashTime);
        if(const char* delta=compare())return {frame+1,picks,delta};
    }
    return {60*960,picks,"limit"};
}
static void close(int index,unsigned seed,int tick,V last){
    if(!hand.pending)return;
    hand.pending=false;
    if(Offers::effectsInHand)return;
    ++checked[index];
    const bool automatic=index%6==5;
    for(int i=0;i<3;++i){
        const auto& q=Offers::trial[i];
        assert(tick>hand.tick);
        assert(q.sample==&Offers::readings[index][hand.ids[i]]);
        // The offer must have been live for the entire original window.
        assert(q.selected.seconds==q.control.seconds&&q.selected.tick==q.control.tick);
        assert(q.selected.seconds*60+q.selected.tick==tick);
        assert(q.selected.reward||q.selected.dead||q.selected.route.ending);
        std::printf("LATE %d %d %u %d %d %d %d %d %d %d",index/6,index%6,seed,hand.level,
                    hand.tick,tick,i,hand.ids[i],int(hand.picked==i),int(hand.automatic[i]));
        for(Policy mode:{Save,Continue,Exposure,Commands}){
            if(!automatic&&mode==Commands)continue;
            const auto out=follow(q,hand.ids[i],tick,last,automatic,mode);
            std::printf(" %d %d %s",out.tick,out.picks,out.observation);
        }
        std::puts("");
    }
}
// Revisit a single hand from an unchanged seed. Intervene only before the
// next hand, at most once. Preserve the pilot's other buttons and timing.
// The alternate movement lasts just one 21-tick steering interval.
static int inspectAt=-1;
static bool inspected=false;
enum class Change { None, Dodge, Power, Technique, Left, Right, Toward };
static void inspect(int index,unsigned seed,int tick,V prior){
    assert(!inspected&&Offers::effectsInHand==0);
    inspected=true;
    for(int slot=0;slot<3;++slot){
        const auto& opt=Offers::trial[slot];
        assert(opt.id>=0&&opt.sample==&Offers::readings[index][opt.id]);
        for(auto action:{Change::None,Change::Dodge,Change::Power,Change::Technique,Change::Left,Change::Right,Change::Toward}){
            static Run a,b,copy;
            a=copy=opt.selected;b=opt.control;
            assert(!Offers::difference(a,b)&&a.stack(opt.id)==b.stack(opt.id)+1);
            const char* event=nullptr;
            int pressed=-1,now=tick;
            V steer=prior;
            while(now<60*960&&!a.reward&&!a.dead&&!a.route.ending){
                Input in=autopilot(a);
                if(index%6==5)in.cast=in.skill=in.dash=in.manual=false;
                if(now%21==0){
                    V planned=footwork(a,in.move,steer);
                    if(pressed<0&&action>=Change::Left&&guardianShot(a)<0){
                        V other=action==Change::Toward?in.move:rot(planned,action==Change::Left?-Tau/4:Tau/4);
                        if(len2(other-planned)>.01f){planned=other;pressed=now;}
                    }
                    steer=planned;
                }
                in.move=steer;
                bool hit=false;
                if(pressed<0&&guardianShot(a)<0){
                    if(action==Change::Dodge&&!in.dash&&!a.dashTime&&!a.dashCD)hit=in.dash=true;
                    if(action==Change::Power&&!in.cast&&!a.power.ticks&&!a.power.cooldown)hit=in.cast=true;
                    if(action==Change::Technique&&!in.skill&&!a.skill.cooldown)hit=in.skill=true;
                }
                const auto before=a.skill.uses;
                const int casts=a.casts;
                step(a,in);step(copy,in);step(b,in);
                if(hit){
                    assert((action==Change::Dodge&&a.dashTime>0)||
                           (action==Change::Power&&a.casts>casts)||
                           (action==Change::Technique&&a.skill.uses>before));
                    pressed=now;
                }
                ++now;
                assert(!Offers::difference(a,copy)&&a.rng==copy.rng&&a.reward==copy.reward);
                event=Offers::difference(a,b);
                if(event||b.reward||b.route.ending||b.dead)break;
            }
            assert(now>tick&&now<60*960);
            assert(!event||pressed>=0);
            std::printf("EARLY %d %u %d %d %d %d %d %d %s %s\n",index,seed,tick,slot,opt.id,int(action),pressed,
                        now,event?event:"none",a.dead?"dead":a.reward?"hand":a.route.ending?"end":"active");
        }
    }
}
static void check(){
    assert(!hand.pending);
    for(int index=0;index<54;++index)assert(checked[index]==Offers::differences[index][0]);
}
}
