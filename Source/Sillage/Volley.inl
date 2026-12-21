// Long-lived shots retain their origin and phase when the host changes seat.
// A core is the centre projectile of a weapon volley. Auxiliaries never count
// as a second release. Forks inherit travel modifiers, never on-hit triggers.
static void fork(Run& r,const Shot& shot,const Enemy& source,int amount,float damage,int flags=0){
    const V along=normal(shot.vel,r.dir);
    for(int j=0;j<amount&&r.nShots<MaxShots;++j){
        const float turn=amount==1?0.f:1.25f*(2.f*j/(amount-1)-1.f);
        shoot(r,source.p,rot(along,turn)*30,damage,.55f,-1,Secondary|flags);
        r.shots[r.nShots-1].last=source.uid;
    }
}
static void orderLegion(Run& r,const Enemy& e){
    if(e.hp<=0)return;
    r.line.target=e.uid;r.line.ember=2;
    for(auto& pet:r.skill.minions)if(pet.life>0)decay(pet.wait,.12f);
}
static void impactShot(Run& r,Shot& s,Enemy& e){
    const int k=r.pilot;
    const auto u=r.perks;
    const bool primary=weaponShot(s);
    const bool core=primary&&(s.style&CoreShot);
    // Northern Lights deliberately moves the application ahead of the
    // centre hit. Other shards still check the state on arrival.
    if(core&&k==6&&r.spec==4)e.chill=higher(e.chill,tridentChill(r));
    const bool frozen=e.chill>0,marked=e.mark>0;
    const bool first=s.last<0;
    const bool cold=(primary&&(k==6||u[6]))||(s.style&ColdShot);
    float n=s.dmg;
    if(primary){
        n*=opening(r,e);
        if(u[37]&&e.burn>0&&frozen)n*=r.rankValue(37);
        if(s.crit)count(r.criticals);
        if(k==2){
            const float distance=len2(e.p-r.p);
            if(r.art(0)&&distance>49)n*=1+.01f*r.art(0);
            if(r.talent(0)&&distance>36)n*=1.15f;
            if(!first&&r.talent(6))n*=1.3f;
            if(r.signature.surge>0)n*=1.35f;
            if(wildFen(r.act)&&!first&&r.signature.lock<=0){
                protect(r,3);r.signature.lock=1.35f;
            }
        }
        if(k==3&&r.talent(9)&&r.line.target==e.uid&&r.line.guard>0)n*=1.30f;
        if(k==6&&frozen)n*=(1+.01f*r.art(4))*(r.talent(9)?1.25f:1.f);
        if(k==7&&(s.style&Returning))n+=r.art(5)*higher(1,woundCount(r,e.uid));
        if(k==8){
            if(r.talent(6)&&r.line.ember>0&&r.line.target==e.uid)n*=1.3f;
            int active=0;
            for(const auto& pet:r.skill.minions)active+=pet.life>0;
            n*=1+.01f*r.art(4)*active;
        }
    }
    // Execute is part of this hit. Its remaining HP belongs to this seat.
    hit(r,e,n,primary&&s.crit,true,false,cold?FrostHit:PhysicalHit,false,!primary);
    if(e.hp>0&&primary&&u[12]&&e.type<15&&e.elite<0&&e.hp<hpThreshold(e.maxHp,r.rankValue(12))){
        const float remaining=e.hp;
        if(group)group->scores[group->current].damage+=remaining;
        r.dealt+=remaining;e.hp=0;
    }
    if(cold){
        emit(r,FrostBreak,e.p,s.r,normal(s.vel));
        if(k==6||(s.style&ColdShot))e.chill=higher(e.chill,(s.style&ColdShot)?2.f:tridentChill(r));
    }
    if(!primary&&(s.style&HotShot))ignite(r,e,3);
    if(!primary){
        if((s.style&ShotForm)==MineShot)pulse(r,e.p,3,55);
        if(cold||(s.style&HotShot))fuse(r,e);
        return;
    }
    auto& sig=r.signature;
    switch(k){
    case 1:
        if(core&&(s.style&Tempered)&&first){
            protect(r,float(heavyGuard(r)));
            if(r.spec==3&&e.type<15)e.vel=normal(r.p-e.p)*24;
            if(r.path==2)pulse(r,e.p,2.5f,22);
            if(r.art(5))fork(r,s,e,r.art(5),18);
        }
        break;
    case 2:
        if(first&&core&&r.spec==2&&s.pierce>0){
            const V cross=side(normal(s.vel));
            for(float sign:{-1.f,1.f})if(r.nShots<MaxShots){
                shoot(r,e.p,cross*(sign*34),32,.55f,-1,Secondary);
                r.shots[r.nShots-1].last=e.uid;
            }
        }
        if(r.path==1){
            if(!first)ignite(r,e,4);
            s.style|=HotShot;
        }
        if(!first&&core&&r.path==3)heal(r,1);
        if(marked&&r.art(5)&&!(s.style&SpentFork)){
            s.style|=SpentFork;fork(r,s,e,2,float(r.art(5)));
        }
        if(r.art(4))e.mark=higher(e.mark,float(r.art(4)));
        if(s.crit&&r.talent(9))e.mark=higher(e.mark,3.f);
        if(first)s.vel=s.vel*1.25f;
        break;
    case 3:
        if(completesOrbPair(r,e)){
            r.line.guard=0;
            if(r.art(4))lightning(r,e.p,r.art(4),18,e.uid);
            if(r.spec==3)protect(r,1);
            if(r.spec==4)markRing(r,e.p,2.5f,0,true);
            if(r.path==1)fork(r,s,e,1,16,Seeking);
            if(r.talent(6))protect(r,1);
        }else{r.line.target=e.uid;r.line.guard=.5f;}
        if(s.crit&&r.talent(0))decay(r.skill.cooldown,.2f);
        break;
    case 6:
        // Only a stopped centre shard plants the delayed Crystal. More
        // pierce carries it deeper and can cost the burst on a lone foe.
        if(core&&!s.pierce&&r.path==3&&frozen)protect(r,2);
        if(core&&!s.pierce&&r.art(0))traceAt(r,e.p,1);
        if(frozen&&core&&r.art(5)&&!(s.style&SpentFork)){
            s.style|=SpentFork;fork(r,s,e,r.art(5),17,ColdShot);
        }
        if(s.crit&&frozen&&r.talent(6))chillRing(r,e.p,3);
        if(sig.surge>0)chillRing(r,e.p,3);
        break;
    case 7:
        if(core){
            if(s.style&Returning){
                if(r.path==2&&e.type<15)e.vel=normal(r.p-e.p)*20;
                if(r.path==3&&marked)heal(r,1);
            }else if(r.spec==3)e.mark=higher(e.mark,3.f);
        }
        if(r.art(4))addWounds(r,e.uid,1);
        if(sig.surge>0){e.mark=higher(e.mark,4.f);heal(r,1);}
        break;
    case 8:
        if(s.crit&&r.talent(0))decay(r.power.cooldown,.3f);
        if(first){
            orderLegion(r,e);
            if((sig.strikes=(sig.strikes+1)%3)==0&&r.art(5))raiseEchoes(r,e.p,r.art(5));
        }
        if(e.hp<=0&&core){
            if(r.spec==2)heal(r,1);
            if(first||r.spec==3){
                if(auto* next=nearest(r,e.p,e.uid,9)){
                    s.vel=normal(next->p-e.p)*std::sqrt(len2(s.vel));
                    s.pierce=higher(1,s.pierce);
                }
            }
        }
        break;
    }
    weaponEffects(r,e,s.crit,normal(s.vel));
}
static void guideShot(Run& r,Shot& s){
    const int shape=s.style&ShotForm;
    if(shape==MineShot)return;
    const bool primary=weaponShot(s);
    if(primary&&r.pilot==7&&(s.style&CoreShot)){
        // A scythe turns once and can hit the same foe on its way back.
        if(s.life<=ScytheReturnLife&&!(s.style&Returning)){
            s.style|=Returning;s.last=-1;s.pierce=higher(1,s.pierce);
        }
        if(s.style&Returning){
            const float speed=std::sqrt(len2(s.vel));
            if(len2(r.p-s.p)<=sq(speed*Dt+.15f)){s.life=0;return;}
            s.vel=normal(r.p-s.p)*speed;return;
        }
    }
    if(shape==Seeking||r.perks[4]||(primary&&(r.pilot==3||r.pilot==8))){
        if(Enemy* e=nearest(r,s.p,s.last,18)){
            const float speed=std::sqrt(len2(s.vel));
            const float turn=r.perks[4]?float(r.rankValue(4)+(primary&&(r.pilot==3||r.pilot==8)?16:0)):16.f;
            s.vel=normal(normal(s.vel)+normal(e->p-s.p)*(Dt*turn))*speed;
        }
    }
}
