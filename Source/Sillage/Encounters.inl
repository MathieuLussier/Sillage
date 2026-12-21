// Act I only. This state belongs to the expedition, never to a profile.
// The host advances one shared objective. A personal receipt is recorded
// before granting anything and survives reconnects via Team::view.
static void taleStage(Act& a,int slot,int stage,float seconds=0){
    const int shift=14+3*slot;
    a.beat[5]=(a.beat[5]&~(7<<shift))|(stage<<shift);
    encounterClock(a,slot)=seconds;
}
static bool taleCanUse(const Run& r,int seat,V at,bool interact,bool blood){
    if(group&&(!(group->connected&(1<<seat))||!group->controls[seat].revive))return false;
    if(!group&&!interact)return false;
    const auto& h=group&&seat!=group->current?group->heroes[seat]:r;
    if(h.dead||h.dashTime||len2(h.p-at)>sq(2.65f))return false;
    if(blood&&(h.hp<=12||len2(h.velocity)>.09f))return false;
    if(group)for(int j=0;j<4;++j)if(group->connected&(1<<j)){
        const auto& patient=j==group->current?r:group->heroes[j];
        if(patient.dead&&group->rescues[j].time>0&&len2(patient.p-h.p)<=sq(2.9f))return false;
    }
    return true;
}
static void talePrize(Run& r,V at,int flag,int kind,float radius,int owner=-1){
    const int initial=group?group->current:0;
    for(int seat=0;seat<(group?4:1);++seat){
        if((group&&!(group->connected&(1<<seat)))||(owner>=0&&owner!=seat))continue;
        auto& bag=group?group->heroes[seat].act:r.act;
        if(bag.beat[0]&flag)continue;
        const auto& h=group&&seat!=group->current?group->heroes[seat]:r;
        if(h.dead||len2(h.p-at)>sq(radius))continue;
        bag.beat[0]|=flag;
        // The altar is a trade and a side chamber is a cache, not a quest.
        if(kind!=TaleCount&&kind!=BloodAltar)earnDiscovery(bag,Discovery::Tale);
        if(group)group->select(seat);
        switch(kind){
            case DrownedBell:protect(r,22);break;
            case BloodAltar:
                r.hp-=12;r.power.cooldown=r.skill.cooldown=0;r.frenzy=higher(r.frenzy,12.f);break;
            case WispTrail:r.dashCD=0;r.invuln=higher(r.invuln,3.f);break;
            case LastSurvivors:heal(r,22);protect(r,8);break;
            case LostCemetery:protect(r,12);r.skill.cooldown=0;break;
            case ForbiddenRite:r.power.cooldown=0;r.frenzy=higher(r.frenzy,9.f);break;
            case ElderHeart:heal(r,26);break;
            case GreatHunt:r.dashCD=0;r.frenzy=higher(r.frenzy,14.f);break;
            case CursedChest:heal(r,15);protect(r,16);break;
            case SilentHome:protect(r,10);r.invuln=higher(r.invuln,3.f);break;
            case FalseNight:r.power.cooldown=r.skill.cooldown=0;protect(r,25);break;
            case FallenChampion:r.frenzy=higher(r.frenzy,11.f);protect(r,20);break;
            default:protect(r,14);r.dashCD=r.skill.cooldown=0;break; // side gallery
        }
        emit(r,Secret,r.p,1.65f);
    }
    if(group&&group->current!=initial)group->select(initial);
}
static bool talePack(Run& r,const FenInvitation& card,int count,int type,bool duel=false){
    if(r.nEnemies+count>MaxEnemies-2)return false;
    const int badge=card.kind==FallenChampion?packAffix(r.act,5):-1;
    if(badge==1)type=12;
    if(badge==3)type=5;
    int raised=0;
    for(int j=0;j<count;++j){
        const V start=card.at(8.f+(card.kind==GreatHunt?4.f:0)+(j/3)*1.6f,((j%3)-1)*1.86f);
        V p=walkRoom(r,card.centre,start,.6f);
        if(nearMarch(r,p,3.f))p=walkRoom(r,card.centre,card.at(-6.f,1.6f-j),.6f);
        if(nearMarch(r,p,3.f)||!enlist(r,0,type,p,badge))continue;
        ++raised;
        if(duel){
            auto& e=r.enemies[r.nEnemies-1];
            if(card.kind==FallenChampion){
                int seats=higher(1,marchParty(r,p,18));
                float floor=(470.f+42.f*lower(r.level,12))*groupHealth(seats,true,type)*r.survey.scale(1)*monsterLifeScale(0,type);
                e.hp=e.maxHp=higher(e.maxHp*2.5f,floor);e.r=higher(e.r,.86f);
                e.ward=1;emit(r,Alarm,p,e.r);
            }else if(card.kind==CursedChest){
                e.r=.8f;
                const int seats=higher(1,marchParty(r,p,18));
                e.hp=e.maxHp=(640.f+52.f*lower(r.level,12))*groupHealth(seats,true,type)*r.survey.scale(0)*monsterLifeScale(0,type);
                emit(r,Alarm,p,e.r);
            }else e.hp=e.maxHp=e.maxHp*(braidedFen(r.act)?9.f:4.f);
            r.act.beat[8]=(r.act.beat[8]&127)|((e.uid&0xffffff)<<7);
        }
        emit(r,BoneBurst,p,1.35f);
    }
    return raised>0;
}
static void ringTale(Run& r,const FenInvitation& card,int step){
    const float offset=step==2?2.2f:step==1?0:-2.2f;
    if(card.kind==DrownedBell)zone(r,Beam,card.at(offset,-5),.91f,1.4f,11,card.at(offset,5));
    if(card.kind==CursedChest)zone(r,Mine,card.at(offset*.72f,0),2.15f,1.45f,4);
    if(card.kind==FalseNight)for(int sign:{-1,1})
        zone(r,Blast,card.at(sign*2.85f,sign*offset),2.4f,1.65f,10);
}
static bool startTale(Run& r,int slot){
    auto& a=r.act;
    const auto& card=invitation(a,slot);
    const int local=marchParty(r,card.centre,13);
    float seconds=0;
    switch(card.kind){
        case DrownedBell:case FalseNight:case CursedChest:
            if(r.nZones+2>MaxZones)return false;
            if(card.kind!=CursedChest&&!talePack(r,card,local+2,card.kind==FalseNight?9:0))return false;
            seconds=taleInterval(a);ringTale(r,card,1);break;
        case LastSurvivors:
            if(!talePack(r,card,2+local,4))return false;
            seconds=braidedFen(a)?21.f:12.f;break;
        case ForbiddenRite:
            if(r.nZones+2>MaxZones)return false;
            for(int sign:{-1,1})zone(r,Mine,card.at(3,sign*1.4f),1.4f,1.88f+.36f*sign,4);
            seconds=braidedFen(a)?9.f:7.f;break;
        case FallenChampion:if(!talePack(r,card,1,14,true))return false;break;
        default:break;
    }
    taleStage(a,slot,1,seconds);
    emit(r,Pulse,card.centre,2.6f);
    return true;
}
static void playTale(Run& r,int slot,bool interact){
    auto& a=r.act;
    const auto& card=invitation(a,slot);
    const int step=encounterStage(a,slot),kind=card.kind;
    const int flag=encounterFlag(slot);
    auto& clock=encounterClock(a,slot);
    if(step>=6){
        decay(clock);
        if(step==6)talePrize(r,card.centre,flag,kind,2.65f);
        return;
    }
    if(a.started&16)return;
    if(!step){
        const bool blood=kind==BloodAltar;
        int seat=-1;
        for(int i=0;i<(group?4:1);++i){
            const auto& bag=group?group->heroes[i].act:a;
            if(!(bag.beat[0]&flag)&&taleCanUse(r,i,card.centre,interact,blood)){seat=i;break;}
        }
        if(seat<0){clock=0;return;}
        // Each visitor chooses the price independently. No other player
        // can complete a partial sacrifice left by a disconnected traveller.
        if(blood&&(a.beat[5]>>29)!=seat){
            a.beat[5]=(a.beat[5]&0x1fffffff)|(seat<<29);
            clock=0;
        }
        clock=lower(clock+Dt,encounterHold(kind));
        if(clock<encounterHold(kind))return;
        if(blood){
            talePrize(r,card.centre,flag,kind,2.65f,seat);
            clock=0;
        }else startTale(r,slot);
        return;
    }
    const V goal=encounterGoal(a,slot);
    const bool here=nearMarch(r,goal,encounterRange(kind));
    if(quarryReleased(kind,step)){
        for(int j=0;j<r.nEnemies;++j){
            const auto& foe=r.enemies[j];
            if(foe.hp>0&&(foe.uid&0xffffff)==encounterTarget(a))return;
        }
        a.beat[8]&=127;
    }else switch(kind){
        case DrownedBell:case CursedChest:case FalseNight:{
            if(!here)return;
            const float before=clock;
            if(decay(clock)>0){
                if(braidedFen(a)&&before>2.8f&&clock<=2.8f&&r.nZones+2<=MaxZones)
                    ringTale(r,card,step%3+1);
                return;
            }
            if(step==3){
                if(mimicChest(a,slot)){
                    if(!talePack(r,card,1,12,true))return;
                    taleStage(a,slot,4);emit(r,BoneBurst,card.centre,2);return;
                }
                break;
            }
            if(r.nZones+2>MaxZones)return;
            if((kind==FalseNight||kind==DrownedBell)&&
               !talePack(r,card,2+marchParty(r,goal,10),step==1?2:4))return;
            ringTale(r,card,step+1);taleStage(a,slot,step+1,taleInterval(a));return;
        }
        case LastSurvivors:
            if(!here)return;
            for(int j=0;j<r.nEnemies;++j)
                if(r.enemies[j].hp>0&&len2(r.enemies[j].p-goal)<sq(3))return;
            if(decay(clock)>0){
                const float threshold=(3-step)*(braidedFen(a)?7.f:4.f);
                if(step<3&&clock<=threshold){
                    if(!talePack(r,card,3+2*marchParty(r,goal,11),step==1?5:4)){
                        clock=threshold;return;
                    }
                    taleStage(a,slot,step+1,clock);
                }
                return;
            }
            break;
        case ForbiddenRite:
            if(decay(clock)==0){taleStage(a,slot,7,3);emit(r,Alarm,card.centre,2);return;}
            if(!here)return;
            if(step<(braidedFen(a)?3:2)){
                if(braidedFen(a))zone(r,Blast,goal,2.85f,1.65f,10);
                taleStage(a,slot,step+1,clock);emit(r,Spark,goal,1.4f);return;
            }
            break;
        case ElderHeart:case SilentHome:case GreatHunt:case LostCemetery:case WispTrail:
            if(!here){clock=0;return;}
            clock=lower(clock+Dt,taleDwell(a,kind));
            if(clock<taleDwell(a,kind))return;
            if(kind==LostCemetery&&!talePack(r,card,1+marchParty(r,goal,6),0))return;
            if(step==(kind==ElderHeart?2:3))break;
            if(kind==GreatHunt&&step==2&&!talePack(r,card,1,12,true))return;
            if(kind==ElderHeart){
                if(r.nZones>=MaxZones)return;
                zone(r,Blast,goal,2.5f,1.5f,10);
            }
            if(braidedFen(a)&&(kind==WispTrail||kind==SilentHome))
                zone(r,Mine,goal,2.12f,1.55f,4);
            taleStage(a,slot,step+1);emit(r,Spark,goal,1.45f);return;
        default:return;
    }
    // One shared payment per completion. Personal collection, reconnect
    // and altar trades cannot replay the XP transaction.
    taleStage(a,slot,6,4.f);
    r.xp+=EncounterXP;
    emit(r,Pulse,card.centre,3);
    // Explorers present at the finish are paid immediately. Anyone who
    // returns later may collect once at the same landmark.
    talePrize(r,card.centre,flag,kind,15.f);
}
static void encounterStep(Run& r,bool interact){
    const auto& a=r.act;
    for(int slot=0;slot<encounterCount(a);++slot)playTale(r,slot,interact);
    for(int site:{6,7})if(secretHall(a,site)&&hallStep(a,site)==2)
        talePrize(r,hiddenRoom(a,site),chamberFlag(site),TaleCount,1.9f);
}

// Each vault keeps both braziers and its own original reward gate. The
// gallery teaches the safe response to the same hazard in the last room.
static int hallGuard(int family,int rank,int depth){
    constexpr int guards[][4]={{0,5,6,2},{4,0,3,4},{1,2,0,5},{5,5,0,2}};
    return guards[family][(rank+2*depth)%4];
}
static void hallTrial(Run& r,int family,V start,V forward,int lane,bool gallery){
    const V across=side(forward);
    switch(family){
        case 0: // Crypt. Burial circles bloom outwards.
            for(int j=0;j<3;++j)zone(r,Blast,start+forward*(gallery?3.2f*(1+j):float((j-1)*4)),
                2.2f,1.45f+.45f*j,10);
            break;
        case 1: // Fungal caves. A chain of alternating spore patches.
            for(int j=0;j<4;++j){
                const auto row=start+forward*(gallery?2.35f*(1+j):(j-1.5f)*3.f);
                zone(r,Mine,row+across*((lane+j)%2?1.75f:-1.75f),2.f,1.47f+j*.42f,4);
            }
            break;
        case 2: // Sunken temple. Dodge through the moving front.
            for(int j=0;j<3;++j){
                const auto centre=start+forward*(gallery?10.f-j*3.3f:4.f*(1-j));
                zone(r,Beam,centre-across*5.7f,.79f,1.48f+j*.62f,11,centre+across*5.7f);
            }
            break;
        case 3:{ // Prison. Break through a closing pair of bars.
            const V mid=start+forward*(gallery?5.f:0.f);
            for(int sign:{-1,1}){
                const auto rail=mid+across*(2.5f*sign);
                zone(r,Beam,rail-forward*5.7f,.87f,1.46f,11,rail+forward*5.7f);
            }
            zone(r,Beam,mid-forward*5.7f,1.14f,2.3f,11,mid+forward*5.7f);
            break;
        }
    }
}
