// A weapon release may hit several bodies. The swing controls cadence,
// stance and duel ownership. Impacts control damage, gear and on-hit effects.
// Secondary shots still move, pierce and hit, but can never generate another
// weapon impact. All state lives in the attacking seat.
static bool targetable(const Run& r,const Enemy& e){
    return e.hp>0&&!(r.act.active&&e.type==20&&e.age<Entrance)&&!buried(r,e);
}
static bool inArc(const Run& r,V p,float radius,V aim,V arc){
    const V d=p-r.p;
    return len2(d)<=sq(radius+arc.x)&&(len2(d)<=radius*radius||dot(aim,normal(d))>=std::cos(arc.y));
}
static Enemy* duelTarget(Run& r,V aim,V arc){
    Enemy* choice=nullptr;
    float best=1.e10f;
    for(int j=0;j<r.nEnemies;++j){
        auto& foe=r.enemies[j];
        if(!targetable(r,foe)||!inArc(r,foe.p,foe.r,aim,arc))continue;
        if(r.line.ember&&foe.uid==r.line.target)return &foe;
        const float d=len2(foe.p-r.p);
        if(d<best||(d==best&&choice&&foe.uid<choice->uid)){best=d;choice=&foe;}
    }
    return choice;
}
static void weaponEffects(Run& r,Enemy& e,bool crit,V dir,AreaFusion* area=nullptr){
    if(r.perks[5]||r.pilot==4)ignite(r,e,burnTime(r));
    if(r.weapon==Emberbrand)ignite(r,e,4);
    if(r.perks[6])e.chill=higher(e.chill,.1f*r.rankValue(6));
    if(crit&&r.perks[9]){
        if(e.type<15)e.vel=dir*float(r.rankValue(9));
        if(e.type<15)e.warn=e.rush=0;
    }
    if(area)area->consider(r,e);else fuse(r,e);
    if(crit&&r.perks[7])lightning(r,e.p,r.rankValue(7),21,e.uid);
    if(r.perks[14]&&toss(r,100)<r.rankValue(14))pulse(r,e.p,2.4f,13);
}
void swing(Run& r,V aim,V arc,bool manual){
    const int k=r.pilot;
    const bool charged=k==0&&r.art(3)&&r.line.ember>0;
    const bool third=k==0&&r.signature.strikes==2;
    const bool reverse=k==5&&r.signature.strikes==1;
    const auto w=attackProfile(r);
    if(k==0){
        for(int i=r.nShots-1;i>=0;--i){
            Shot& s=r.shots[i];
            if(!s.hostile||!inArc(r,s.p,s.r,aim,arc))continue;
            emit(r,Spark,s.p);
            if(r.talent(4))protect(r,1);
            count(r.parries);parryArts(r);
            s=r.shots[--r.nShots];
        }
    }
    // Pick once before processing any victims. An off-axis neighbour in
    // the same sweep cannot steal or reset the hero's chain.
    Enemy* duel=k==5&&r.art(1)?duelTarget(r,aim,arc):nullptr;
    if(duel){
        auto& l=r.line;
        l.streak=l.ember&&l.target==duel->uid?lower(3,l.streak+1):0;
        l.target=duel->uid;l.ember=2;
    }
    // Snapshot contact conditions. A neighbour ignited by the same sweep
    // cannot retroactively fund Life Tithe or change the hammer epicentre.
    bool burning[MaxEnemies];
    if(k==4)for(int i=0;i<r.nEnemies;++i)burning[i]=r.enemies[i].burn>0;
    AreaFusion area{r.p};
    const Enemy* ember=nullptr;
    const float burst=k==4?hammerBurst(r):0;
    int cleaved=0,scorched=0;
    bool spent=false,drained=false,duelHeal=false;
    for(int i=0;i<r.nEnemies;++i){
        Enemy& e=r.enemies[i];
        if(!targetable(r,e))continue;
        const bool front=inArc(r,e.p,e.r,aim,arc);
        const bool rear=!front&&reverse&&r.art(4)&&inArc(r,e.p,e.r,aim*-1.f,{arc.x,1.35f});
        if(!front&&!rear)continue;
        const bool marked=e.mark>0,lit=k==4?burning[i]:e.burn>0,low=e.hp<.5f*e.maxHp;
        const bool champion=e.elite>=0||e.type>=15;
        const bool crit=dodgeCritical(r)||random01(r)<critChance(r,manual);
        if(crit)count(r.criticals);
        ++cleaved;
        float force=rear?float(r.art(4)):w.damage;
        if(crit&&r.weapon==Fang)force*=1.35f;
        if(e.chill>0&&lit&&r.perks[37])force*=r.rankValue(37);
        if(k==1){
            if(len2(e.p-r.p)>1)force*=1+.01f*r.art(4);
            if(r.talent(0)&&e.vel.x*e.vel.x+e.vel.y*e.vel.y>1)force*=1.15f;
            if(r.talent(9)&&champion)force*=1.35f;
        }
        if(k==4&&r.talent(6)&&lit)force*=1.30f;
        if(k==5){
            force=meleeForce(r,force);
            if(r.talent(9)&&low)force*=1.25f;
            if(r.art(0)&&r.hp<.5f*r.maxHp&&!r.line.guard){protect(r,float(r.art(0)));r.line.guard=1;}
            if(reverse&&r.path==3&&low)force*=1.5f;
            if(&e==duel)force*=1+.01f*r.art(1)*r.line.streak;
        }
        if(k==7&&r.talent(6)&&champion)force*=1.25f;
        hit(r,e,meleeDamage(r,force,crit)*opening(r,e),crit,false,false,PhysicalHit,true);
        const V away=normal(e.p-r.p,aim);
        if(e.type<15){
            e.vel=away*(k==1?(r.path==3?28.f:14.f):6.f);
            if(third&&r.path==3)e.vel=away*-16.f;
            if(k==5&&r.spec==4&&!reverse&&r.hp<.5f*r.maxHp)e.vel=away*-14.f;
            if(k==1)e.rush=e.warn=0;
        }
        if(k==0){
            if(!spent&&charged){
                const bool full=r.line.ember>5;
                r.line.ember=0;r.line.streak=0;spent=true;
                lightning(r,e.p,r.art(3),full?45.f:26.f);
            }
            if(r.talent(6)&&r.dashTime>0&&e.type<15)e.vel=away*20.f;
            if(crit&&r.talent(9))decay(r.skill.cooldown,.25f);
        }
        if(k==1){
            if(r.talent(6)&&e.type<15)e.clock=higher(e.clock,1.4f);
            if(r.art(0)&&!r.line.guard){
                r.line.guard=.6f;
                const V centre=e.p+away*1.5f;
                pulse(r,centre,3,float(r.art(0)),false,true);
            }
        }
        if(k==4){
            if(r.talent(9)&&crit)ignite(r,e,7);
            if(lit){
                const float dist=len2(e.p-r.p);
                if(!ember||dist<len2(ember->p-r.p)||(dist==len2(ember->p-r.p)&&e.uid<ember->uid))
                    ember=&e;
                ++scorched;
            }
            if(r.signature.surge>0)decay(r.power.cooldown,.3f);
        }
        if(k==5){
            // A lone boss cannot feed Bloodlust with kills. Commit to
            // the return stroke to steal life once, even with two bosses.
            if(reverse&&r.skill.active>0&&e.type>=15&&!duelHeal&&e.hp>0){
                heal(r,techniqueStats(r).heal);duelHeal=true;
            }
            if(reverse&&low&&r.art(5)&&!drained){heal(r,float(r.art(5)));drained=true;}
            if(crit&&r.talent(6))decay(r.dashCD,.18f);
        }
        if(k==7){
            if(wildFen(r.act)&&marked&&r.signature.lock<=0){
                heal(r,4);r.signature.lock=1.65f;
            }
            if(r.art(0)&&!r.line.guard){
                if(auto* next=nearest(r,e.p,e.uid,8)){
                    emit(r,Chain,e.p,float(r.art(0)),next->p);
                    hit(r,*next,float(r.art(0)));r.line.guard=.35f;
                }
            }
            if(r.art(4))addWounds(r,e.uid,1);
            e.mark=higher(e.mark,r.talent(3)?3.5f:2.4f);
            if(r.talent(9)&&marked)decay(r.skill.cooldown,.15f);
            if(r.signature.surge>0){e.mark=higher(e.mark,4.f);heal(r,1);}
        }
        weaponEffects(r,e,crit,away,&area);
    }
    area.resolve(r);
    if(ember){
        const V centre=r.path==1?r.p:ember->p;
        const float radius=hammerRadius(r);
        pulse(r,centre,radius,burst,false,false,EmberPulse);
        if(r.art(4))blaze(r,centre,radius,3);
        if(r.spec==3)protect(r,2);
        if(r.art(5))for(int j=0;j<lower(2,scorched);++j)heal(r,float(r.art(5)));
    }
    if(k==0){
        if(third&&r.spec==2)shoot(r,r.p,aim*34,42,.77f,-1,BladeShot|Secondary);
        if(cleaved&&third&&r.art(5))protect(r,float(r.art(5)));
        if(cleaved&&r.art(3)&&!charged&&!r.line.ember&&r.shield>0&&++r.line.streak>=3){
            r.line.streak=0;r.line.ember=1;
        }
        r.signature.strikes=(r.signature.strikes+1)%3;
    }
    if(k==1){
        r.signature.strikes=cleaved?1:0;
        if(cleaved>=2&&r.art(0))protect(r,3);
        if(cleaved>=2&&r.talent(1))protect(r,1);
        if(cleaved>=3)protect(r,r.talent(4)?7.f:3.f);
    }
    if(k==5){
        if(r.spec==1&&cleaved>=3)heal(r,2);
        r.signature.strikes=reverse?0:1;
    }
}
