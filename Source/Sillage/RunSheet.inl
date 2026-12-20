// This page describes the next release, not averaged damage against a dummy.
// The two handed swings, manual aim and current timers change independently.
void weaponReading(){
    const auto w=flight::attackProfile(r);
    const int phase=r.signature.strikes;
    const int front=w.count+r.rankValue(0);
    const bool solo=!u.lobby.playing||FMath::CountBits(uint32(u.lobby.mask))==1;
    auto item=[&](int i,const FString& labelText,const FString& value,Color tone){
        brief(1070,342+61*i,431,labelText,value,tone);
    };
    const auto sec=TEXT(" s");
    const float base=flight::volleyScale(r,front/2,front,solo,phase)*w.frontShot(front/2,front);
    const auto none=FString(TEXT("—"));
    const float close=flight::meleeDamage(r,flight::meleeForce(r,w.damage),false);
    item(0,lang(TEXT("Melee base"),TEXT("Base en mêlée")),w.arc.x?measure(close):none,pearl);
    item(1,lang(TEXT("Melee reach"),TEXT("Portée en mêlée")),w.arc.x?measure(w.arc.x)+TEXT(" m"):none,pearl);
    item(2,lang(TEXT("Centre shot base"),TEXT("Base du tir central")),front?measure(flight::shotDamage(r,base,true,false)):none,jade);
    item(3,lang(TEXT("Shots  •  Front / rear"),TEXT("Tirs  •  Avant / arrière")),num(front+int(r.pilot==3&&r.art(5)>0))+TEXT(" / ")+num(r.rankValue(1)),pearl);
    item(4,lang(TEXT("Initial speed"),TEXT("Vitesse initiale")),front||r.rankValue(1)?measure(w.speed*flight::missileSpeed(r))+TEXT(" m/s"):none,pearl);
    item(5,lang(TEXT("Next interval"),TEXT("Intervalle suivant")),measure(flight::attackInterval(r,phase))+sec,amber);
    const auto timer=[&](float seconds){
        return seconds>0?measure(seconds)+sec:FString(lang(TEXT("Ready"),TEXT("Prêt")));
    };
    switch(r.pilot){
    case 0:item(6,lang(TEXT("Next swing"),TEXT("Frappe suivante")),num(phase+1)+TEXT(" / 3"),phase==2?amber:pearl);break;
    case 1:item(6,lang(TEXT("Heavy shot"),TEXT("Tir lourd")),phase?
        lang(TEXT("Loaded"),TEXT("Armé")):lang(TEXT("On axe hit"),TEXT("À l’impact de hache")),phase?amber:fog);break;
    case 2:item(6,lang(TEXT("Piercing Shield"),TEXT("Bouclier de traversée")),timer(r.signature.lock),jade);break;
    case 3:item(6,lang(TEXT("Orb pair window"),TEXT("Paire d’orbes")),r.line.guard>0?measure(r.line.guard)+sec:none,jade);break;
    case 4:item(6,lang(TEXT("Hammer burst"),TEXT("Explosion du marteau")),measure(flight::hammerBurst(r))+
        TEXT("  /  ")+measure(flight::hammerRadius(r))+TEXT(" m"),amber);break;
    case 5:item(6,lang(TEXT("Next swing"),TEXT("Frappe suivante")),phase?
        lang(TEXT("Return"),TEXT("Revers")):lang(TEXT("Opening"),TEXT("Taille")),phase?amber:pearl);break;
    case 6:item(6,lang(TEXT("Centre shard hits"),TEXT("Cibles de l’éclat central")),num(1+flight::projectilePierce(r)+flight::shardPierce(r)),jade);break;
    case 7:item(6,lang(TEXT("Melee healing"),TEXT("Soin en mêlée")),timer(r.signature.lock),jade);break;
    case 8:item(6,lang(TEXT("Order remaining"),TEXT("Ordre restant")),r.line.ember>0?measure(r.line.ember)+sec:none,jade);break;
    }
    cardParagraph(lang(TEXT("Base damage for the next attack, before Critical Strikes, item bonuses on hit and enemy modifiers."),
        TEXT("Dégâts de base de la prochaine attaque, avant Coup critique, bonus d’objet à l’impact et effets sur la cible.")),1070,787,19,432,70,fog,0,false);
}
void liveBenefits(){
    const auto current=flight::EquipmentReading::capture(r);
    const auto now=flight::powerStats(r);
    const auto chance=flight::criticalSources(r);
    const auto sec=TEXT(" s");
    auto clockText=[&](float left,float period){return measure(left)+TEXT(" / ")+measure(period)+sec;};
    auto pct=[&](float amount){return measure(amount)+TEXT(" %");};
    title(lang(TEXT("Cooldowns"),TEXT("Recharges")),93,274,34,amber);
    title(lang(TEXT("Conditions"),TEXT("Conditions")),583,274,34,amber);
    title(lang(TEXT("Sources"),TEXT("Sources")),1070,274,34,amber);
    auto row=[&](int col,int index,const FString& labelText,const FString& value,Color tone){
        brief(col==0?93:col==1?583:1070,343+index*61,427,labelText,value,tone);
    };
    row(0,0,fr(flight::Powers[r.pilot].name),clockText(r.power.cooldown,now.delay),amber);
    row(0,1,fr(flight::Skills[r.pilot].name),clockText(r.skill.cooldown,flight::techniqueDelay(r)),jade);
    row(0,2,runeName(Roll),clockText(r.dashCD,flight::dodgeDelay(r)),pearl);
    row(0,3,lang(TEXT("Next attack"),TEXT("Prochaine attaque")),measure(FMath::Max(0.f,r.fire))+sec,pearl);
    if(r.pilot==8){
        row(0,4,lang(TEXT("Skeleton damage"),TEXT("Dégâts du Squelette")),measure(now.damage),amber);
        const int active=flight::legionStatus(r).active;
        row(0,5,lang(TEXT("Active Skeletons"),TEXT("Squelettes actifs")),num(active)+TEXT(" / 5"),jade);
    }else{
        row(0,4,lang(TEXT("Power damage / hit"),TEXT("Pouvoir par impact")),measure(now.damage),amber);
        if(now.damage!=now.finish)row(0,5,lang(TEXT("Final hit"),TEXT("Dernier impact")),measure(now.finish),amber);
        else row(0,5,SKY_TEXT("Nombre d’impacts"),num(now.beats),amber);
    }
    row(0,6,runeName(FocusSign),num(flight::focusRanks(r)),jade);
    auto timed=[&](int index,const FString& name,float left){
        row(1,index,name,left>0?measure(left)+sec:FString(TEXT("—")),left>0?jade:fog);
    };
    timed(0,runeName(HasteSign),r.frenzy);
    timed(1,runeName(InvulnerabilitySign),r.invuln);
    auto conditional=[&](int index,int id,bool active){
        row(1,index,fr(flight::Perks[id].name),active?FString(TEXT("+"))+pct(float(r.rankValue(id)))+
            lang(TEXT(" Attack Speed"),TEXT(" vit. d’attaque")):FString(lang(TEXT("Inactive"),TEXT("Inactif"))),active?jade:fog);
    };
    if(r.perks[51]&&!r.slow)conditional(2,51,flight::forcedMarchZone(r));
    else timed(2,lang(TEXT("Time dilation"),TEXT("Temps ralenti")),r.slow);
    if(r.perks[52]&&!r.blessed)conditional(3,52,r.velocity.x*r.velocity.x+r.velocity.y*r.velocity.y<1);
    else timed(3,fr(flight::Skills[4].name),r.blessed);
    timed(4,lang(TEXT("Affix Cooldown"),TEXT("Recharge d’affixe")),r.modLock);
    if(flight::dodgeCritical(r)){
        row(1,5,lang(TEXT("Melee Critical Strike"),TEXT("Coup critique en mêlée")),TEXT("100 %"),jade);
    }else if(r.pilot==5&&r.art(0)){
        const bool active=r.pending!=9&&r.hp<r.maxHp*.5f;
        const auto amount=r.pending==9?FString(lang(TEXT("No Shield"),TEXT("Sans Bouclier"))):active?(r.line.guard>0?measure(r.line.guard)+sec:FString(lang(TEXT("Ready"),TEXT("Prêt")))):
            FString(TEXT("< "))+measure(r.maxHp*.5f)+lang(TEXT(" HP"),TEXT(" PV"));
        row(1,5,fr(flight::Arts[5][0].card.name),amount,active?jade:pearl);
    }else row(1,5,lang(TEXT("Missing HP"),TEXT("PV manquants")),measure(r.maxHp-r.hp),pearl);
    row(1,6,lang(TEXT("Current Shield"),TEXT("Bouclier actuel")),measure(r.shield)+TEXT(" / ")+measure(r.shieldCap()),jade);
    row(2,0,lang(TEXT("Gear damage"),TEXT("Dégâts d’équipement")),pct(current.damageBonus),jade);
    row(2,1,lang(TEXT("Base + talents"),TEXT("Base + talents")),pct(100*(chance.base+chance.talent)),pearl);
    row(2,2,fr(flight::Meta[15].name),pct(100*chance.dagger),pearl);
    row(2,3,lang(TEXT("Helmet"),TEXT("Heaume")),pct(100*chance.helmet),pearl);
    row(2,4,lang(TEXT("Manual aim bonus"),TEXT("Bonus de visée")),pct(100*chance.manualBonus),pearl);
    row(2,5,lang(TEXT("Auto-aim factor"),TEXT("Facteur auto")),TEXT("× ")+measure(chance.autoFactor),pearl);
    row(2,6,fr(flight::Perks[53].name),r.perks[53]?TEXT("≤ ")+pct(float(r.rankValue(53)))+lang(TEXT(" HP"),TEXT(" PV")):FString(TEXT("—")),chance.certain?amber:jade);
    label(lang(TEXT("Remaining / next use"),TEXT("Temps restant / prochain usage")),93,785,21,jade,0,427);
    label(lang(TEXT("Active bonuses and time left"),TEXT("Bonus actifs et temps restant")),583,785,21,jade,0,427);
    cardParagraph(lang(TEXT("Critical Strike Chance in percentage points, then the auto-aim factor. Maximum 100%."),
        TEXT("Chance de Coup critique en points, puis facteur de visée automatique. Maximum 100 %.")),1070,785,20,431,71,fog,0,false);
}
