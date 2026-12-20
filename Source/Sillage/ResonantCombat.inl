// Per-seat triggers. No allocation, no new combat RNG stream and no extra
// entities beyond the existing pools. A full legion never loses a minion to
// a lesser summon. Only an explicit class cast can renew the main formation.
int equippedEffect(const Run& r,int slot){
    const int house=design(r.gear.pieces[slot]);
    return house?pieceMagnitude(gearIndex(slot,house),legendary(r.gear,slot)):0;
}
void rime(Run& r,V centre,float radius){chillRing(r,centre,radius);}
void raiseEchoes(Run& r,V at,int countPets){
    if(r.pilot!=8||countPets<=0)return;
    int slots=broodSize(r,countPets);
    int raised=0;
    for(auto& pet:r.skill.minions){
        if(pet.life>0)continue;
        const V offset=angle((raised+.5f)*Tau/slots);
        pet={constrainRoom(r,at+offset*.65f,.3f),r.dir,4,0};
        emit(r,PowerWave,pet.p,1.2f);
        if(r.pilot==8&&(r.art(0)||r.art(1)))traceAt(r,pet.p,8);
        if(++raised==slots)break;
    }
    if(raised&&r.pilot==8&&r.art(2)){
        protect(r,float(r.art(2)*raised));
    }
}
void funeral(Run& r,V where){
    // Only a real expiration or sacrifice. Formation refresh and retained
    // servants never call funeral. New bones cannot feed this same Shift.
    if(wideFen(r.act)&&r.pilot==8&&(r.art(0)||r.art(1)))traceAt(r,where,8);
    if(r.resonance.has(LastRites))pulse(r,where,3,36,false,false,BoneBurst,2);
}
#include "Schools.inl"
void relicHit(Run& r,Enemy& e,float&,bool critical,bool direct){
    if(r.dead)return;
    auto& b=r.resonance;
    const bool chilled=e.chill>0; // test before any effect from this hit
    if(critical&&b.has(Firefly))ignite(r,e,3);
    // Only an attack with the weapon advances these two counters.
    // Area bursts, burns, summons and secondary lightning cannot feed them.
    if(direct){
        if(critical)applySchool(r,0,e.p);
        const int weapon=design(r.gear.pieces[0]);
        if(weapon&&!b.weapon&&++b.strikes>=(weapon==3?7:4)){
            b.strikes=0;
            const int magnitude=equippedEffect(r,0);
            if(weapon==4){if(e.chill>0)protect(r,5);markRing(r,e.p,3,3);}
            if(weapon==5){if(e.mark>0)decay(r.skill.cooldown,.8f);ignite(r,e,3);}
            if(weapon==6){if(e.burn>0)decay(r.dashCD,1);rime(r,e.p,3);}
            if(weapon==1)blaze(r,e.p,float(magnitude),3);
            if(weapon==2)rime(r,e.p,float(magnitude));
            if(weapon==3){
                if(r.pilot==8)raiseEchoes(r,e.p,magnitude);
                else{
                    // A weapon may borrow life, never a class summon.
                    heal(r,float(3*magnitude));
                    pulse(r,e.p,3,float(32*magnitude));
                }
                b.weapon=2;
            }
        }
        const int helm=design(r.gear.pieces[1]);
        if(helm==3&&len2(e.p-r.p)>49)e.mark=higher(e.mark,float(equippedEffect(r,1)));
        if(critical&&!b.helm){
            if(helm>=4){
                b.helm=2;
                if(helm==4)decay(r.power.cooldown,e.mark>0?1.f:.35f);
                if(helm==5)blaze(r,e.p,r.shield>0?5.f:2.f,3);
                if(helm==6){if(e.burn>0)protect(r,4);rime(r,e.p,2);}
            }
            if(helm==1){
                b.helm=1.5f;
                // lightning excludes its previous two targets. Limit this
                // proc to two jumps so it cannot kill the pending hit's victim.
                lightning(r,e.p,lower(2,equippedEffect(r,1)),23,e.uid);
            }else if(helm==2){
                b.helm=2;
                protect(r,float(equippedEffect(r,1)));
            }
        }
    }
    if(b.has(BlackIce)&&chilled&&e.hp>0){e.mark=higher(e.mark,2.f);fuse(r,e);}
}
void relicHurt(Run& r,float absorbed){
    applySchool(r,3,r.p);
    const int plate=design(r.gear.pieces[2]);
    const float radius=float(equippedEffect(r,2));
    if(plate==4&&absorbed>0)decay(r.dashCD,.65f);
    if(plate==5&&absorbed<=0)r.frenzy=higher(r.frenzy,.8f);
    if(plate==6&&absorbed>0)rime(r,r.p,4);
    if(plate==1)blaze(r,r.p,radius,4);
    if(plate==3)markRing(r,r.p,radius,3);
    if(absorbed>0&&r.resonance.has(Thornward))pulse(r,r.p,4,32,false,true);
}
void relicKill(Run& r,const Enemy& e){
    const int personalKills=group?group->scores[group->current].kills:r.kills;
    if((personalKills+1)%6==0)applySchool(r,1,e.p);
    if(r.dead)return;
    auto& b=r.resonance;
    if(b.has(Firefly)&&e.burn>0)blaze(r,e.p,3,3);
    if(b.has(LastRites)&&++b.fallen==6){
        b.fallen=0;
        raiseEchoes(r,e.p,1);
    }
    if(design(r.gear.pieces[2])==2&&++b.rampart==4){
        b.rampart=0;
        protect(r,float(equippedEffect(r,2)));
    }
    if(design(r.gear.pieces[4])==3&&!b.ring&&len2(e.p-r.p)<=16){
        r.frenzy=higher(r.frenzy,float(equippedEffect(r,4)));
        b.ring=4;
    }
}
void relicDash(Run& r){
    applySchool(r,2,r.p);
    const int boots=design(r.gear.pieces[3]);
    const float radius=float(equippedEffect(r,3));
    if(boots==4&&r.power.cooldown>0)protect(r,5);
    if(boots==5){if(r.shield>0)blaze(r,r.p,5,3);else protect(r,4);}
    if(boots==6&&r.skill.cooldown>0)decay(r.skill.cooldown,1.2f);
    if(boots==1)blaze(r,r.p,radius,3);
    if(boots==2)rime(r,r.p,radius);
    if(boots==3)markRing(r,r.p,radius,2,true);
    if(r.resonance.has(Thornward))protect(r,4);
    if(r.resonance.has(RedWake)){
        const bool low=r.hp<r.maxHp*.5f;
        pulse(r,r.p,4,low?36.f:18.f);
        if(low)r.frenzy=higher(r.frenzy,1.f);
    }
}
void relicCast(Run& r){
    applySchool(r,4,r.p);
    if(r.resonance.has(RelayStep))decay(r.dashCD,1.5f);
    if(r.resonance.has(BlackIce))rime(r,r.p,5);
    const int band=design(r.gear.pieces[4]);
    if(band==4&&r.dashCD>0)markRing(r,r.p,6,3,true);
    if(band==5){if(r.hp<r.maxHp*.5f)heal(r,10);else blaze(r,r.p,5,4);}
    if(band==6){rime(r,r.p,5);if(r.shield>0)decay(r.skill.cooldown,2);}
    if(design(r.gear.pieces[4])==2)pulse(r,r.p,float(equippedEffect(r,4)),29,true);
    if(design(r.gear.pieces[5])==1){
        const float reach=float(equippedEffect(r,5));
        AreaFusion area{r.p};
        for(int i=0;i<r.nEnemies;++i){
            auto& e=r.enemies[i];
            if(e.hp>0&&e.burn>0&&len2(e.p-r.p)<=sq(reach)){
                e.mark=higher(e.mark,4.f);
                emit(r,Spark,e.p);
                area.consider(r,e);
            }
        }
        area.resolve(r);
    }
}
void relicShift(Run& r){
    applySchool(r,5,r.p);
    if(r.resonance.has(HandOff))decay(r.power.cooldown,1.5f);
    if(design(r.gear.pieces[4])==1)spread(r,r.p,equippedEffect(r,4),26,18,-1,0,1);
    const int amulet=design(r.gear.pieces[5]);
    if(amulet==5){blaze(r,r.p,4,3);if(r.frenzy>0)decay(r.power.cooldown,2);}
    if(amulet==6){if(r.shield>0)markRing(r,r.p,7,3);else protect(r,7);}
    if(amulet==2)protect(r,float(equippedEffect(r,5)));
    if(amulet==3)lightning(r,r.p,equippedEffect(r,5),26);
}
