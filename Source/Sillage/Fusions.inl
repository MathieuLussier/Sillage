// A target carries its elements across seats. The hero completing the pair
// owns the pulse. It never consumes a skill, a status or a second attack roll.
inline int pairing(const Enemy& e){
    return e.burn>0&&e.chill>0?SteamBurst:e.chill>0&&e.mark>0?StarPrison:e.mark>0&&e.burn>0?SoulFire:0;
}
void fuse(Run& r,Enemy& source){
    auto& state=r.resonance;
    if(state.lock||source.hp<=0||(source.type==20&&source.age<Entrance&&r.act.active))return;
    const int kind=pairing(source);
    if(!kind||(source.reactionTime&&source.reactionType==kind-SteamBurst+1))return;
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
        if(e.reactionTime&&e.reactionType==state.fusion)continue;
        e.reactionTime=48;e.reactionType=state.fusion;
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
