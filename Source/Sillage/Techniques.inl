void technique(Run& r,const Input& input){
    auto& s=r.skill;
    decay(s.cooldown);decay(s.active);
    if(input.skill&&s.cooldown==0){
        const auto& skill=Skills[r.pilot];
        s.cooldown=techniqueDelay(r);s.active=skill.duration;++s.uses;
        // A Shift has a single footprint. A non-radial technique only gets a cast flash.
        const float reach=shiftRadius(r);
        if(r.pilot!=8)emit(r,PowerWave,r.p,reach,r.p,{0,-1});
        if(legendary(r.gear,5))heal(r,6);
        starfall(r,1,r.p);
        shiftArts(r,input);
        // Resolve the new path before the base Shift heals, freezes or spends servants.
        if(r.spec==4)switch(r.pilot){
        case 0:blaze(r,r.p,5,4);heal(r,6);break;
        case 1:lightning(r,r.p,5,48);break;
        case 2:rime(r,r.p,7);break;
        case 3:markRing(r,r.p,6,4,true,true);break;
        case 4:r.dashCD=0;decay(r.power.cooldown,3);break;
        case 5:markRing(r,r.p,7,3,true,true);if(r.hp<.5f*r.maxHp)protect(r,16);break;
        case 6:rime(r,r.p,5);break;
        case 7:r.invuln=higher(.8f,r.invuln);r.dashCD=0;break;
        }
        if(r.spec==3)switch(r.pilot){
        case 0:wardCircle(r,12,0);r.dashCD=0;break;
        case 1:markRing(r,r.p,8,4,true,true);r.dashCD=0;protect(r,9);break;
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
        int drains=0,warded=0;
        switch(r.pilot){
        case 0:
            if(r.talent(7))wardCircle(r,10,0);
            protect(r,r.spec==1?32.f:18.f);
            if(r.spec==2)lightning(r,r.p,5,55);
            break;
        case 1:
        case 6:
        case 7:{
            if(r.pilot==1&&r.spec==1)protect(r,18);
            if(r.pilot==7&&r.talent(10)){r.dashCD=0;r.frenzy=higher(r.frenzy,1.5f);}
            for(int i=0;i<r.nEnemies;++i){
                auto& e=r.enemies[i];
                if(e.hp<=0||!touchesDisc(r.p,reach,e.p,e.r))continue;
                if(r.pilot==1){
                    if(r.talent(7)&&warded++<4)protect(r,3);
                    hit(r,e,r.spec==2?160.f:60.f);e.mark=higher(e.mark,3.f);
                    if(r.spec==1)e.chill=3;
                    if(e.type<15)e.vel=normal(r.p-e.p)*32;
                }else if(r.pilot==6){
                    const float before=e.hp;
                    const bool frozen=e.chill>0;
                    hit(r,e,frozen?(r.spec==2?290.f:135.f):45.f,false,false,false,FrostHit);
                    if(e.hp<before){
                        if(frozen&&drains++<3){
                            protect(r,r.talent(4)?6.f:4.f);
                            if(r.talent(7))decay(r.dashCD,.4f);
                        }
                        if(frozen&&r.talent(8))e.mark=higher(e.mark,3.f);
                        emit(r,FrostBreak,e.p,frozen?1.f:.5f,normal(e.p-r.p),{0,-1});
                    }
                    if(r.spec==1)e.chill=higher(e.chill,4.f);
                }else{
                    if(r.spec==1&&e.mark>0&&e.hp>0&&drains++<5)heal(r,4);
                    if(e.mark>0&&warded++<4)protect(r,float(reaperGuard(r)));
                    hit(r,e,e.mark>0?(r.spec==2?320.f:198.f):66.f);
                    if(r.talent(11)&&e.mark>0)e.mark=higher(e.mark,5.f);
                }
                fuse(r,e);
            }
            break;
        }
        case 2:{
            V d=input.hasTarget?normal(input.target-r.p,r.dir):r.dir;
            if(r.spec==2)spread(r,r.p,18,39,32);
            else if(r.spec==1){for(int j=-2;j<=2;++j)shoot(r,r.p,rot(d,j*.065f)*42,96,1.1f);}
            else for(int j=-4;j<=4;++j)shoot(r,r.p,rot(d,j*.145f)*39,32,1.1f);
            break;
        }
        case 3:
            lightning(r,r.p,(r.spec==1?12:7)+(r.talent(8)?3:0),r.spec==1?72.f:52.f);
            if(r.spec==2){r.dashCD=0;pulse(r,r.p,8,48,true);}
            break;
        case 4:{
            const float range=reach,cure=r.spec==1?32.f:20.f;
            if(r.spec==2)pulse(r,r.p,reach,140);
            for(int i=0;i<(group?4:1);++i){
                if(group&&!(group->connected&(1<<i)))continue;
                Run& h=group&&i!=group->current?group->heroes[i]:r;
                if(h.dead||len2(h.p-r.p)>sq(range))continue;
                if(r.talent(7))protect(h,9);
                // The blessing follows all skeletons, including gear echoes.
                for(const auto& pet:h.skill.minions)if(pet.life>0){h.blessed=8;combo(r,4,h.p);break;}
                if(&h==&r)heal(r,cure);
                else{
                    float delta=lower(cure,h.maxHp-h.hp);
                    h.hp+=delta;group->scores[group->current].heals+=delta;
                    emit(r,Heal,h.p,delta,{},{},i);
                }
            }
            break;
        }
        case 5:
            if(r.talent(7)&&r.hp<r.maxHp*.6f)protect(r,12);
            if(r.talent(10)){heal(r,8);r.dashCD=0;}
            if(r.talent(11))markRing(r,r.p,6,3);
            r.frenzy=higher(4.f,r.frenzy);
            if(r.spec==2)pulse(r,r.p,8,180,true,true);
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
                if(r.charm==8||r.talent(11))blaze(r,pet.p,rule.radius,5);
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
        if(decay(pet.life)<=0){
            emit(r,PetEnd,pet.p);
            funeral(r,pet.p);
            if(r.charm==7)for(int sign:{-1,1})shoot(r,pet.p,rot(pet.dir,.8f*sign)*18,66,2,-1,1);
            continue;
        }
        decay(pet.wait);
        Enemy* target=nearest(r,pet.p,-1,25);
        const bool marsh=wideFen(r.act);
        if(marsh&&target&&(len2(target->p-r.p)>sq(14)||crossesWall(r.act,pet.p,target->p,.12f))){
            target=nullptr;
            float best=sq(25);
            for(int j=0;j<r.nEnemies;++j){
                auto& other=r.enemies[j];
                const float d=len2(other.p-pet.p);
                if(other.hp>0&&d<best&&len2(other.p-r.p)<=sq(14)&&!crossesWall(r.act,pet.p,other.p,.12f)){
                    target=&other;best=d;
                }
            }
        }
        V goal=target?target->p:r.p+angle(i*Tau/5)*1.6f;
        V delta=goal-pet.p;
        pet.dir=normal(delta,pet.dir);
        float reach=target?target->r+1.1f*(1+.01f*r.rankValue(25)):.1f;
        if(len2(delta)>sq(reach))pet.p=walkRoom(r,pet.p,pet.p+pet.dir*lower((marsh&&target?9.6f:12.f)*Dt,std::sqrt(len2(delta))-.04f),.3f);
        else if(target&&pet.wait<=.0001f){
            pet.wait=r.pilot==8&&r.talent(5)?.65f:.75f;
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
                    const bool infused=braidedFen(r.act)&&(target->chill>0||target->mark>0||target->burn>0);
                    protect(r,infused?4.f:2.f);emit(r,Chain,target->p,0,r.p);
                }
                if(r.perks[26]&&r.power.hits<=5)heal(r,float(r.rankValue(26)));
                if(r.perks[28]&&r.power.hits==r.rankValue(28))r.dashCD=0;
            }
            float previous=target->hp;
            hit(r,*target,powerStats(r).damage*(r.blessed>0?1.6f:1.f)*(r.perks[33]&&previous<target->maxHp*.5f?float(r.rankValue(33)):1.f),false,false,false,MinionHit);
            if(r.perks[31]){target->chill=higher(target->chill,3.f);target->mark=higher(target->mark,float(r.rankValue(31)));}
            if(r.talent(9))target->mark=higher(target->mark,2.f);
            fuse(r,*target);
            r.powerDamage+=lower(previous,previous-target->hp);
            emit(r,PetStrike,pet.p,1,target->p);
            if(r.charm==6)pulse(r,target->p,3.5f,60,false,true);
            if(r.path==3)heal(r,1);
        }
    }
}
