// A target carries its elements across seats. The hero completing the pair
// owns the pulse. It never consumes a skill, a status or a second attack roll.
inline int pairing(const Enemy& e){
    return e.burn>0&&e.chill>0?SteamBurst:e.chill>0&&e.mark>0?StarPrison:e.mark>0&&e.burn>0?SoulFire:0;
}
// First pair in a window stays the base for compatibility with old
// saves. The two following pairs (cyclic order) have independent timers.
// Another hero may combine two different elements on the same body, but
// that cannot let a third hero bypass the first 0.8 second exclusion.
inline int fusionLock(const Enemy& e,int kind){
    const int key=kind-SteamBurst+1;
    if(key==e.reactionType)return e.reactionTime;
    return key==1+e.reactionType%3?e.nextReaction:e.lastReaction;
}
inline void registerFusion(Enemy& e,int key){
    if(!e.reactionTime&&!e.nextReaction&&!e.lastReaction)e.reactionType=key;
    if(key==e.reactionType)e.reactionTime=48;
    else if(key==1+e.reactionType%3)e.nextReaction=48;
    else e.lastReaction=48;
}
inline void advanceFusions(Enemy& e){
    if(e.reactionTime)--e.reactionTime;
    if(e.nextReaction)--e.nextReaction;
    if(e.lastReaction)--e.lastReaction;
}
void fuse(Run& r,Enemy& source){
    auto& state=r.resonance;
    if(state.lock||source.hp<=0||(source.type==20&&source.age<Entrance&&r.act.active))return;
    const int kind=pairing(source);
    if(!kind||fusionLock(source,kind))return;
    state.fusion=uint8_t(1+kind-SteamBurst);
    state.lock=96;
    const V centre=source.p;
    emit(r,kind,centre,3,{},normal(centre-r.p));
    int sparks=0;
    for(int i=0;i<r.nEnemies;++i){
        auto& e=r.enemies[i];
        if(e.hp<=0||!touchesDisc(centre,3,e.p,e.r)||(e.type==20&&e.age<Entrance&&r.act.active))continue;
        // Overlapping casts can still trigger a different recipe, or
        // the same one on a different pack. Never stack four copies on a boss.
        if(fusionLock(e,kind))continue;
        registerFusion(e,state.fusion);
        const bool mob=e.type<15&&e.elite<0;
        if(kind==SteamBurst){
            if(mob)e.vel=normal(e.p-centre,normal(centre-r.p))*18;
            hit(r,e,48,false,false,true,FusionHit);
        }else if(kind==StarPrison){
            if(mob){e.rush=e.warn=0;e.vel={};}
            e.chill=higher(e.chill,3.f);
            hit(r,e,26,false,false,true,FusionHit);
        }else{
            // Existing burns keep their owner's attribution.
            if(e.burn<=0)ignite(r,e,3);
            if(sparks++<3)protect(r,2);
            hit(r,e,20,false,false,true,FusionHit);
        }
    }
}

// A simultaneous area selects its closest eligible centre by distance
// then spawn ID, after each target has received the triggering effect.
// Nothing from the resulting Fusion can change that area's target list.
struct AreaFusion {
    V centre;
    Enemy* choice=nullptr;
    float best=0;
    void consider(const Run& r,Enemy& e){
        if(r.resonance.lock||e.hp<=0||(e.type==20&&r.act.active&&e.age<Entrance))return;
        const int kind=pairing(e);
        if(!kind||fusionLock(e,kind))return;
        const float distance=len2(centre-e.p);
        if(!choice||distance<best||(distance==best&&e.uid<choice->uid)){
            best=distance;choice=&e;
        }
    }
    void resolve(Run& r)const{if(choice)fuse(r,*choice);}
};
