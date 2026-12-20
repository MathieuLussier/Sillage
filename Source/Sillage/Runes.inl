// One pass at impact, before a combo consumes statuses. Only a primary hit
// can restore resources. No queued hit or RNG consumption from an affix.
float runeHit(Run& r,const Enemy& e,bool direct,bool crit,bool reaction,int family){
    if(!r.imprint.schema)return 1;
    const float distance=len2(r.p-e.p);
    const bool test[]={e.burn>0,e.chill>0,e.mark>0,e.hp<e.maxHp*.4f,e.hp>=e.maxHp*.8f,
        distance<=16,distance>16,r.shield>0,r.hp<r.maxHp*.5f,r.skill.active>0||r.skill.cooldown>0,
        e.elite>=0||e.type>=15,r.dashCD>0};
    const bool source[]={direct,!direct,crit,family==MinionHit,reaction||family==FusionHit};
    int bonus=0,gain[5]={};
    for(const auto& slot:r.imprint.slots)for(auto x:slot.lines)if(x){
        const int code=(x>>8)-1;
        if(code<0||code>=120||!test[code/10])continue;
        const int effect=code%10,value=x&255;
        if(effect<5){if(source[effect])bonus+=value;}
        else if(direct&&!reaction&&r.modLock<=0)gain[effect-5]+=value;
    }
    if(gain[0]||gain[1]||gain[2]||gain[3]||gain[4]){
        r.modLock=1.5f;
        if(gain[0])protect(r,lower(8.f,gain[0]*.2f));
        if(gain[1])heal(r,lower(4.f,gain[1]*.1f));
        decay(r.dashCD,lower(.5f,gain[2]*.01f));
        decay(r.skill.cooldown,lower(1.f,gain[3]*.02f));
        decay(r.power.cooldown,lower(1.f,gain[4]*.02f));
    }
    return 1+.01f*lower(bonus,65);
}
