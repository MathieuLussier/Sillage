// A single playback clock for remote actors, enemies, shots and hazards.
// Only the movement of the local hero is predicted. No forecast deals damage.
struct Playback {
    using V=flight::V;
    State history[10];
    // Parallel to history, never serialized. Track observed lives on receipt
    // even when an interpolation cut or a ring overwrite discards the evidence.
    struct Lives {
        uint32 revision=0,newestStartFx=0;
        struct Start {uint32 revision,firstFx;} start[flight::MaxEnemies]{};
    } lives[10];
    uint32 receivedRevision=0,shownRevision=0;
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
        Lives next;
        next.revision=++receivedRevision;
        if(size){
            const int tailIndex=(head+size-1)%10;
            const auto& tail=history[tailIndex];
            // Same-tick updates, roster changes and time gaps may collapse
            // the ring. Match the actual predecessor before changing size.
            Slots<flight::MaxEnemies,256> slots;
            for(int i=0;i<s.run.nEnemies;++i){
                const auto& e=s.run.enemies[i];
                const int old=slots.find(i,tail.run.nEnemies,[&](int j){return tail.run.enemies[j].uid;},uint32(e.uid),
                    [&](int j){return sillage::contact::Life::of(tail.run.enemies[j]).matches(e);});
                next.start[i]=old<tail.run.nEnemies?lives[tailIndex].start[old]:Lives::Start{next.revision,tail.effectEnd};
                next.newestStartFx=FMath::Max(next.newestStartFx,next.start[i].firstFx);
            }
            const double gap=stamp(s)-stamp(tail);
            if(gap>0&&gap<.4)jitter+=.08*(FMath::Min(.15,FMath::Abs(now-arrival-gap))-jitter);
            if(s.run.route.choosing||s.run.route.ending||tail.run.route.choosing||(!s.run.act.active&&(s.run.reward||s.round!=tail.round||tail.run.reward))||s.run.wave!=tail.run.wave||s.run.vault.room!=tail.run.vault.room||
               gap<0||gap>.35||now-arrival>.45||s.online!=tail.online)size=0;
            else if(gap==0)--size;
        }else for(int i=0;i<s.run.nEnemies;++i)next.start[i]={next.revision,0}; // first state or new epoch
        if(!size){
            playAt=stamp(s)-.075;
            reset=true;
        }
        if(size==10){head=(head+1)%10;--size;}
        lives[(head+size)%10]=next;
        at(size++)=s;arrival=now;
    }
    static float length2(V v){return v.x*v.x+v.y*v.y;}
    static V sub(V a,V b){return {a.x-b.x,a.y-b.y};}
    static V add(V a,V b,float k){return {a.x+k*b.x,a.y+k*b.y};}
    static V mix(V a,V b,float t){return add(a,sub(b,a),t);}
    static V limit(V a,float r){return length2(a)>r*r?add({},a,r/FMath::Sqrt(length2(a))):a;}
    static V facing(V a,V b,float t){
        // A direction is not a velocity. Antiparallel unit vectors cancel
        // at half time. Keep the facing stable until the turn is committed.
        const V v=mix(a,b,t);
        const float n=length2(v);
        return n<.0001f?(t<.5f?a:b):add({},v,1/FMath::Sqrt(n));
    }
    // Fixed storage, no per-frame allocations. Build the index only when an
    // object has actually moved slots. Track numbers can wrap at 16384.
    template<int Capacity,int Buckets>
    struct Slots {
        static_assert((Buckets&(Buckets-1))==0&&Capacity<65535);
        uint16_t heads[Buckets],links[Capacity];
        bool built=false;
        template<class Id,class Match>
        int find(int index,int count,Id id,uint32 key,Match matches){
            if(index<count&&matches(index))return index;
            if(!built){
                for(auto& bucket:heads)bucket=0;
                for(int i=count;i-->0;){
                    auto& bucket=heads[uint32(id(i))&(Buckets-1)];
                    links[i]=bucket;bucket=uint16_t(i+1);
                }
                built=true;
            }
            for(int j=heads[key&(Buckets-1)];j;j=links[j-1])if(matches(j-1))return j-1;
            return count;
        }
    };
    static V travel(V a,V b,float t,float span){
        const float reach=span*46+.4f;
        return length2(sub(b,a))<=reach*reach?mix(a,b,t):a;
    }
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
            out.p=r.p;
            out.velocity=r.dashTime>0?add({},r.dashDir,42.f):r.velocity;
            reset=true;return;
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
    // During catch-up some contacts already queued for this draw may belong
    // to a previous life. Preserve the original events for numbers and sound.
    static void retireContacts(const flight::Run& r,const Lives& current,const flight::Run& out,
                               const uint32* sequence,bool* retired){
        Slots<flight::MaxEnemies,256> slots;
        for(int i=0;i<out.nFx;++i){
            const int uid=sillage::contact::victim(out.fx[i]);
            if(!uid||retired[i])continue;
            const int j=slots.find(0,r.nEnemies,[&](int k){return r.enemies[k].uid;},uint32(uid),
                [&](int k){return r.enemies[k].uid==uid;});
            // An absent victim's mark may finish at the recorded location.
            if(j<r.nEnemies)retired[i]=sequence[i]<current.start[j].firstFx;
        }
    }
    void render(const State& latest,sail::Cabin& c,flight::Run& out,uint32 seq,V axis,float dt,bool fresh,double now,
                sillage::contact::GuestContacts* contacts=nullptr){
        if(contacts)*contacts={};
        if(!size)return;
        const double target=stamp(latest)-FMath::Clamp(.065+2*jitter,.065,.145);
        playAt=FMath::Min(stamp(latest),playAt+dt*FMath::Clamp(1+5*(target-playAt),.84,1.12));
        const int oldest=head;
        while(size>1&&stamp(at(1))<=playAt){head=(head+1)%10;--size;}
        const auto& a=at(0);
        const auto& b=at(size>1?1:0);
        // Only a is visible. Emit each break once, including silent steps
        // where the clock catches up without receiving another packet.
        const auto& current=lives[head];
        if(contacts&&current.revision!=shownRevision)for(int i=0;i<a.run.nEnemies;++i){
            // Compare distances from this frame, including a counter wrap.
            if(current.revision-current.start[i].revision<current.revision-shownRevision)
                contacts->replaced[i]=contacts->hasReplacements=true;
        }
        shownRevision=current.revision;
        const float span=float(stamp(b)-stamp(a));
        const float t=span>0?FMath::Clamp(float(playAt-stamp(a))/span,0.f,1.f):0;
        out=a.run;
        // The hand is authoritative as of the latest ack. Never preview an
        // old card with a new round id while the scene is interpolating.
        if(latest.run.act.active){
            const auto& hand=latest.run;
            out.campaign=hand.campaign;out.act=hand.act;out.reward=hand.reward;out.gift=hand.gift;
            // origins is indexed by the enemy array, which still comes from a.
            for(int i=0;i<out.nEnemies;++i)out.act.origins[i]=a.run.act.origins[i];
            out.heat=hand.heat;out.premium=hand.premium;out.level=hand.level;
            // Keep the local reward and its visible consequences on the
            // same snapshot. Scene poses and enemy origins still interpolate.
            out.line=hand.line;out.resonance=hand.resonance;out.signature=hand.signature;
            out.rules=hand.rules;out.spec=hand.spec;out.path=hand.path;out.pending=hand.pending;
            out.hp=hand.hp;out.maxHp=hand.maxHp;out.shield=hand.shield;out.dead=hand.dead;
            out.coins=hand.coins;out.shards=hand.shards;out.loot=hand.loot;out.xp=hand.xp;out.need=hand.need;
            out.power.cooldown=hand.power.cooldown;out.skill.cooldown=hand.skill.cooldown;
            out.dashCD=hand.dashCD;out.dashMax=hand.dashMax;out.frenzy=hand.frenzy;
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
            // Presentation never anticipates a replacement or a new life.
            // A changed mask clears history in push(), but two snapshots can
            // also straddle an in-place roster change or a counter reset.
            if(p.pilot!=next.pilot||next.hp<=0||next.shots<p.shots||next.casts<p.casts||
               next.skill.uses<p.skill.uses)continue;
            const bool dash=p.dash>0||next.dash>0;
            // A dash starts and stops abruptly. Never bend a walking path
            // backwards with a 42 m/s endpoint tangent.
            const V halfway=dash?travel(p.p,next.p,t,span):curve(p.p,next.p,p.velocity,next.velocity,t,span);
            p.p=out.act.active&&length2(sub(p.p,next.p))<9?
                flight::walkRoom(out,p.p,halfway,.4f):halfway;
            for(int k=0;k<5;++k){
                auto& m=p.skill.minions[k];const auto& n=next.skill.minions[k];
                // A sacrifice can replace a 12 s soldier with a 4 s echo in
                // the same slot on one tick, even without an empty snapshot.
                // Never draw that soldier lunging across the entire map.
                const float reach=12.f*span+.035f;
                if(m.life>0&&n.life>0&&n.life<=m.life&&m.life-n.life<=span+.001f&&
                   length2(sub(n.p,m.p))<=reach*reach&&
                   (p.pilot!=8||p.casts==next.casts)){
                    const V position=mix(m.p,n.p,t);
                    m.p=out.act.active?flight::walkRoom(out,m.p,position,.3f):position;
                    m.dir=facing(m.dir,n.dir,t);
                    if(n.wait<=m.wait)m.wait=FMath::Lerp(m.wait,n.wait,t);
                }
            }
            if(p.shots==next.shots)p.reload=FMath::Lerp(p.reload,next.reload,t);
            if(!dash)p.velocity=mix(p.velocity,next.velocity,t);
            if(next.flash<p.flash)p.flash=FMath::Lerp(p.flash,next.flash,t);
            p.dir=facing(p.dir,next.dir,t);
            if(next.casts==p.casts&&next.ticks<p.ticks)
                p.ticks=FMath::RoundToInt(FMath::Lerp(float(p.ticks),float(next.ticks),t));
            if(next.dash<p.dash)p.dash=FMath::Lerp(p.dash,next.dash,t);
        }
        // The simulation swaps removed entries with the last in the array.
        // Match stable IDs, never interpolate a dead monster into its replacement.
        if(t>0){
            Slots<flight::MaxEnemies,256> foes;
            Slots<flight::MaxShots,1024> shots;
            const auto& future=lives[(head+1)%10];
            for(int i=0;i<out.nEnemies;++i){
                auto& e=out.enemies[i];
                const int j=foes.find(i,b.run.nEnemies,[&](int k){return b.run.enemies[k].uid;},uint32(e.uid),
                    [&](int k){
                        return current.start[i].revision==future.start[k].revision&&
                               sillage::contact::Life::of(e).matches(b.run.enemies[k]);
                    });
                if(j==b.run.nEnemies)continue;
                ++monsterBlends;
                const auto& n=b.run.enemies[j];
                // Enemy.vel holds knockback, not locomotion. Interpolating
                // with it as a tangent made every ordinary step stop at 20 Hz.
                const V halfway=travel(e.p,n.p,t,span);
                e.p=out.act.active?flight::walkRoom(out,e.p,halfway,.35f):halfway;
                const bool locked=flight::drawnBows(out.act,e)||(e.type==5&&e.warn>0&&!e.breed);
                if(!locked)e.dir=facing(e.dir,n.dir,t);
                e.age=FMath::Lerp(e.age,n.age,t);
                // Decay clocks only within the same action. New attacks and
                // hits must wait for the host frame carrying their effects.
                if(n.action==e.action&&n.clock<=e.clock)e.clock=FMath::Lerp(e.clock,n.clock,t);
                if(n.warn<=e.warn)e.warn=FMath::Lerp(e.warn,n.warn,t);
                if(n.rush<=e.rush)e.rush=FMath::Lerp(e.rush,n.rush,t);
                if(n.flash<=e.flash)e.flash=FMath::Lerp(e.flash,n.flash,t);
            }
            for(int i=0;i<out.nShots;++i){
                auto& shot=out.shots[i];
                auto matches=[&](int j){
                    const auto& n=b.run.shots[j];
                    return n.track==shot.track&&n.owner==shot.owner&&n.source==shot.source&&n.hostile==shot.hostile&&
                        n.life<=shot.life&&shot.life-n.life<=span+.01f&&length2(sub(n.p,shot.p))<60;
                };
                const int j=shots.find(i,b.run.nShots,[&](int k){return uint32(b.run.shots[k].track);},shot.track,matches);
                if(j<b.run.nShots)shot.p=mix(shot.p,b.run.shots[j].p,t);
                else shot.p=add(shot.p,shot.vel,t*span*(shot.hostile&&out.event==7?.43f:1.f));
            }
            for(int i=0;i<out.nZones;++i){
                auto& z=out.zones[i];
                for(int j=0;j<b.run.nZones;++j){
                    const auto& n=b.run.zones[j];
                    if(z.kind==n.kind&&z.source==n.source&&z.r==n.r&&z.time>=n.time&&z.total==n.total&&
                       length2(sub(z.a,n.a))<.0001f&&length2(sub(z.b,n.b))<.0001f){
                        z.time=FMath::Lerp(z.time,n.time,t);break;
                    }
                }
            }
        }
        // A slow display frame can cross several received snapshots. Consume
        // their overlapping effect windows in order, with the same bounded
        // priority policy as the host. Do not show future events from b.
        out.nFx=0;
        const uint32 firstUnplayed=played;
        uint32 sequence[flight::MaxFx];
        for(int cursor=oldest;;cursor=(cursor+1)%10){
            const auto& frame=history[cursor];
            const uint32 start=frame.effectEnd-uint32(frame.run.nFx);
            for(uint32 seqFx=FMath::Max(played,start);seqFx<frame.effectEnd;++seqFx){
                // Skip foreign fly-ins without shifting the shared event sequence.
                const auto& fx=frame.run.fx[seqFx-start];
                if(fx.kind==flight::ShardGain&&int(fx.owner)!=c.seat)continue;
                // Impacts append or are refused at capacity (rank zero).
                if(contacts&&out.nFx<flight::MaxFx)sequence[out.nFx]=seqFx;
                flight::queueFx(out.fx,out.nFx,fx);
            }
            // Usually every pending event is newer than every visible birth.
            if(contacts&&out.nFx&&firstUnplayed<lives[cursor].newestStartFx)
                retireContacts(frame.run,lives[cursor],out,sequence,contacts->retired);
            played=FMath::Max(played,frame.effectEnd);
            if(cursor==head)break;
        }
        // A higher priority event may have evicted an old rank-zero impact.
        if(contacts&&out.nFx==flight::MaxFx)for(int i=0;i<out.nFx;++i)
            if(contacts->retired[i]&&!sillage::contact::impact(out.fx[i]))contacts->retired[i]=false;
        predict(latest,out,seq,axis,dt,fresh,now);
        c.party[c.seat].pose.p=out.p;
        c.party[c.seat].pose.velocity=out.velocity;
    }
};
