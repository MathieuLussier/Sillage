// Resolved only in the authoritative seat. A wound follows a spawn UID, not
// the enemy array index (kills compact that array before the next tick).
int woundCount(const Run& r,int uid){
    for(const auto& w:r.signature.wounds)if(w.time&&w.uid==uid)return w.stacks;
    return 0;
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
void signatureHit(Run& r,Enemy& e,float& force){
    if(e.hp<=0||(r.act.active&&e.type==20&&e.age<Entrance))return;
    auto& sig=r.signature;
    const bool third=(sig.strikes=(sig.strikes+1)%3)==0;
    const int a=r.art(4),b=r.art(5);
    const bool up=sig.surge>0;
    switch(r.pilot){
    case 0:
        if(r.shield>0)force*=1+.01f*a;
        if(third&&b){protect(r,float(b));e.mark=higher(e.mark,3.f);}
        if(up){e.mark=higher(e.mark,3.f);e.chill=higher(e.chill,2.f);}
        break;
    case 1:
        if(e.mark>0||e.chill>0)force*=1+.01f*a;
        if(third&&b)blaze(r,e.p,float(b),3);
        break;
    case 2:
        if(a)e.mark=higher(e.mark,float(a));
        if(e.mark>0)force*=1+.01f*b;
        if(up)force*=1.35f;
        break;
    case 3:
        if(b)ignite(r,e,float(b));
        if(third&&a)lightning(r,e.p,a,18,e.uid);
        break;
    case 4:
        if(a){if(e.burn>0&&third)blaze(r,e.p,3,float(a));else ignite(r,e,float(a));}
        if(third&&b)heal(r,float(b*(e.burn>0?2:1)));
        if(up)decay(r.power.cooldown,.3f);
        break;
    case 5:
        if(e.hp<.5f*e.maxHp)force*=1+.01f*a;
        if(third&&b){e.mark=higher(e.mark,4.f);heal(r,float(b));}
        if(up){if(e.mark>0)force*=1.4f;else e.mark=2;}
        break;
    case 6:
        if(e.chill>0)force*=1+.01f*a;
        if(third&&b)markRing(r,e.p,float(b),4);
        if(up)chillRing(r,e.p,3);
        break;
    case 7:
        if(a){
            addWounds(r,e.uid,1);
        }
        if(third&&b){e.mark=higher(e.mark,4.f);force+=b*higher(1,woundCount(r,e.uid));}
        if(up){e.mark=higher(e.mark,4.f);heal(r,1);}
        break;
    case 8:
        if(third&&b){e.mark=higher(e.mark,4.f);raiseEchoes(r,e.p,b);}
        if(a){
            int active=0;
            for(const auto& pet:r.skill.minions)active+=pet.life>0;
            force*=1+.01f*a*active;
        }
        break;
    }
}
void signatureStep(Run& r){
    auto& sig=r.signature;
    decay(sig.surge);
    if(sig.lock>0){
        decay(sig.lock);
        if(!sig.lock&&r.pilot==1)spread(r,sig.origin,r.art(9),30,35);
    }
    if(sig.echo>0){
        decay(sig.echo);
        if(!sig.echo){
            const V p=sig.anchor;
            switch(r.pilot){
            case 1:blaze(r,p,5,3);pulse(r,p,5,float(r.art(11)));break;
            case 3:chillRing(r,p,6);pulse(r,p,6,float(r.art(11)));break;
            case 6:blaze(r,p,5,3);pulse(r,p,5,float(r.art(9)));break;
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
        const int bonus=r.pilot==4?int(e.burn>0):r.pilot==7&&radius>6?woundCount(r,e.uid):int(e.mark>0);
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
            for(int j=0;j<b;++j)shoot(r,p,normal(forward+cross*(2.f*j/(b-1)-1.f))*31,18,1);
        }break;
    case 1:if(a)pulse(r,p,float(a),1,true,true);if(b)protect(r,float(b*crowd(r,5,4)));break;
    case 2:if(a)pulse(r,p,float(a),1,true,true);if(b)r.signature.surge=float(b);break;
    case 3:if(a){chillRing(r,p,float(a));markRing(r,p,float(a),3);}if(b)spread(r,r.line.ember>0?r.signature.origin:p,b,29,22);break;
    case 4:if(a){markRing(r,p,4,4);pulse(r,p,4,float(a));}if(b){protect(r,float(b));heal(r,2);}break;
    case 5:if(a){markRing(r,p,float(a),0,true);chillRing(r,p,float(a));}if(b)markRing(r,p,4,2);break;
    case 6:if(a)blaze(r,p,float(a),2);if(b){protect(r,float(b));chillRing(r,p,4);}break;
    case 7:if(a)markRing(r,p,float(a),3,true);if(b)imprint(r,5,float(b));break;
    case 8:if(a)markRing(r,p,float(a),4,true);
        if(b){protect(r,float(b));for(auto& pet:r.skill.minions)if(pet.life>0)chillRing(r,pet.p,4);}break;
    }
}
void signatureCast(Run& r,V target){
    const int a=r.art(8),b=r.art(9);
    if(!(a||b))return;
    const V p=r.p;
    switch(r.pilot){
    case 0:if(a)blaze(r,p,5,float(a));if(b)decay(r.skill.cooldown,float(b));break;
    case 1:if(a)markRing(r,p,float(a),4,true);if(b){r.signature.lock=.7f;r.signature.origin=p;}break;
    case 2:if(a)blaze(r,target,5,float(a));if(b)lightning(r,target,b,32);break;
    case 3:if(a)markRing(r,target,float(a),3,true);if(b){pulse(r,p,3,float(b));pulse(r,target,3,float(b));}break;
    case 4:if(a){chillRing(r,p,float(a));markRing(r,p,float(a),0,true);}if(b)spread(r,p,b,31,30);break;
    case 5:if(a)heal(r,float(a*crowd(r,5)));if(b)spread(r,p,b,26,32);break;
    case 6:if(a)markRing(r,target,float(a),4,true);if(b){r.signature.echo=.7f;r.signature.anchor=target;}break;
    case 7:{
        int caught=0;
        V gate=target;float best=49;
        for(int j=0;j<r.nEnemies;++j){
            const auto& e=r.enemies[j];const float d=len2(e.p-target);
            if(e.hp<=0||d>49)continue;
            ++caught;if(e.mark>0&&d<best){gate=e.p;best=d;}
        }
        if(a)protect(r,float(a*lower(caught,5)));
        if(b)raiseEchoes(r,gate,b);
        break;
    }
    case 8:for(auto& pet:r.skill.minions)if(pet.life>0){
        if(a)pet.life=lower(r.act.active?18.f:16.f,pet.life+a);
        if(b)blaze(r,pet.p,4,float(b));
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
            const V end=p+forward*10;
            emit(r,Chain,p,float(b),end);
            for(int j=0;j<r.nEnemies;++j){
                auto& e=r.enemies[j];
                if(e.hp<=0||segment(e.p,p,end)>sq(1.6f+e.r))continue;
                ignite(r,e,3);hit(r,e,float(b));fuse(r,e);
            }
        }
        break;
    case 2:if(a){decay(r.dashCD,float(a));pulse(r,p,4,1,false,true);}if(b){
        for(int j=0;j<r.nEnemies;++j){
            auto& e=r.enemies[j];const V d=e.p-p;
            if(e.hp<=0||len2(d)>sq(12+e.r)||dot(normal(d),forward)<.5f)continue;
            e.mark=higher(e.mark,float(b));emit(r,Chain,p,35,e.p);hit(r,e,35);fuse(r,e);
        }}break;
    case 3:if(a)protect(r,float(a*crowd(r,8)));if(b){sig.echo=.7f;sig.anchor=r.line.ember>0?sig.origin:p;}break;
    case 4:if(a)sig.surge=float(a);if(b)imprint(r,6,float(b));break;
    case 5:if(a)sig.surge=float(a);if(b){markRing(r,p,7,5);pulse(r,p,7,float(b),false,true);}break;
    case 6:if(a)for(int i=0;i<a;++i){
        const V d=forward;shoot(r,p,normal(d+side(d)*(2.f*i/(a-1)-1))*31,30,1.2f,-1,1);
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
