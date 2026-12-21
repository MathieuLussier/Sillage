// Included by Flight.cpp. All timings use simulation ticks, including after a save.
void beginPower(Run& r,const Input& input){
    auto& p=r.power;
    if(p.cooldown>0||p.ticks)return;
    V cursor=input.target;
    if(!input.hasTarget){
        auto* foe=nearest(r,r.p);
        cursor=foe?foe->p:r.p+r.dir*9;
    }
    const V target=powerTarget(r,cursor);
    const V facing=normal(target-r.p,r.dir);
    p.focus=(r.pilot==2||r.pilot>=6)?target:r.p;
    p.yaw=std::atan2(facing.y,facing.x);
    p.ticks=uint16_t(Powers[r.pilot].ticks);
    p.hits=0;
    // Count prior Marks before any effects of this cast can apply one.
    const float radius=powerRadius(r);
    const bool darkHour=r.pilot==7&&r.talent(2);
    int marked=0;
    for(int i=0;i<r.nEnemies;++i){
        auto& e=r.enemies[i];
        e.powerHit&=uint16_t(~heroBit());
        if(darkHour&&marked<4&&e.mark>0&&targetable(r,e)&&touchesDisc(target,radius,e.p,e.r))++marked;
    }
    if(marked)decay(r.skill.cooldown,.5f*marked);
    count(r.casts);
    const int casts=group?group->spells[group->current]+1:r.casts;
    p.cooldown=(r.perks[56]&&casts%r.rankValue(56)==0)?0:powerDelay(r);
    emit(r,PowerCast,r.p,radius,target);
    starfall(r,0,target);
    castDiscipline(r,target);
    castArts(r,r.p,target);
    if(r.path==4)switch(r.pilot){
    case 0:wardCircle(r,16,0);break;
    case 1:protect(r,20);r.dashCD=0;break;
    case 2:markRing(r,target,6,5,false,true);break;
    case 3:lightning(r,r.p,4,45);break;
    case 4:blaze(r,r.p,8,4);protect(r,10);break;
    case 5:r.frenzy=higher(r.frenzy,3.f);decay(r.skill.cooldown,3);break;
    case 6:chillRing(r,target,7);decay(r.skill.cooldown,2);break;
    case 7:markRing(r,target,6,5,false,true);heal(r,8);break;
    case 8:r.skill.cooldown=0;break;
    }
    if(r.pilot==8){
        const int countPets=legion(r).size;
        if(r.talent(10))heal(r,2.f*countPets);
        for(int i=0;i<countPets;++i){
            auto& pet=r.skill.minions[i];
            if(r.talent(2)&&pet.life<=0)decay(r.skill.cooldown,.4f);
            pet={constrainRoom(r,r.p+angle(i*Tau/countPets)*1.6f,.3f),facing,float(skeletonBaseLife(r)),0};
            emit(r,PowerWave,pet.p,1.5f);
            if(r.art(0)||r.art(1))traceAt(r,pet.p,8);
        }
        if(r.path==4)gatherAtSkeletons(r,8);
    }else if(r.pilot==3){
        r.p=target;
        r.dashTime=0;
        r.velocity={};
        r.invuln=higher(r.invuln,r.path==3?1.f:.54f);
        if(r.path==3)heal(r,9);
        if(r.talent(4))protect(r,8);
        if(r.spec==1)lightning(r,target,5,60);
        if(r.spec==2)protect(r,16);
    }else if(r.pilot==0)r.invuln=higher(r.invuln,.42f);
    signatureCast(r,target);
    if(r.pending==2)spread(r,r.p,8,25,72,-1,0,1);
    if(r.perks[30])lightning(r,target,r.rankValue(30),42);
    if(r.perks[32])protect(r,float(r.rankValue(32)));
    if(r.perks[34])r.slow=higher(r.slow,.1f*r.rankValue(34));
}

void advancePower(Run& r){
    auto& p=r.power;
    if(!p.ticks)return;
    const int k=r.pilot,t=Powers[k].ticks-p.ticks;
    const auto u=r.perks;
    const PowerStats stats=powerStats(r);
    float radius=stats.radius,strength=0;
    V center=p.focus;
    bool intercept=false;
    switch(k){
    case 0: // Mobile parry. Attacks in four beats, reflects between them as well.
        center=r.p;
        intercept=true;
        if(t%(stats.ticks/stats.beats)==0){
            strength=stats.damage;
            if(r.art(8)){
                emit(r,PowerWave,p.focus,radius);
                for(int i=0;i<r.nEnemies;++i){
                    auto& e=r.enemies[i];
                    if(touchesDisc(p.focus,radius,e.p,e.r)&&!touchesDisc(center,radius,e.p,e.r))
                        hit(r,e,float(r.art(8)),false,false,false,PowerHit);
                }
            }
        }
        break;
    case 1: // Six eruptions travel along the original bearing even after turning.
        if(t%8==0 && t<=40){
            center=constrainRoom(r,p.focus+angle(p.yaw)*(1.8f+2.55f*(t/8)),.3f);
            if(t==40)radius*=1.52f;
            strength=t==40?stats.finish:stats.damage;
            if(t==40&&r.art(9))spread(r,center,r.art(9),30,35);
            intercept=true;
        }
        break;
    case 2:
        if(t%(stats.ticks/stats.beats)==0){
            strength=stats.damage;intercept=true;
            if(t&&r.art(8))markRing(r,center,float(r.art(8)),0,true);
        }
        break;
    case 3:
        if(t==0||(stats.beats==2&&p.ticks==1)){strength=stats.damage;intercept=true;}
        break;
    case 5:
    case 6:
    case 7:{
        if(k==5)center=r.p;
        int interval=stats.ticks/stats.beats;
        if(t%interval==0){
            intercept=true;
            strength=t/interval==stats.beats-1?stats.finish:stats.damage;
            if(stats.shield>0)protect(r,stats.shield);
            if(k==5&&r.art(8)&&t/interval==stats.beats-1)
                heal(r,(r.maxHp-r.hp)*(.01f*r.art(8)));
        }
        break;
    }
    case 4:
        intercept=true;
        if(r.path==1)center=p.focus=r.p;
        if(t%60==0){
            strength=t==240?stats.finish:stats.damage;
            if(len2(r.p-center)<=sq(radius)){
                if(r.talent(2))decay(r.skill.cooldown,.25f);
                heal(r,stats.heal);
                protect(r,stats.shield);
            }
            // With the moving halo the hero can never step outside it.
            // Keep Pilgrim useful after either order of upgrades.
            if(r.art(3)&&(r.path==1?len2(r.velocity)>1:len2(r.p-center)>sq(radius))){
                pulse(r,r.p,5,float(r.art(3)));
                blaze(r,r.p,5,3);
            }
        }
        break;
    }
    --p.ticks;
    const bool reliquary=t==0&&r.meta[18];
    // Summoning has no damage disc. Only the forge can clear shots
    // there, once, around the actual caster rather than the cursor.
    if(!intercept&&!reliquary)return;
    // The blink hits two circular bursts and a narrower trail between them.
    auto covers=[&](V pos,float extra){
        if(touchesDisc(center,radius,pos,extra))return true;
        return k==3 && (touchesDisc(r.p,radius,pos,extra) ||
            segment(pos,center,r.p)<=sq(radius*.42f+extra));
    };
    if(strength>0){
        emit(r,PowerWave,center,radius,r.p,{0,1});
        const float damage=strength;
        bool repeat=false;
        AreaFusion area{center};
        for(int i=0;i<r.nEnemies;++i){
            auto& e=r.enemies[i];
            if(!targetable(r,e)||!covers(e.p,e.r))continue;
            if(!(e.powerHit&heroBit())){
                e.powerHit|=uint16_t(heroBit());
                ++p.hits;
                if(k==3&&wildFen(r.act)&&p.hits<=2)protect(r,3);
                if(k>=5&&stats.heal>0&&p.hits<=(k==5?8:6))heal(r,stats.heal);
                if(k==2&&r.path==3&&p.hits<=6)heal(r,2);
                if(u[26]&&p.hits<=5)heal(r,float(r.rankValue(26)));
                if(u[28]&&p.hits==r.rankValue(28))r.dashCD=0;
                r.bestPower=higher(r.bestPower,int(p.hits));
                if(p.hits==12)secret(r,2);
            }else if(k==2)repeat=true;
            const float before=e.hp;
            hit(r,e,(damage+powerBonus(r,e))*(u[33]&&e.hp<e.maxHp*.5f?float(r.rankValue(33)):1.f),false,false,false,r.pilot==6?FrostHit:PowerHit);
            r.powerDamage+=lower(before,before-e.hp);
            if(k==1&&r.spec==2)ignite(r,e,higher(e.burn,4.f));
            if(k==0&&r.path==3&&e.type<15)e.vel=normal(center-e.p)*16;
            if(k==1&&r.path==1)e.chill=higher(e.chill,3.f);
            if(k==2&&r.path==1)ignite(r,e,higher(e.burn,4.f));
            if(k==1&&e.type<15){
                e.warn=e.rush=0;
                e.vel=normal(e.p-center,angle(p.yaw))*(r.path==3?36.f:18.f);
                e.clock=higher(e.clock,1.15f);
            }
            if(k==2){
                e.mark=higher(e.mark,1.45f);
                if(e.type<15){
                    e.warn=e.rush=0;
                    // A snare stops the charge, not a pull from this volley.
                    const int pull=t?r.art(8):r.art(1);
                    if(!pull||len2(e.p-center)>sq(float(pull)))e.vel={};
                }
            }
            if(k==7){
                if(e.type<15)e.vel=normal(center-e.p)*21;
                if(r.path==2)e.mark=higher(e.mark,4.f);
            }
            if(k==6)e.chill=higher(e.chill,2.6f);
            if(k==4)ignite(r,e,higher(e.burn,u[5]?6.f:3.f));
            if(u[31])e.chill=higher(e.chill,float(r.rankValue(31)));
            afterPower(r,e,center,t);
            area.consider(r,e);
        }
        // A volley pays at most once regardless of the number of returning targets.
        if(repeat&&r.talent(2))decay(r.skill.cooldown,.3f);
        area.resolve(r);
    }
    int erased=0;
    bool blocked=false;
    for(int i=r.nShots-1;i>=0;--i){
        auto& s=r.shots[i];
        if(!s.hostile)continue;
        const bool byPower=intercept&&covers(s.p,s.r);
        if(!byPower&&!(reliquary&&len2(s.p-r.p)<16))continue;
        blocked|=byPower;
        if(u[29])pulse(r,s.p,2.3f,float(r.rankValue(29)));
        ++erased;
        if(k==0)parryArts(r);
        if(k==6&&r.art(0))traceAt(r,s.p,1);
        if(k==0){
            if(r.path==2)protect(r,3);
            if(r.spec==1)heal(r,2);
            if(group)s.owner=uint8_t(group->current);
            s.hostile=false;s.vel=s.vel*-2;s.dmg*=3;s.style=Seeking|Secondary;s.life=1.4f;
            emit(r,Spark,s.p);
        }else s=r.shots[--r.nShots];
    }
    if(k==6&&blocked&&r.talent(2))decay(r.skill.cooldown,.5f);
    if(erased>=10)secret(r,1);
    count(r.parries,erased);
}
