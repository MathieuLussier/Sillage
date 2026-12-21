// Commands are complete, repeated input samples. Edge counters make a
// retransmitted dodge or spell idempotent. No position or damage from clients.
void mark(int seat,flight::V p,double now){
    if(now-lastPing[seat]<1.25||p.x*p.x+p.y*p.y>57600)return;
    lastPing[seat]=now;
    state.marker=p;state.pingOwner=seat;state.pingTime=3.5f;
}
void command(const Endpoint& source,const Header& h,Command c,double now){
    if(c.halt>76||(c.halt&7)>4||c.mastery>uint32(flight::Ranks[flight::MaxTraining-1])||!c.practice.valid()||c.charm<0||c.charm>flight::TrophyCount||!c.id.IsValid()||!validName(c.name)||c.pilot<0||c.pilot>=flight::NPilots||!flight::valid(c.gear)||!c.imprint.sound(c.gear)||!flight::validTraining(c.kit)||!point(c.marker)||c.latency<0||c.latency>10000||!point(c.move)||!point(c.target))return;
    const int64 utc=FDateTime::UtcNow().ToUnixTimestamp();
    if(c.utc<utc-120||c.utc>utc+120){send(source,Clock);return;}
    int freeSeat=-1,seat=-1;
    for(int i=1;i<4;++i){
        if(source.uid&&peers[i].endpoint.uid==source.uid&&peers[i].cmd.id!=c.id)return;
        if(peers[i].cmd.id==c.id)seat=i;
        if(!peers[i].cmd.id.IsValid()&&freeSeat<0)freeSeat=i;
    }
    if(restore){
        seat=-1;
        for(int i=1;i<4;++i)if((restore->roster&(1<<i))&&restore->ids[i]==c.id&&
            restore->users[i]==CompanySave::identity(source.uid))seat=i;
        if(seat<0){send(source,Reserved);return;}
        c.pilot=restore->team.heroes[seat].pilot;
    }
    if(source.route.IsValid()&&source.route!=directory.ticket&&
       (seat<0||peers[seat].endpoint.route!=source.route||peers[seat].endpoint.uid!=source.uid))return;
    if(seat<0){
        if(h.kind==Left)return;
        if(freeSeat<0||playing){send(source,freeSeat<0?Full:Started);return;}
        seat=freeSeat;
    }
    auto& m=peers[seat];
    if(playing){
        if(!(state.roster&(1<<seat))||owners[seat]!=CompanySave::identity(source.uid))return;
    }else if(m.cmd.id.IsValid()&&m.endpoint.uid!=source.uid)return;
    if((mask&(1<<seat))&&m.endpoint==source&&h.seq<=m.seq)return;
    if(h.kind==Left){
        mask&=~(1<<seat);
        if(!playing)m=Member{};
        else{m.seq=h.seq;team.world.campaign.ready&=uint8(~(1<<seat));}
        return;
    }
    if(playing){
        if(c.epoch!=state.epoch){
            c.round=0;c.flags=0;c.move={};c.halt=0;
        }
        if(team.world.act.active||deadline>now){
            if(team.world.route.choosing)team.vote(seat,c.round,c.choice);
            else council.submit(team,seat,c.round,c.choice,(c.flags&32)!=0,now);
        }
        auto& in=team.controls[seat];
        in.revive=(c.flags&8)!=0;
        in.move=c.move;in.target=c.target;in.hasTarget=(c.flags&2)!=0;in.manual=(c.flags&4)!=0;
        const auto p=team.heroes[seat].p;
        in.aim={c.target.x-p.x,c.target.y-p.y};
        if((mask&(1<<seat))&&c.epoch==state.epoch&&m.cmd.epoch==c.epoch){
            if(c.tuneSerial!=m.cmd.tuneSerial)Tune(seat,c.tuneAction,now);
            if(c.ping!=m.cmd.ping)mark(seat,c.marker,now);
            if(c.lootOrder&&c.lootOrder!=m.cmd.lootOrder)team.moveLoot(seat,c.lootOrder);
            in.skill|=c.skill!=m.cmd.skill;
            in.cast|=c.cast!=m.cmd.cast;
            in.dash|=c.dash!=m.cmd.dash;
        }
        // A returning player may have edited their profile. Keep the current
        // run intact, and accept a new loadout only with a vote for a new run.
        const auto& stop=team.world.campaign;
        const bool voting=stop.halt()&&(c.halt&7u)==stop.chapter&&c.pilot==m.cmd.pilot;
        if(!voting&&(!state.finished||!(c.flags&16)||c.pilot!=m.cmd.pilot)){
            c.halt&=~15u;
            c.gear=m.cmd.gear;c.imprint=m.cmd.imprint;c.kit=m.cmd.kit;c.charm=m.cmd.charm;
        }
        c.pilot=m.cmd.pilot;FMemory::Memcpy(c.name,m.cmd.name,sizeof(c.name));
    }
    if(!playing&&c.rulesRevision!=state.rulesRevision)c.flags&=~1;
    m.cmd=c;m.endpoint=source;m.last=now;m.seq=h.seq;
    mask|=1<<seat;
}
void receive(double now){
    for(int packet=0;packet<160;++packet){
        uint8 buf[EOS_P2P_MAX_PACKET_SIZE];
        Endpoint from;
        uint32 n=0;
        EOS_P2P_SocketId sock{};
        if(udp){
            if(!udp->HasPendingData(n))break;
            from.address=sockets->CreateInternetAddr();
            int32 size=0;
            if(!udp->RecvFrom(buf,sizeof(buf),size,*from.address))break;
            n=uint32(size);
        }else{
            EOS_P2P_ReceivePacketOptions opts{EOS_P2P_RECEIVEPACKET_API_LATEST,user,sizeof(buf),nullptr};
            uint8 port=0;
            if(EOS_P2P_ReceivePacket(p2p,&opts,&from.uid,&sock,&port,buf,&n)!=EOS_EResult::EOS_Success)break;
            if(port)continue;
        }
        if(n<sizeof(Header))continue;
        Header h;FMemory::Memcpy(&h,buf,sizeof(h));
        if(h.marker!=0x53474C45||!h.room.IsValid())continue;
        if(!udp&&FCStringAnsi::Strcmp(sock.SocketName,TCHAR_TO_ANSI(*h.room.ToString().Left(30))))continue;
        if(h.room!=room){
            if(!server||udp)continue;
            from.route=h.room;
        }
        const uint8* data=buf+sizeof(h);
        n-=sizeof(h);
        if(server){
            if(h.kind!=Input&&h.kind!=Left)continue;
            if(h.version!=Version){send(from,Incompatible);continue;}
            if(n!=sizeof(Command))continue;
            Command c;
            FMemory::Memcpy(&c,data,n);
            command(from,h,c,now);
        }else if(host==from){
            if(h.version!=Version||h.kind==Incompatible)fail(TEXT("Different versions. Use the same ZIP."),TEXT("Versions différentes. Utilisez le même ZIP."));
            else if(h.kind==Full)fail(TEXT("Party full (4/4)."),TEXT("Groupe complet (4/4)."));
            else if(h.kind==Reserved)fail(TEXT("Checkpoint reserved for the original group."),TEXT("Reprise réservée au groupe d’origine."));
            else if(h.kind==Started)fail(TEXT("Battle already started."),TEXT("Combat déjà commencé."));
            else if(h.kind==Clock)fail(TEXT("Clocks differ by over 2 min. Sync Windows clocks."),TEXT("Décalage supérieur à 2 min. Synchronisez les horloges Windows."));
            else if(h.kind==Closed)fail(TEXT("Host left."),TEXT("L’hôte est parti."));
            else if(h.kind==Defeat)fail(TEXT("Party defeated."),TEXT("Groupe vaincu."));
            if(!problem.IsEmpty())break;
            if(h.kind!=Frame||h.seq<=received||!h.bytes||h.bytes>MaxBytes)continue;
            const bool parity=h.offset==MAX_uint32;
            if(parity?(n!=PayloadBytes||h.bytes<=2*PayloadBytes):
               (h.offset>=h.bytes||h.offset%PayloadBytes||n!=FMath::Min<uint32>(PayloadBytes,h.bytes-h.offset)))continue;
            auto& a=chunks[h.seq%4];
            if(a.seq>h.seq)continue;
            if(h.seq!=a.seq){a.bits=0;a.seq=h.seq;a.size=h.bytes;a.redundant=false;}
            if(a.size!=h.bytes)continue;
            if(parity){
                FMemory::Memcpy(a.parity,data,PayloadBytes);a.redundant=true;
            }else{
                FMemory::Memcpy(a.data+h.offset,data,n);
                a.bits|=1ull<<(h.offset/PayloadBytes);
            }
            const uint64 missing=((1ull<<((a.size+PayloadBytes-1)/PayloadBytes))-1)&~a.bits;
            if(missing){
                if(!a.redundant||(missing&(missing-1)))continue;
                const uint32 lost=FMath::CountTrailingZeros64(missing)*PayloadBytes;
                for(uint32 pos=0;pos<a.size;pos+=PayloadBytes)if(pos!=lost)
                    for(uint32 j=0;j<FMath::Min<uint32>(PayloadBytes,a.size-pos);++j)a.parity[j]^=a.data[pos+j];
                FMemory::Memcpy(a.data+lost,a.parity,FMath::Min<uint32>(PayloadBytes,a.size-lost));
                ++repaired;
            }
            State tmp;
            if(!FCompression::UncompressMemory(NAME_Zlib,&tmp,sizeof(tmp),a.data,h.bytes)||!validState(tmp))continue;
            if((playing&&!tmp.playing)||tmp.epoch<state.epoch||(received&&tmp.session!=state.session&&tmp.epoch==state.epoch))continue;
            if(tmp.epoch!=state.epoch){
                playback.size=0;playback.played=0;mine.round=0;mine.choice=-1;
            }
            if(tmp.packet&&lastPacket&&tmp.packet>lastPacket){
                auto gap=tmp.packet-lastPacket;
                lossRate=.94f*lossRate+.06f*(1.f-1.f/gap);
            }
            lastPacket=tmp.packet;
            playback.push(tmp,now);
            received=h.seq;state=tmp;lastFrame=now;playing=tmp.playing!=0;
        }
    }
}
void populate(){
    state.votes[0]=state.votes[1]=state.votes[2]=0;
    for(int i=0;i<4;++i){
        state.scores[i]=team.scores[i];state.rescues[i]=team.rescues[i];
        if(team.world.route.choosing&&team.votes[i]>=0&&team.votes[i]<3)++state.votes[team.votes[i]];
    }
    state.visible=directory.listed?1:0;
    state.online=mask;state.playing=int(playing);
    state.participants=0;state.answered=team.answered;state.automatic=team.automatic;
    state.round=team.world.act.active?flight::handToken(team.heroes[0]):team.turn;
    state.selected=state.round?team.votes[0]:-1;
    state.secondsLeft=deadline>0?FMath::Clamp(FMath::CeilToInt(deadline-FPlatformTime::Seconds()),0,flight::PickSeconds):0;
    if(playing&&team.world.act.active){
        const int waiting=flight::waitingSeats(team,mask);
        state.participants=waiting;state.answered=council.ready&waiting;
        state.secondsLeft=waiting&&council.end?FMath::Clamp(FMath::CeilToInt(council.end-FPlatformTime::Seconds()),1,flight::PickSeconds):0;
    }
    for(int i=0;i<4;++i){
        auto& h=state.members[i];
        auto& c=peers[i].cmd;
        FMemory::Memcpy(h.name,c.name,sizeof(c.name));h.pilot=c.pilot;h.ready=c.flags&1;
        if(!playing){
            const auto& v=peers[i].visitor;
            const auto& practice=c.practice;
            h.pose={};
            h.pose.p=v.p;h.pose.dir=v.dir;h.pose.velocity=v.v;h.pose.gear=c.gear;h.pose.pilot=c.pilot;
            h.pose.shots=practice.swings;h.pose.casts=practice.casts;h.pose.skill.uses=practice.techniques;
            h.pose.ticks=FMath::Min(int(practice.ticks),flight::Powers[c.pilot].ticks);
            h.pose.reload=practice.reload;h.pose.nextBeat=practice.nextBeat;h.pose.feast=practice.feast;
            if(practice.swings||practice.casts||practice.techniques){
                h.pose.focus=haven::sites[haven::Dummy];h.pose.radius=flight::Powers[c.pilot].radius;
                h.pose.dir={h.pose.focus.x-v.p.x,h.pose.focus.y-v.p.y};
            }
        }
        if(restore){
            const auto& saved=restore->team.heroes[i];
            h.charm=saved.charm;h.savedKit=flight::training(saved);h.pose.gear=saved.gear;
        }else if(playing){
            h.savedKit={};
            auto& hero=team.heroes[i];
            h.pose=sail::Avatar::read(hero,team.attacks[i],team.spells[i]);
        }
    }
}
flight::Fx effects[flight::MaxFx];
int queued=0,previousFx=0;
flight::Fx recent[flight::MaxFx]{};
uint32 totalFx=0;
void publish(){
    totalFx+=queued;state.effectEnd=totalFx;
    const int retain=FMath::Min(previousFx,flight::MaxFx-queued);
    for(int i=1;i<4;++i)if(mask&(1<<i)){
        state.seat=i;state.packet=++peers[i].frames;
        state.ack=peers[i].seq; // Also acknowledge the lobby's ready state.
        if(playing){
            state.round=team.world.act.active?flight::handToken(team.heroes[i]):team.turn;
            state.selected=state.round?team.votes[i]:-1;
            auto& r=state.run;
            team.view(i,r);
            r.nFx=retain+queued;
            FMemory::Memcpy(r.fx,recent+previousFx-retain,retain*sizeof(effects[0]));
            FMemory::Memcpy(r.fx+retain,effects,queued*sizeof(effects[0]));
            // Clear dormant storage before compression; do not transmit stale objects.
            auto wipe=[](auto& items,int count){
                FMemory::Memzero(static_cast<void*>(items+count),sizeof(items)-sizeof(items[0])*count);
            };
            wipe(r.enemies,r.nEnemies);wipe(r.shots,r.nShots);wipe(r.zones,r.nZones);wipe(r.fx,r.nFx);
        }else if(restore){
            // This field is otherwise unused in a waiting room. Only the
            // returning owner receives their saved inscription rolls.
            state.run.imprint=restore->team.heroes[i].imprint;
        }
        int32 length=MaxBytes;
        if(FCompression::CompressMemory(NAME_Zlib,packed,length,&state,sizeof(state),COMPRESS_BiasSpeed))
            send(peers[i].endpoint,Frame,packed,length);
    }
    if(restore)state.run.imprint=restore->team.heroes[0].imprint;
    previousFx=queued;
    FMemory::Memcpy(recent,effects,queued*sizeof(effects[0]));
    queued=0;
    state.seat=0;state.round=team.world.act.active?flight::handToken(team.heroes[0]):team.turn;
    state.selected=state.round?team.votes[0]:-1;
}
void simulate(double now,float dt,flight::Input input){
    for(int i=1;i<4;++i)if(mask&(1<<i)){
        if(now-peers[i].last>.28)team.controls[i]={};
        if(now-peers[i].last>4){
            mask&=~(1<<i);
            if(!playing)peers[i]=Member{};
        }
    }
    if(!playing){
        for(int i=0;i<4;++i)if(mask&(1<<i)){
            auto& peer=peers[i];
            peer.visitor.move(i,i&&now-peer.last>.25?flight::V{}:peer.cmd.move,dt);
        }
        return;
    }
    state.pingTime=FMath::Max(0.f,state.pingTime-dt);
    auto& stop=team.world.campaign;
    bool unpaid=false;
    if(stop.cleared)for(int i=0;i<4;++i)if(state.roster&(1<<i)){
        const auto& msg=peers[i].cmd;
        if((mask&(1<<i))&&msg.epoch==state.epoch&&int(msg.halt>>4)==stop.cleared&&acknowledged[i]<stop.cleared){
            acknowledged[i]=stop.cleared;
            if(state.finished)nextSave=0;
        }
        unpaid|=acknowledged[i]<stop.cleared;
    }
    if(state.finished){
        team.world.nFx=0;
        state.again=0;
        for(int i=0;i<4;++i)if((mask&(1<<i))&&peers[i].cmd.epoch==state.epoch&&(peers[i].cmd.flags&16))state.again|=1<<i;
        if(!unpaid&&mask>=3&&state.again==mask)launch();
        return;
    }
    if(stop.halt()){
        team.tick(mask); // Update membership only, no time elapses here.
        const int had=stop.ready;
        stop.ready&=uint8(mask);
        for(int i=0;i<4;++i)if(mask&(1<<i)){
            const auto& msg=peers[i].cmd;
            const bool ready=msg.epoch==state.epoch&&(msg.halt&7u)==stop.chapter&&
                (msg.halt&8u)&&msg.pilot==team.heroes[i].pilot&&acknowledged[i]==stop.chapter;
            team.confirmHalt(i,stop.chapter,msg.proposal(),ready);
        }
        if(had!=stop.ready)nextSend=nextSave=0;
        if((stop.ready&mask)==mask&&stop.chapter<flight::playableActs()){
            if(saving&&now>=nextSave){store();nextSave=now+5;}
            if(!writeFailed){
                // Persist the exact entry state before releasing anyone from the
                // halt. On failure keep the same seats, votes, map and epoch.
                TUniquePtr<flight::Team> prior;
                if(saving)prior=MakeUnique<flight::Team>(team);
                if(team.depart(mask)){
                    if(saving)store();
                    if(writeFailed){team=*prior;nextSave=now+5;acc=0;return;}
                    ++state.epoch;queued=previousFx=0;council={};nextSend=0;
                    state.pingTime=0;
                }
            }
        }
        acc=0;return;
    }
    if(council.hold(team,mask,now)){
        if(!council.end)nextSave=0;
        team.world.nFx=0;acc=0;return;
    }
    if(team.world.reward||team.world.route.choosing){
        team.world.nFx=0;
        for(auto& in:team.controls)in={};
        acc=0;
        if(now<deadline&&(team.answered&mask)!=mask)return;
        const bool skipFight=team.world.gift==flight::Caravan&&FParse::Param(FCommandLine::Get(),TEXT("SkyTest"))&&FParse::Param(FCommandLine::Get(),TEXT("FateTrial"));
        team.resolve();
        deadline=0;nextSend=0;
        if(skipFight){
            team.world.wave=4;team.world.route.completed=3;team.world.route.choosing=1;
            team.deal();deadline=now+flight::RoadSeconds;
        }
        return;
    }
    input.dash|=team.controls[0].dash;
    input.cast|=team.controls[0].cast;input.skill|=team.controls[0].skill;
    team.controls[0]=input;
    acc+=dt;
    team.world.nFx=0;
    flight::Fx frameEvents[flight::MaxFx];int frameCount=0;
    for(;acc>=flight::Dt;acc-=flight::Dt){
        const bool before=team.world.act.won();
        // Isolated reproduction of the hit observed at 16 s + 39 ticks.
        // Only the hit is staged. Death, assistance, rewards and the two
        // hands still go through the ordinary simulation and UDP snapshots.
        if(udp&&mask==3&&team.world.act.active&&team.world.seconds==16&&team.world.tick==38&&
           FParse::Param(FCommandLine::Get(),TEXT("SkyTest"))&&FParse::Param(FCommandLine::Get(),TEXT("FenTrial"))&&
           FParse::Param(FCommandLine::Get(),TEXT("FenRescue"))&&flight::encounterStage(team.world.act,0)==3&&
           !team.heroes[1].dead&&team.scores[0].rescues==0&&team.world.nZones<flight::MaxZones){
            auto& patient6=team.heroes[1];
            patient6.hp=1;patient6.shield=0;patient6.invuln=0;
            team.world.zones[team.world.nZones++]={patient6.p,{},.12f,.012f,.012f,flight::Mine,11};
        }
        team.tick(mask);
        if(team.world.act.won()!=before)nextSave=0;
        for(int j=0;j<team.world.nFx;++j){
            const auto& effect=team.world.fx[j];
            flight::queueFx(frameEvents,frameCount,effect);
            flight::queueFx(effects,queued,effect);
        }
        for(auto& in:team.controls)in.cast=in.dash=in.skill=false;
        if(stop.halt()){nextSave=nextSend=0;acc=flight::Dt;break;}
        if(council.hold(team,mask,now)){nextSave=nextSend=0;acc=flight::Dt;break;}
        if(team.world.route.ending){state.finished=1;nextSave=nextSend=0;acc=flight::Dt;break;}
        if(team.world.reward||team.world.route.choosing){
            deadline=now+(team.world.route.choosing?flight::RoadSeconds:flight::PickSeconds);nextSend=0;acc=flight::Dt;
            break;
        }
    }
    team.world.nFx=frameCount;
    FMemory::Memcpy(team.world.fx,frameEvents,frameCount*sizeof(effects[0]));
    bool alive=false;
    for(int i=0;i<4;++i)if((mask&(1<<i))&&!team.heroes[i].dead)alive=true;
    if(alive)endTime=0;
    else if(!endTime)endTime=now;
    else if(now-endTime>2){state.finished=1;nextSave=nextSend=0;}
}
