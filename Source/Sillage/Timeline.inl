// A single playback clock for remote actors, enemies, shots and hazards.
// Only the movement of the local hero is predicted. No forecast deals damage.
struct Playback {
    using V=flight::V;
    State history[10];
    int head=0,size=0;
    double playAt=0,arrival=0,jitter=0;
    uint32 played=0,blended=0,monsterBlends=0;
    struct Move{uint32 seq;V axis;float dt;};
    Move moves[48]{};
    uint32 last=0;
    V correction{},previous{};
    bool reset=true;
    static double stamp(const State& s){return s.run.seconds+s.run.tick/60.0;}
    State& at(int i){return history[(head+i)%10];}
    void push(const State& s,double now){
        if(!s.playing)return;
        if(size){
            const auto& tail=at(size-1);
            const double gap=stamp(s)-stamp(tail);
            if(gap>0&&gap<.4)jitter+=.08*(FMath::Min(.15,FMath::Abs(now-arrival-gap))-jitter);
            if(s.run.route.choosing||s.run.route.ending||tail.run.route.choosing||(!s.run.act.active&&(s.run.reward||s.round!=tail.round||tail.run.reward))||s.run.wave!=tail.run.wave||s.run.vault.room!=tail.run.vault.room||
               gap<0||gap>.35||now-arrival>.45||s.online!=tail.online)size=0;
            else if(gap==0)--size;
        }
        if(!size){
            playAt=stamp(s)-.075;
            reset=true;
        }
        if(size==10){head=(head+1)%10;--size;}
        at(size++)=s;arrival=now;
    }
    static float length2(V v){return v.x*v.x+v.y*v.y;}
    static V sub(V a,V b){return {a.x-b.x,a.y-b.y};}
    static V add(V a,V b,float k){return {a.x+k*b.x,a.y+k*b.y};}
    static V mix(V a,V b,float t){return add(a,sub(b,a),t);}
    static V limit(V a,float r){return length2(a)>r*r?add({},a,r/FMath::Sqrt(length2(a))):a;}
    static V curve(V a,V b,V v,V w,float t,float span){
        // Hermite tangents are clamped during abrupt stops. Never sweep teleports.
        float dist=FMath::Sqrt(length2(sub(a,b)));
        if(dist>span*46+.4f)return a;
        if(dist<.001f||dist>span*16)return mix(a,b,t);
        float k=2*dist/span;
        auto p=mix(a,b,t*t*(3-2*t));
        return add(add(p,limit(v,k),span*t*(1-t)*(1-t)),limit(w,k),-span*t*t*(1-t));
    }
    void predict(const State& s,flight::Run& out,uint32 seq,V axis,float dt,bool fresh,double now){
        const auto& r=s.run;
        if(r.dead||(r.reward&&!r.act.active)||now-arrival>.23||r.dashTime>0){
            out.p=r.p;reset=true;return;
        }
        if(reset){last=0;correction={};previous=r.p;}
        if(dt>0)moves[last++%48]={seq,axis,dt};
        // Replay a bounded window of unacknowledged input from the confirmed position.
        V pos=r.p,v=r.velocity;
        float budget=.145f,carry=0;
        uint32 begin=last>48?last-48:0;
        for(uint32 i=last;i>begin;--i){
            auto& m=moves[(i-1)%48];
            if(m.seq<=s.ack||m.dt>budget){begin=i;break;}
            budget-=m.dt;
        }
        const float speed=flight::stride(r);
        for(uint32 i=begin;i<last;++i){
            auto& m=moves[i%48];
            carry+=m.dt;
            while(carry>=flight::Dt){
                v=mix(v,add({},limit(m.axis,1),speed),.35f);
                pos=flight::walkRoom(r,pos,add(pos,v,flight::Dt),.4f);
                carry-=flight::Dt;
            }
        }
        pos=flight::walkRoom(r,pos,add(pos,v,carry),.4f);
        if(fresh&&!reset){
            V diff=sub(add(previous,v,dt),pos);
            correction=length2(diff)<3.f?diff:V{};
        }
        correction=add({},correction,FMath::Exp(-dt*21.f));
        previous=out.p=flight::walkRoom(r,pos,add(pos,correction,1),.4f);
        out.velocity=v;reset=false;
    }
    void render(const State& latest,sail::Cabin& c,flight::Run& out,uint32 seq,V axis,float dt,bool fresh,double now){
        if(!size)return;
        const double target=stamp(latest)-FMath::Clamp(.065+2*jitter,.065,.145);
        playAt=FMath::Min(stamp(latest),playAt+dt*FMath::Clamp(1+5*(target-playAt),.84,1.12));
        while(size>1&&stamp(at(1))<=playAt){head=(head+1)%10;--size;}
        const auto& a=at(0);
        const auto& b=at(size>1?1:0);
        const float span=float(stamp(b)-stamp(a));
        const float t=span>0?FMath::Clamp(float(playAt-stamp(a))/span,0.f,1.f):0;
        out=a.run;
        // The hand is authoritative as of the latest ack. Never preview an
        // old card with a new round id while the scene is interpolating.
        if(latest.run.act.active){
            const auto& hand=latest.run;
            out.act=hand.act;out.reward=hand.reward;out.gift=hand.gift;
            // origins is indexed by the enemy array, which still comes from a.
            for(int i=0;i<out.nEnemies;++i)out.act.origins[i]=a.run.act.origins[i];
            out.heat=hand.heat;out.premium=hand.premium;out.level=hand.level;
            out.line=hand.line;out.resonance=hand.resonance;
            for(int i=0;i<3;++i)out.choice[i]=hand.choice[i];
            for(int i=0;i<flight::NPerks;++i)out.perks[i]=hand.perks[i];
        }
        if(t>0)++blended;
        for(int i=0;i<4;++i){
            auto& p=c.party[i].pose;
            p=a.members[i].pose;
            if(i==c.seat){p=latest.members[i].pose;continue;}
            if(t<=0||p.hp<=0)continue;
            const auto& next=b.members[i].pose;
            const V halfway=curve(p.p,next.p,p.velocity,next.velocity,t,span);
            p.p=out.act.active&&length2(sub(p.p,next.p))<9?
                flight::walkRoom(out,p.p,halfway,.4f):halfway;
            for(int k=0;k<5;++k){
                auto& m=p.skill.minions[k];const auto& n=next.skill.minions[k];
                if(m.life>0&&n.life>0&&n.life<=m.life){
                    m.p=mix(m.p,n.p,t);m.dir=mix(m.dir,n.dir,t);
                    if(n.wait<=m.wait)m.wait=FMath::Lerp(m.wait,n.wait,t);
                }
            }
            if(p.shots==next.shots)p.reload=FMath::Lerp(p.reload,next.reload,t);
            p.velocity=mix(p.velocity,next.velocity,t);
            p.dir=mix(p.dir,next.dir,t);
            if(next.casts==p.casts&&next.ticks<p.ticks)
                p.ticks=FMath::RoundToInt(FMath::Lerp(float(p.ticks),float(next.ticks),t));
            if(next.dash<p.dash)p.dash=FMath::Lerp(p.dash,next.dash,t);
        }
        // The simulation swaps removed entries with the last in the array.
        // Match stable IDs, never interpolate a dead monster into its replacement.
        if(t>0){
            for(int i=0;i<out.nEnemies;++i){
                auto& e=out.enemies[i];
                int j=i;
                if(j>=b.run.nEnemies||b.run.enemies[j].uid!=e.uid)
                    for(j=0;j<b.run.nEnemies&&b.run.enemies[j].uid!=e.uid;++j){}
                if(j==b.run.nEnemies)continue;
                ++monsterBlends;
                const auto& n=b.run.enemies[j];
                const V halfway=curve(e.p,n.p,e.vel,n.vel,t,span);
                e.p=out.act.active?flight::walkRoom(out,e.p,halfway,.35f):halfway;
                e.dir=mix(e.dir,n.dir,t);
                e.age=FMath::Lerp(e.age,n.age,t);
                if(n.warn<=e.warn)e.warn=FMath::Lerp(e.warn,n.warn,t);
            }
            for(int i=0;i<out.nShots;++i){
                auto& shot=out.shots[i];
                auto matches=[&](int j){
                    const auto& n=b.run.shots[j];
                    return n.track==shot.track&&n.owner==shot.owner&&n.source==shot.source&&n.hostile==shot.hostile&&
                        n.life<=shot.life&&shot.life-n.life<=span+.01f&&length2(sub(n.p,shot.p))<60;
                };
                int j=i;
                if(j>=b.run.nShots||!matches(j))for(j=0;j<b.run.nShots&&!matches(j);++j){}
                if(j<b.run.nShots)shot.p=mix(shot.p,b.run.shots[j].p,t);
                else shot.p=add(shot.p,shot.vel,t*span*(shot.hostile&&out.event==7?.43f:1.f));
            }
            for(int i=0;i<out.nZones;++i){
                auto& z=out.zones[i];
                for(int j=0;j<b.run.nZones;++j){
                    const auto& n=b.run.zones[j];
                    if(z.kind==n.kind&&z.time>=n.time&&z.total==n.total&&length2(sub(z.a,n.a))<.0001f){
                        z.time=FMath::Lerp(z.time,n.time,t);break;
                    }
                }
            }
        }
        // A rolling effect window repairs missed frames. Play each sequence once.
        const uint32 start=a.effectEnd-uint32(a.run.nFx);
        int skip=int(FMath::Min(uint32(a.run.nFx),played>start?played-start:0u));
        out.nFx-=skip;
        if(skip&&out.nFx)FMemory::Memmove(out.fx,out.fx+skip,out.nFx*sizeof(out.fx[0]));
        played=FMath::Max(played,a.effectEnd);
        predict(latest,out,seq,axis,dt,fresh,now);
        c.party[c.seat].pose.velocity=out.velocity;
    }
};
