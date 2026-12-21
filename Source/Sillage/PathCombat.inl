// These timers and ground effects belong to the current seat. The host steps
// them once, and the same state travels in the personal snapshot and save.
void traceAt(Run& r,V p,float delay,bool hail=false){
    auto& l=r.line;
    int at=l.cursor;
    for(int i=0;i<4;++i)if(!l.nodes[(l.cursor+i)%4].life){at=(l.cursor+i)%4;break;}
    if(r.pilot==6)l.target=(l.target&~(1<<at))|(int(hail)<<at);
    l.nodes[at]={constrainRoom(r,p,.2f),delay};
    l.cursor=uint8_t((at+1)%4);
    emit(r,Spark,l.nodes[at].p,1);
}
void markRing(Run& r,V p,float radius,float duration,bool pull=false,bool footprint=false){
    emit(r,PowerWave,p,radius);
    AreaFusion area{p};
    for(int i=0;i<r.nEnemies;++i){
        auto& e=r.enemies[i];
        if(e.hp<=0||!touchesDisc(p,radius,e.p,footprint?e.r:0.f)||(pull&&e.type>=15))continue;
        if(r.act.active&&e.type==20&&e.age<Entrance)continue;
        e.mark=higher(e.mark,duration);
        if(duration>0)area.consider(r,e);
        if(pull){e.rush=e.warn=0;e.vel=normal(p-e.p)*lower(40.f,8.f*std::sqrt(len2(p-e.p)));}
    }
    area.resolve(r);
}
static bool targetable(const Run& r,const Enemy& e);
// Resolve each minor enemy once, even where several skeletons overlap.
// Only the acting seat's living minions may attract it. No caster fallback.
static void gatherAtSkeletons(Run& r,float radius){
    bool active=false;
    for(const auto& pet:r.skill.minions)if(pet.life>0){
        emit(r,PowerWave,pet.p,radius);active=true;
    }
    if(!active)return;
    for(int i=0;i<r.nEnemies;++i){
        auto& e=r.enemies[i];
        if(!ordinaryMonster(r.act.origins[i],e.type)||!targetable(r,e))continue;
        V toward{};
        float best=sq(radius);
        bool found=false;
        for(const auto& pet:r.skill.minions)if(pet.life>0){
            const V delta=pet.p-e.p;
            const float distance=len2(delta);
            if(distance>best||(found&&distance==best))continue;
            if(r.act.active&&crossesWall(r.act,e.p,pet.p,.35f))continue;
            best=distance;toward=delta;found=true;
        }
        if(found){
            e.rush=e.warn=0;
            // The impulse decays by 10% per tick. Stop short of overshooting
            // the skeleton, including when both are already at the same point.
            e.vel=clip(toward*(.1f/Dt),40.f);
        }
    }
}
void blaze(Run& r,V p,float radius,float duration){
    emit(r,EmberPulse,p,radius,{},{1,0});
    AreaFusion area{p};
    for(int i=0;i<r.nEnemies;++i){
        auto& e=r.enemies[i];
        if(e.hp<=0||!touchesDisc(p,radius,e.p,e.r))continue;
        if(r.act.active&&e.type==20&&e.age<Entrance)continue;
        ignite(r,e,duration);
        area.consider(r,e);
    }
    area.resolve(r);
}
// Apply only the status. A zero-damage hit would still claim kill credit.
void chillRing(Run& r,V p,float radius){
    emit(r,PowerWave,p,radius,{},{1,0});
    AreaFusion area{p};
    for(int i=0;i<r.nEnemies;++i){
        auto& e=r.enemies[i];
        if(e.hp<=0||!touchesDisc(p,radius,e.p,e.r))continue;
        if(r.act.active&&e.type==20&&e.age<Entrance)continue;
        e.chill=higher(e.chill,2.f);
        area.consider(r,e);
    }
    area.resolve(r);
}
#include "ResonantCombat.inl"
#include "Signatures.inl"
void riposte(Run& r){
    if(r.pilot!=0||!r.art(0)||r.line.guard>0)return;
    r.line.guard=1;pulse(r,r.p,4,float(r.art(0)),false,true);
}
void parryArts(Run& r){
    if(r.pilot==0&&wildFen(r.act)&&!r.signature.lock){
        // One successful interception can open the Shield loop. A dense
        // volley is still a single defensive window, including in co-op.
        protect(r,float(swordGuard(r)));
        if(r.spec==1)heal(r,2);
        r.signature.lock=1.f;
    }
    if(!r.pilot&&r.art(3)){r.line.ember=10;r.line.streak=0;emit(r,Spark,r.p,1.8f);}
    riposte(r);
}
// Only a real collection can trigger this echo. A victim grants its usual
// kill effects but cannot replace the collected Bone. Resolve the credited
// kills in defeat(), after collection, without re-entering this loop.
void hollowEcho(Run& r,V at){
    const float force=legendary(r.gear,5)?24.f:16.f;
    emit(r,BoneBurst,at,2,{},{2,force});
    for(int i=0;i<r.nEnemies;++i){
        auto& e=r.enemies[i];
        if(e.hp<=0||!touchesDisc(at,2,e.p,e.r))continue;
        hit(r,e,force,false,false,true,MinionHit);
        if(e.hp<=0)e.secondary=1;
    }
}
// Ground triggers share the same four nodes, save and feedback in either
// order. Consume before dealing damage so the timer cannot fire twice.
void breakCrystal(Run& r,int index){
    auto& n=r.line.nodes[index];
    n.life=0;
    const bool hail=(r.line.target&(1<<index))!=0;
    pulse(r,n.p,3,float(hail?r.art(3):r.art(0)),true);

}
void springTrap(Run& r,V p){
    V center=p;
    if(wideFen(r.act)){
        float best=sq(6);
        for(int i=0;i<r.nEnemies;++i){
            const auto& e=r.enemies[i];
            const float d=len2(e.p-p);
            if(e.hp<=0||!e.mark||d>=best||buried(r,e)||(e.type==20&&e.age<Entrance)||
               crossesWall(r.act,p,e.p,.05f))continue;
            best=d;center=e.p;
        }
        if(len2(center-p)>.04f)emit(r,Chain,p,1,center);
    }
    markRing(r,center,4,0,true);
    pulse(r,center,4,float(r.art(2)));
}
void advanceArts(Run& r){
    signatureStep(r);
    tickEffect(r.resonance.weapon);tickEffect(r.resonance.helm);tickEffect(r.resonance.ring);
    auto& l=r.line;
    tickEffect(l.guard);tickEffect(l.tempo);
    if(r.pilot==3||r.pilot==8)tickEffect(l.ember);
    if(r.pilot==5&&tickEffect(l.ember)==0)l.streak=0;
    for(auto& n:l.nodes){
        if(!n.life)continue;
        if(r.pilot==8){
            // Pickups never detonate on expiry or when the oldest one is replaced.
            if(r.art(0)&&r.pending!=9&&r.shield<r.shieldCap()&&len2(r.p-n.p)<1.25f*1.25f){
                n.life=0;
                protect(r,float(r.art(0)));emit(r,Heal,n.p,float(r.art(0)),{},{},-1,-1,ShieldEcho);
                if(r.hollow())hollowEcho(r,n.p);
            }else tickEffect(n.life);
            continue;
        }
        if(tickEffect(n.life)>0)continue;
        switch(r.pilot){
        case 0:
            if(wideFen(r.act))for(int j=r.nShots-1;j>=0;--j){
                const auto& shot=r.shots[j];
                if(!shot.hostile||shot.life<=0||!touchesDisc(n.p,2.5f,shot.p,shot.r)||
                   crossesWall(r.act,n.p,shot.p,.05f))continue;
                emit(r,Spark,shot.p,1);
                r.shots[j]=r.shots[--r.nShots];
                count(r.parries);parryArts(r);break;
            }
            pulse(r,n.p,2.5f,float(r.art(1)));break;
        case 1:pulse(r,n.p,6,float(r.art(3)),false,true);break;
        case 2:springTrap(r,n.p);break;
        case 3:pulse(r,n.p,5,float(r.art(1)));break;
        case 4:pulse(r,n.p,2.5f,float(r.art(1)));blaze(r,n.p,2.5f,3);break;
        case 6:breakCrystal(r,int(&n-l.nodes));break;
        case 7:pulse(r,n.p,4,float(r.art(3)));break;
        }
    }
}
void dashArts(Run& r){
    // Prime Veil Gate before Black Ink inspects the same Dodge. Only
    // the delayed hit follows the ground marker.
    if(r.pilot==7&&r.art(3)){markRing(r,r.p,6,2);traceAt(r,r.p,.6f);}
    signatureDash(r);
    relicDash(r);
    if((r.pilot==0&&r.art(1))||(r.pilot==4&&r.art(1))||(r.pilot==6&&r.art(3))){
        for(int i=0;i<3;++i)traceAt(r,r.p+r.dashDir*(2.7f*i),.6f,r.pilot==6);
    }
    if(r.pilot==1&&r.art(2))markRing(r,r.p,float(r.art(2)),0,true);
    if(r.pilot==2&&r.art(2))traceAt(r,r.p,.6f);
    if(r.pilot==3&&r.art(2)){
        lightning(r,r.p,r.art(2),29);
        // Echo the discharge between the two banks. The tether never
        // conducts through a wall, and a second dodge cannot reuse it.
        if(wideFen(r.act)&&r.line.ember>0&&!r.signature.lock&&len2(r.p-r.signature.origin)>=16&&
            !crossesWall(r.act,r.p,r.signature.origin,.05f)){
            r.signature.lock=r.line.ember;
            emit(r,Chain,r.p,1,r.signature.origin);
            lightning(r,r.signature.origin,2,29);
        }
    }
    if(wideFen(r.act)&&r.pilot==4&&r.art(7)){
        r.line.ember=r.power.ticks&&len2(r.p-r.power.focus)<=sq(powerRadius(r))?1.f:0.f;
    }
    if(wideFen(r.act)&&r.pilot==5&&r.art(1)&&r.line.streak>=2&&r.line.ember>0){
        for(int i=0;i<r.nEnemies;++i){
            const auto& e=r.enemies[i];
            if(e.uid!=r.line.target||e.hp<=0||dot(e.p-r.p,r.dashDir)>=0||
               len2(e.p-r.p)>49||crossesWall(r.act,r.p,e.p,.05f))continue;
            const V center=e.p;
            const int charges=r.line.streak;
            r.line.streak=0;r.line.ember=0;
            pulse(r,center,4,25.f*charges);
            break;
        }
    }
    if(r.pilot==5&&r.art(3)){
        pulse(r,r.p,4,r.art(3)*(r.hp<.35f*r.maxHp?2.f:1.f));
    }
}
void castArts(Run& r,V startPoint,V target){
    if(r.pilot==3){r.signature.origin=startPoint;r.line.ember=4;r.signature.lock=0;}
    relicCast(r);
    if(r.charm==6&&r.pilot!=8)pulse(r,startPoint,6,96,false,true);
    if(r.charm==7&&r.pilot!=8)spread(r,startPoint,6,27,30,-1,0,1);
    switch(r.pilot){
    case 0:
        if(r.art(2)){
            int countTargets=0;
            for(int i=0;i<r.nEnemies;++i)countTargets+=r.enemies[i].hp>0&&len2(r.enemies[i].p-r.p)<=36;
            protect(r,float(r.art(2)*lower(5,countTargets)));
        }
        break;
    case 1:
        if(r.art(1)){r.line.ember=lower(r.shield,12.f);r.shield-=r.line.ember;}
        break;
    case 2:if(r.art(1))markRing(r,target,float(r.art(1)),0,true);break;
    case 3:
        if(r.art(0))lightning(r,target,r.art(0),34);
        if(r.art(1))traceAt(r,startPoint,.8f);
        break;
    case 6:if(r.art(0))traceAt(r,target,1);break;
    case 8:
        if(r.art(2))protect(r,float(r.art(2)*legion(r).size));
        break;
    }
}
void shiftArts(Run& r,const Input& input){
    relicShift(r);
    // Prepare Grace before its verdict and count the prey of Judgment
    // before a lethal wound spend can remove an eligible target.
    if(r.pilot==4&&r.art(2))blaze(r,r.p,float(r.art(2)),4);
    if(r.pilot!=7)signatureShift(r,input.hasTarget?input.target-r.p:input.aim);
    if(r.charm==8&&r.pilot!=8)blaze(r,r.p,8,5);
    switch(r.pilot){
    case 0:riposte(r);break;
    case 1:if(r.art(3))traceAt(r,r.p,.8f);break;
    case 5:if(r.art(2)){heal(r,float(r.art(2)));pulse(r,r.p,5,85);}break;
    case 6:{
        if(wideFen(r.act))for(int j=0;j<4;++j){
            const auto& node=r.line.nodes[j];
            if(node.life>0&&len2(node.p-r.p)<=sq(shiftRadius(r))&&
               !crossesWall(r.act,r.p,node.p,.05f))breakCrystal(r,j);
        }
        if(r.art(1)){
            auto* foe=nearest(r,r.p);
            V aim=input.hasTarget?input.target:foe?foe->p:r.p+r.dir;
            V end=constrainRoom(r,r.p+normal(aim-r.p,r.dir)*15);
            AreaFusion area{r.p};
            for(int j=1;j<=5;++j)emit(r,PowerWave,r.p+(end-r.p)*(j*.2f),1.65f,end,{0,1});
            for(int j=0;j<r.nEnemies;++j){
                auto& e=r.enemies[j];
                if(e.hp>0&&segment(e.p,r.p,end)<sq(1.65f+e.r)){
                    hit(r,e,float(r.art(1)));e.chill=higher(e.chill,3.f);area.consider(r,e);
                }
            }
            area.resolve(r);
        }
        break;
    }
    case 7:
        if(r.art(2)){
            int marked=0;
            for(int j=0;j<r.nEnemies;++j)marked+=r.enemies[j].hp>0&&r.enemies[j].mark>0&&touchesDisc(r.p,shiftRadius(r),r.enemies[j].p,r.enemies[j].r);
            if(marked)heal(r,float(lower(5,marked)*r.art(2)));
        }
        signatureShift(r,input.aim);
        break;
    case 8:{
        int bones=0;
        for(const auto& pet:r.skill.minions)if(pet.life>0)++bones;
        if(r.art(1)){
            int used=0;
            for(auto& n:r.line.nodes)if(n.life>0){
                n.life=0;++used;
                pulse(r,n.p,4,float(r.art(1)),false,false,BoneBurst,2);
                if(r.charm==8)blaze(r,n.p,4,5);
            }
            if(wideFen(r.act)&&!bones&&used)decay(r.power.cooldown,float(lower(2,used)));
            if(used&&r.hollow())protect(r,float(lower(3,used)*(legendary(r.gear,5)?2:1)));
        }
        // Check the army before Ossuary consumes it, never after.
        if(r.art(3)){
            spread(r,r.p,r.art(3),25,35,-1,0,1);
            if(!bones){
                decay(r.dashCD,2.f);
                emit(r,PowerWave,r.p,7);
            }
        }
        break;
    }
    }
}
