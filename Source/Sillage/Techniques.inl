void technique(Run& r,const Input& input){
    auto& s=r.skill;
    tickEffect(s.cooldown);tickEffect(s.active);
    if(input.skill&&s.cooldown==0){
        const auto& skill=Skills[r.pilot];
        s.cooldown=techniqueDelay(r);s.active=skill.duration;++s.uses;
        // A Shift has a single footprint. A non-radial technique only gets a cast flash.
        const auto stats=techniqueStats(r);
        const float reach=stats.radius;
        if(r.pilot!=8)emit(r,PowerWave,r.p,reach,r.p,{0,-1});
        if(legendary(r.gear,5))heal(r,6);
        starfall(r,1,r.p);
        shiftArts(r,input);
        if(r.seal(2))switch(r.pilot){
            case 0:decay(r.power.cooldown,2);break;
            case 1:protect(r,9);break;
            case 2:r.frenzy=higher(r.frenzy,1.6f);break;
            case 3:lightning(r,r.p,3,26);break;
            case 4:pulse(r,r.p,5,42);break;
            case 5:heal(r,8);break;
            case 6:decay(r.power.cooldown,2.5f);break;
            case 7:markRing(r,r.p,5,2.5f);break;
            case 8:decay(r.power.cooldown,3);break;
        }
        // Resolve the new path before the base Shift heals, freezes or spends servants.
        if(r.spec==4)switch(r.pilot){
        case 0:pulse(r,r.p,5,45,false,true);heal(r,6);break;
        case 1:lightning(r,r.p,5,48);break;
        case 2:rime(r,r.p,7);break;
        case 3:markRing(r,r.p,6,0,true,true);break;
        case 4:r.dashCD=0;decay(r.power.cooldown,3);break;
        case 5:markRing(r,r.p,7,0,true,true);if(r.hp<.5f*r.maxHp)protect(r,16);break;
        case 6:rime(r,r.p,5);break;
        case 7:r.invuln=higher(.8f,r.invuln);r.dashCD=0;break;
        }
        if(r.spec==3)switch(r.pilot){
        case 0:wardCircle(r,12,0);r.dashCD=0;break;
        case 1:r.dashCD=0;protect(r,9);break;
        case 2:spread(r,r.p,8,36,34);r.dashCD=0;break;
        case 3:decay(r.power.cooldown,3);protect(r,12);break;
        case 4:blaze(r,r.p,6,4);wardCircle(r,10,0);break;
        case 5:r.frenzy=higher(r.frenzy,6.f);decay(r.power.cooldown,r.hp<r.maxHp*.5f?3.f:1.f);break;
        case 6:{
            int frost=0;
            for(int i=0;i<r.nEnemies;++i)if(r.enemies[i].hp>0&&r.enemies[i].chill>0&&len2(r.enemies[i].p-r.p)<=64)++frost;
            if(frost)protect(r,float(3*lower(6,frost)));
            r.dashCD=0;break;
        }
        case 7:markRing(r,r.p,6,3,false,true);break;
        }
        int drains=0,warded=0,chilled=0;
        switch(r.pilot){
        case 0:
            if(r.talent(7))wardCircle(r,10,0);
            protect(r,stats.shield);
            if(r.spec==2)lightning(r,r.p,5,55);
            break;
        case 1:
        case 6:
        case 7:{
            AreaFusion area{r.p};
            if(r.pilot==1&&r.spec==1)protect(r,18);
            if(r.pilot==7&&r.talent(10)){r.dashCD=0;r.frenzy=higher(r.frenzy,1.5f);}
            for(int i=0;i<r.nEnemies;++i){
                auto& e=r.enemies[i];
                if(!targetable(r,e)||!touchesDisc(r.p,reach,e.p,e.r))continue;
                if(r.pilot==1){
                    if(r.talent(7)&&warded++<4)protect(r,3);
                    hit(r,e,stats.damage);
                    if(r.spec==1)e.chill=higher(e.chill,3.f);
                    if(e.type<15){e.warn=e.rush=0;e.vel=normal(r.p-e.p)*32;}
                }else if(r.pilot==6){
                    const float before=e.hp;
                    // Avalanche and Crystal bursts have already primed the area.
                    // Read the very same targets and instant as Shatter itself.
                    const bool frozen=e.chill>0;
                    if(frozen)++chilled;
                    hit(r,e,frozen?stats.conditional:stats.damage,false,false,false,FrostHit);
                    if(e.hp<before){
                        if(frozen&&drains++<3){
                            protect(r,stats.shield);
                            if(r.talent(7))decay(r.dashCD,.4f);
                        }
                        if(frozen&&r.talent(8))e.chill=higher(e.chill,5.f);
                        emit(r,FrostBreak,e.p,frozen?1.f:.5f,normal(e.p-r.p),{0,-1});
                    }
                    if(r.spec==1)e.chill=higher(e.chill,4.f);
                }else{
                    if(r.spec==1&&e.mark>0&&e.hp>0&&drains++<5)heal(r,4);
                    if(e.mark>0&&warded++<4)protect(r,stats.shield);
                    hit(r,e,e.mark>0?stats.conditional:stats.damage);
                    if(r.talent(11)&&e.mark>0)e.mark=higher(e.mark,5.f);
                }
                area.consider(r,e);
            }
            if(r.pilot==6&&r.art(2)&&chilled)protect(r,float(lower(6,chilled)*r.art(2)));
            area.resolve(r);
            break;
        }
        case 2:{
            V d=input.hasTarget?normal(input.target-r.p,r.dir):r.dir;
            if(r.spec==2)spread(r,r.p,stats.count,39,stats.damage);
            else for(int j=-stats.count/2;j<=stats.count/2;++j){
                const float spacing=r.spec==1?.065f:.145f,speed=r.spec==1?42.f:39.f;
                shoot(r,r.p,rot(d,j*spacing)*speed,stats.damage,1.1f,-1,Secondary);
            }
            break;
        }
        case 3:
            lightning(r,r.p,stats.count,stats.damage);
            if(r.spec==2){r.dashCD=0;pulse(r,r.p,8,48,true);}
            break;
        case 4:{
            const float range=reach,cure=stats.heal;
            if(r.spec==2)pulse(r,r.p,reach,140);
            for(int i=0;i<(group?4:1);++i){
                if(group&&!(group->connected&(1<<i)))continue;
                Run& h=group&&i!=group->current?group->heroes[i]:r;
                if(h.dead||len2(h.p-r.p)>sq(range))continue;
                if(r.talent(7))protect(h,9);
                // Bless only an army that is already present.
                for(const auto& pet:h.skill.minions)if(pet.life>0){h.blessed=8;combo(r,4,h.p);break;}
                heal(h,cure);
            }
            break;
        }
        case 5:
            if(r.talent(7)&&r.hp<r.maxHp*.6f)protect(r,12);
            if(r.talent(10)){heal(r,8);r.dashCD=0;}
            if(r.talent(11))pulse(r,r.p,6,44,false,true);
            r.frenzy=higher(4.f,r.frenzy);
            if(r.spec==2)pulse(r,r.p,8,180,false,true);
            break;
        case 8:{
            const auto rule=legion(r);
            int active=0;
            for(auto& pet:s.minions)if(pet.life>0){
                ++active;
                if(r.talent(7))protect(r,4);
                if(!rule.keep)pet.life=0;
                pulse(r,pet.p,rule.radius,rule.blast,false,false,BoneBurst,rule.keep?1.f:2.f);
                if(!rule.keep)funeral(r,pet.p);
                if(r.charm==8)blaze(r,pet.p,rule.radius,5);
                if(r.talent(11))pulse(r,pet.p,rule.radius,42,false,false,BoneBurst,2);
                if(rule.hp>0)heal(r,rule.hp);
            }
            if(active&&r.spec==4)wardCircle(r,5.f*active,0);
            if(active&&r.spec==3){raiseEchoes(r,r.p,1);decay(r.power.cooldown,2);}
            if(!active){pulse(r,r.p,rule.radius,rule.empty,false,false,BoneBurst);if(r.charm==8)blaze(r,r.p,rule.radius,5);}
            break;
        }
        }
        // Resolve sacrifice first so brand-new echoes survive this keypress.
        if(r.resonance.has(TwinSouls)||(r.pilot==8&&r.talent(8)))raiseEchoes(r,r.p,1);
    }
    if(r.pilot==0&&s.active>0)
        for(int i=r.nShots-1;i>=0;--i)if(r.shots[i].hostile&&len2(r.shots[i].p-r.p)<=sq(shiftRadius(r))){
            r.shots[i]=r.shots[--r.nShots];count(r.parries);parryArts(r);
        }
    for(int i=0;i<5;++i){
        auto& pet=s.minions[i];
        if(pet.life<=0)continue;
        if(tickEffect(pet.life)<=0){
            emit(r,PetEnd,pet.p);
            funeral(r,pet.p);
            if(r.charm==7)for(int sign:{-1,1})shoot(r,pet.p,rot(pet.dir,.8f*sign)*18,66,2,-1,Seeking|Secondary);
            continue;
        }
        tickEffect(pet.wait);
        Enemy* target=nullptr;
        if(r.pilot==8&&r.line.ember>0){
            for(int j=0;j<r.nEnemies;++j){
                auto& foe=r.enemies[j];
                if(foe.uid==r.line.target&&targetable(r,foe)&&len2(foe.p-r.p)<=sq(14)&&
                   len2(foe.p-pet.p)<=sq(25)&&!crossesWall(r.act,pet.p,foe.p,.12f)){
                    target=&foe;break;
                }
            }
        }
        if(!target)target=nearest(r,pet.p,-1,25);
        const bool marsh=wideFen(r.act);
        if(marsh&&target&&(len2(target->p-r.p)>sq(14)||crossesWall(r.act,pet.p,target->p,.12f))){
            target=nullptr;
            float best=sq(25);
            for(int j=0;j<r.nEnemies;++j){
                auto& other=r.enemies[j];
                const float d=len2(other.p-pet.p);
                if(targetable(r,other)&&d<best&&len2(other.p-r.p)<=sq(14)&&!crossesWall(r.act,pet.p,other.p,.12f)){
                    target=&other;best=d;
                }
            }
        }
        V goal=target?target->p:r.p+angle(i*Tau/5)*1.6f;
        V delta=goal-pet.p;
        pet.dir=normal(delta,pet.dir);
        float reach=target?target->r+1.1f*(1+.01f*r.rankValue(25)):.1f;
        if(crossing(r.act)&&len2(delta)>sq(reach))
            pet.dir=normal(crossingGuide(r.act,pet.p,pet.p+delta)-pet.p,pet.dir);
        if(len2(delta)>sq(reach))pet.p=walkRoom(r,pet.p,pet.p+pet.dir*lower((marsh&&target?9.6f:12.f)*Dt,std::sqrt(len2(delta))-.04f),.3f);
        else if(target&&pet.wait<=.0001f){
            pet.wait=skeletonInterval(r);
            if(r.pilot!=8){
                // Gear echoes share a modest attack. A class power's damage,
                // hit count and healing budget remain specific to its caster.
                hit(r,*target,16.f*(r.blessed>0?1.6f:1.f),false,false,false,MinionHit);
                emit(r,PetStrike,pet.p,1,target->p);
                continue;
            }
            if(!(target->powerHit&heroBit())){
                target->powerHit|=uint16_t(heroBit());
                ++r.power.hits;r.bestPower=higher(r.bestPower,int(r.power.hits));
                // Close support trades reach for protection. Count distinct
                // targets, even at range, so stepping back cannot bank hits.
                if(windingFen(r.act)&&r.power.hits<=3&&
                   len2(target->p-r.p)<=sq(6)&&!crossesWall(r.act,target->p,r.p,.18f)){
                    const bool ordered=target->uid==r.line.target&&r.line.ember>0;
                    protect(r,ordered?4.f:2.f);emit(r,Chain,target->p,0,r.p);
                }
                if(r.perks[26]&&r.power.hits<=5)heal(r,float(r.rankValue(26)));
                if(r.perks[28]&&r.power.hits==r.rankValue(28))r.dashCD=0;
            }
            // Focus fire rewards a connected order, even when the only
            // target is a guardian. Five simultaneous swings pay once.
            if(target->uid==r.line.target&&r.line.ember>0&&!r.signature.lock){
                r.signature.lock=1.5f;
                protect(r,4);
                emit(r,Chain,target->p,0,r.p);
            }
            float previous=target->hp;
            hit(r,*target,powerStats(r).damage*(r.perks[33]&&previous<target->maxHp*.5f?float(r.rankValue(33)):1.f),false,false,false,MinionHit);
            if(r.perks[31])target->chill=higher(target->chill,float(r.rankValue(31)));
            if(r.talent(9)&&target->uid==r.line.target&&r.line.ember>0)decay(r.skill.cooldown,.15f);
            fuse(r,*target);
            r.powerDamage+=lower(previous,previous-target->hp);
            emit(r,PetStrike,pet.p,1,target->p);
            if(r.charm==6)pulse(r,target->p,3.5f,60,false,true);
            if(r.path==3)heal(r,1);
        }
    }
}
