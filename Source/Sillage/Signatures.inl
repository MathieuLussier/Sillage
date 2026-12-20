// Resolved only in the authoritative seat. A wound follows a spawn UID, not
// the enemy array index (kills compact that array before the next tick).
int woundCount(const Run& r,int uid){
    const auto* w=bleedOn(r,uid);
    return w?w->stacks:0;
}
void addWounds(Run& r,int uid,int countNew){
    auto* place=&r.signature.wounds[0];
    for(auto& w:r.signature.wounds){
        if(w.time&&w.uid==uid){place=&w;break;}
        if(w.time<place->time)place=&w;
    }
    const int older=place->time&&place->uid==uid?place->stacks:0;
    *place={uid,180,uint16_t(lower(5,older+countNew))};
}
int consumeWounds(Run& r,int uid){
    for(auto& w:r.signature.wounds)if(w.time&&w.uid==uid){
        const int n=w.stacks;w={};return n;
    }
    return 0;
}
void signatureStep(Run& r){
    auto& sig=r.signature;
    if(r.pilot!=5)tickEffect(sig.surge); // Bloodlust stores unspent extension seconds here.
    tickEffect(sig.lock);
    if(sig.echo>0){
        tickEffect(sig.echo);
        if(!sig.echo){
            const V p=sig.anchor;
            switch(r.pilot){
            case 3:pulse(r,p,6,float(r.art(11)));break;
            case 6:
                emit(r,FrostBreak,p,5);
                for(int j=0;j<r.nEnemies;++j){
                    auto& e=r.enemies[j];
                    if(e.hp>0&&touchesDisc(p,5,e.p,e.r))
                        hit(r,e,r.art(9)*(e.chill>0?2.f:1.f),false,false,false,FrostHit);
                }
                break;
            case 8:raiseEchoes(r,p,r.art(10));break;
            }
        }
    }
    if(r.pilot!=7||!r.art(4))return;
    // A fixed beat prevents fast swings from postponing the next tick.
    bool drained=false;
    for(auto& w:sig.wounds)if(w.time){
        --w.time;
        if(r.tick%30)continue;
        for(int j=0;j<r.nEnemies;++j){
            auto& e=r.enemies[j];
            if(e.uid!=w.uid||e.hp<=0)continue;
            const float before=e.hp;
            hit(r,e,.5f*w.stacks*r.art(4),false,false,true,WoundHit);
            if(e.hp<before){
                emit(r,Spark,e.p,.65f);
                if(!drained&&design(r.gear.pieces[0])==3){
                    heal(r,legendary(r.gear,0)?2.f:1.f);
                    drained=true;
                }
            }
            break;
        }
    }
}
int crowd(const Run& r,float radius,int cap=5){
    int n=0;
    for(int i=0;i<r.nEnemies&&n<cap;++i)if(r.enemies[i].hp>0&&len2(r.enemies[i].p-r.p)<=sq(radius))++n;
    return n;
}
void imprint(Run& r,float radius,float amount){
    emit(r,PowerWave,r.p,radius);
    for(int i=0;i<r.nEnemies;++i){
        auto& e=r.enemies[i];
        if(e.hp<=0||len2(e.p-r.p)>sq(radius+e.r))continue;
        const int bonus=r.pilot==4?int(e.burn>0):r.pilot==7&&radius>6?consumeWounds(r,e.uid):int(e.mark>0);
        hit(r,e,amount*(1+bonus));
    }
}
void signatureDash(Run& r){
    const int a=r.art(6),b=r.art(7);
    if(!(a||b))return;
    const V p=r.p;
    switch(r.pilot){
    case 0:if(a){protect(r,float(a));pulse(r,p,3,1,false,true);}if(b){
            // The blades travel out in front of the dodge, leaving the
            // all-direction volley to Impulse.
            const V forward=normal(r.dashDir,r.dir),cross=side(forward);
            for(int j=0;j<b;++j)shoot(r,p,normal(forward+cross*(2.f*j/(b-1)-1.f))*31,18,1,-1,Secondary);
        }break;
    case 1:if(b)protect(r,float(b*crowd(r,5,4)));break;
    case 2:if(a)pulse(r,p,float(a),8,false,true);if(b)r.signature.surge=float(b);break;
    case 3:
        if(a)markRing(r,p,float(a),0,true);
        if(b)spread(r,r.line.ember>0?r.signature.origin:p,b,29,22,-1,0,Seeking);
        break;
    case 4:if(b){protect(r,float(b));heal(r,2);}break;
    case 5:if(a)markRing(r,p+r.dashDir*3,float(a),0,true);break;
    case 6:if(a)markRing(r,p,float(a),0,true);if(b){protect(r,float(b));chillRing(r,p,4);}break;
    case 7:if(a)markRing(r,p,float(a),3,true);if(b)imprint(r,5,float(b));break;
    case 8:
        if(a)markRing(r,p,float(a),0,true);
        if(b)protect(r,float(b));
        break;
    }
}
void signatureCast(Run& r,V target){
    const int a=r.art(8),b=r.art(9);
    if(!(a||b))return;
    const V p=r.p;
    switch(r.pilot){
    case 0:if(b)decay(r.skill.cooldown,float(b));break;
    case 1:if(a)markRing(r,p,float(a),0,true);break;
    case 2:if(b)spread(r,target,b,32,30);break;
    case 3:
        if(a)markRing(r,target,float(a),0,true);
        if(b){pulse(r,r.signature.origin,3,float(b));pulse(r,target,3,float(b));}
        break;
    case 4:if(a)markRing(r,p,float(a),0,true);if(b)spread(r,p,b,31,30,-1,0,HotShot);break;
    case 5:if(b)spread(r,p,b,26,32);break;
    case 6:if(a)markRing(r,target,float(a),0,true);if(b){r.signature.echo=.7f;r.signature.anchor=target;}break;
    case 7:{
        int caught=0;
        for(int j=0;j<r.nEnemies;++j){
            auto& e=r.enemies[j];
            if(e.hp<=0||len2(e.p-target)>49)continue;
            ++caught;
            if(b&&e.mark>0){
                emit(r,Chain,e.p,float(b),target);
                hit(r,e,float(b));
                if(e.type<15)e.vel=normal(target-e.p)*28;
            }
        }
        if(a)protect(r,float(a*lower(caught,5)));
        break;
    }
    case 8:for(auto& pet:r.skill.minions)if(pet.life>0){
        if(a)pet.life=extendSkeleton(r,pet.life);
        if(b){pet.wait=0;pulse(r,pet.p,3,float(b),false,false,BoneBurst,1);}
    }break;
    }
}
void signatureShift(Run& r,V aim={}){
    const V forward=normal(aim,r.dir);
    const int a=r.art(10),b=r.art(11);
    if(!(a||b))return;
    auto& sig=r.signature;
    const V p=r.p;
    switch(r.pilot){
    case 0:if(a)pulse(r,p,5,a+r.shield);if(b)sig.surge=float(b);break;
    case 1:
        if(a)protect(r,float(a));
        if(b){
            // Sweep the line of the pull immediately. Twin Fault still
            // controls delayed damage around the original position.
            const V end=walkRoom(r,p,p+forward*10,.1f);
            emit(r,Chain,p,float(b),end);
            for(int j=0;j<r.nEnemies;++j){
                auto& e=r.enemies[j];
                if(e.hp<=0||segment(e.p,p,end)>sq(1.6f+e.r))continue;
                hit(r,e,float(b));
            }
        }
        break;
    case 2:if(a){decay(r.dashCD,float(a));pulse(r,p,4,1,false,true);}if(b){
        AreaFusion area{p};
        for(int j=0;j<r.nEnemies;++j){
            auto& e=r.enemies[j];const V d=e.p-p;
            if(e.hp<=0||len2(d)>sq(12+e.r)||dot(normal(d),forward)<.5f)continue;
            e.mark=higher(e.mark,float(b));emit(r,Chain,p,35,e.p);hit(r,e,35);area.consider(r,e);
        }
        area.resolve(r);
    }break;
    case 3:if(a)protect(r,float(a*crowd(r,8)));if(b){sig.echo=.7f;sig.anchor=r.line.ember>0?sig.origin:p;}break;
    case 4:if(a)sig.surge=float(a);if(b)imprint(r,6,float(b));break;
    case 5:sig.surge=float(a);break;
    case 6:if(a)for(int i=0;i<a;++i){
        const V d=forward;shoot(r,p,normal(d+side(d)*(2.f*i/(a-1)-1))*31,30,1.2f,-1,Secondary|ColdShot);
    }if(b)sig.surge=float(b);break;
    case 7:if(a)imprint(r,7,float(a));if(b)sig.surge=float(b);break;
    case 8:{
        int active=0;
        for(const auto& pet:r.skill.minions)active+=pet.life>0;
        if(a&&active){
            if(legion(r).keep)decay(r.power.cooldown,float(a));
            else{sig.echo=.7f;sig.anchor=p;}
        }
        if(b)protect(r,float(b*active));
        break;
    }
    }
}
