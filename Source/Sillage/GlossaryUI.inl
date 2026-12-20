// The hand gives the rule. This line reports the current state or a
// measured change on the inspected seat. Never recommend a second pick.
FString offerFact(int id,const flight::Run& after)const{
    using namespace flight;
    auto change=[&](float a,float b){return measure(a)+TEXT(" → ")+measure(b);};
    auto currentShield=[&]{
        return FString(runeName(Guard))+TEXT("   ")+measure(r.shield)+TEXT(" / ")+measure(r.shieldCap());
    };
    if(id==DeepReserve)return cardLink(id)+TEXT(" → ")+measure(after.shield)+TEXT(" / ")+measure(after.shieldCap());
    if((id>=25&&id<=34)||id==56){
        const auto current=powerStats(r),future=powerStats(after);
        return fr(Powers[r.pilot].name)+TEXT("   ")+change(current.damage,future.damage)+
            lang(TEXT(" damage   •   "),TEXT(" dégâts   •   "))+change(current.delay,future.delay)+
            TEXT(" s     /     ")+fr(Skills[r.pilot].name)+TEXT("   ")+change(techniqueDelay(r),techniqueDelay(after))+TEXT(" s");
    }
    if(id==22&&r.pending!=9){
        return FString(runeName(Guard))+TEXT("   ")+change(r.shield,FMath::Min(r.shieldCap(),r.shield+float(after.rankValue(id))))+
            TEXT(" / ")+measure(r.shieldCap())+lang(TEXT(" from this effect"),TEXT(" avec cet effet"));
    }
    if(id==53)return FString(runeName(Precision))+FString(TEXT("   •   "))+measure(r.hp)+TEXT(" / ")+measure(r.maxHp)+
        lang(TEXT(" HP   •   Guaranteed at ≤ "),TEXT(" PV   •   Garanti à ≤ "))+measure(hpThreshold(after.maxHp,after.rankValue(53)))+
        lang(TEXT(" HP"),TEXT(" PV"));
    if(id==8)return FString(lang(TEXT("Critical Strike Chance   •   Auto-aim   "),TEXT("Chance de Coup critique   •   Visée auto   ")))+
        change(100*critChance(r,false),100*critChance(after,false))+TEXT("%");
    if(id==39)return FString(lang(TEXT("Burn on a marked enemy   •   "),TEXT("Brûlure sur cible marquée   •   ")))+
        change(burnRate(r,true),burnRate(after,true))+lang(TEXT(" damage/s before Mark"),TEXT(" dégâts/s avant Marque"));
    if(id==47||id==54){
        FString life=FString(lang(TEXT("HP   "),TEXT("PV   ")))+measure(r.hp)+TEXT(" / ")+measure(r.maxHp)+
            TEXT(" → ")+measure(after.hp)+TEXT(" / ")+measure(after.maxHp);
        if(after.shield>r.shield)life+=TEXT("   •   ")+currentShield()+TEXT(" → ")+measure(after.shield);
        return life;
    }
    if(id==50&&r.act.active)return FString(lang(TEXT("Main encounters left   "),TEXT("Combats principaux restants   ")))+num(3-threeBits(r.act.done>>1))+TEXT(" / 3");
    if(id==51||id==52){
        const bool active=id==51?forcedMarchZone(r):r.velocity.x*r.velocity.x+r.velocity.y*r.velocity.y<1;
        if(!active)return id==51?FString(lang(TEXT("Outside the bonus zone   •   Current speed "),TEXT("Hors de la zone du bonus   •   Vitesse actuelle ")))+measure(stride(r))+TEXT(" m/s"):
            FString(lang(TEXT("Moving too fast   •   Current speed "),TEXT("Trop rapide   •   Vitesse actuelle ")))+
            measure(std::sqrt(r.velocity.x*r.velocity.x+r.velocity.y*r.velocity.y))+TEXT(" m/s");
        return FString(lang(TEXT("Active here   •   Attacks/s   "),TEXT("Actif ici   •   Attaques/s   ")))+change(attackRate(r),attackRate(after));
    }
    if(id==58)return FString(lang(TEXT("Revivals left   "),TEXT("Résurrections restantes   ")))+
        num(r.perks[58]-r.rules.spent)+TEXT(" → ")+num(after.perks[58]-r.rules.spent);
    if(id==24||id==QuickReprieve)return cardLink(QuickReprieve);
    if(id==20)return FString(runeName(Roll))+TEXT("   •   ")+change(dodgeDelay(r),dodgeDelay(after))+TEXT(" s");
    if(classArt(id)){
        const int art=id-NPerks;
        if(r.pilot==2&&!art)return lang(TEXT("Distance is measured on impact."),TEXT("Distance mesurée à l’impact."));
        if(r.pilot==2&&art==5)return lang(TEXT("Mark must be active before the hit."),TEXT("La Marque doit précéder l’impact."));
        if(r.pilot==5&&art==1)return lang(TEXT("Striking a new primary target resets your Stacks."),TEXT("Changer de cible principale remet les cumuls à zéro."));
        if(r.pilot==7&&art==4)return lang(TEXT("Transferred Stacks round down. An ally can apply Mark."),TEXT("Cumuls transmis arrondis à l’inférieur. La Marque peut venir d’un allié."));
        if(r.pilot==8&&art==1){
            const auto army=legionStatus(r);
            const int bones=army.bones,standing=army.active;
            FString line=FString(lang(TEXT("Bones   "),TEXT("Os   ")))+num(bones)+TEXT(" / 4")+
                lang(TEXT("   •   Active Skeletons   "),TEXT("   •   Squelettes actifs   "))+num(standing)+TEXT(" / 5");
            const float saved=standing?0.f:FMath::Min(r.power.cooldown,float(FMath::Min(2,bones)));
            if(saved>.005f)line+=TEXT("   •   ")+fr(Powers[8].name)+TEXT("   ")+change(r.power.cooldown,r.power.cooldown-saved)+TEXT(" s");
            return line;
        }
        if(r.pilot==8&&(art==4||art==5||art>=8)){
            const int count=legionStatus(r).active;
            return FString(lang(TEXT("Active Skeletons   "),TEXT("Squelettes actifs   ")))+num(count)+TEXT(" / 5");
        }
        if(artMeasure(r.pilot,art)==ArtMeasure::Shield||(r.pilot==4&&!art)||(r.pilot==1&&art==1))return currentShield();
    }
    return rankLine(id,r.stack(id),true);
}
void glossary(int slot){
    using namespace flight;
    const int id=r.choice[slot];
    // One lazily allocated scratch record. Nothing is sent or chosen.
    if(!u.cardPreview.IsValid())u.cardPreview=MakeShared<flight::Run>();
    auto& after=*u.cardPreview;
    projectRank(r,id,after);
    int fromTeam=0;
    if(u.lobby.playing)for(int i=0;i<4;++i)
        if(i!=u.lobby.seat&&(u.lobby.mask&(1<<i)))fromTeam|=u.lobby.party[i].pose.elements;
    const int missing=needs(id)&~elements(r);
    Color flag=jade;
    FString state=r.stack(id)==2?lang(TEXT("Final rank"),TEXT("Dernier rang")):
        r.stack(id)?lang(TEXT("Upgrade"),TEXT("Amélioration")):lang(TEXT("New"),TEXT("Nouveau"));
    FString fact=offerFact(id,after);
    if((id==29&&r.pilot==8)||((id==22||id==32||id==50||id==DeepReserve)&&r.pending==9)||
       (id==50&&r.act.active&&(r.act.done&14)==14)){
        flag=ember;state=lang(TEXT("Inactive"),TEXT("Inactif"));
        if(id==29)fact=lang(TEXT("Skeletons cannot intercept shots."),TEXT("Les Squelettes ne peuvent pas intercepter les tirs."));
        else if(id!=50||r.pending==9)fact=runeText(Guard,r);
    }else if(!hasCardSource(r,id,fromTeam)){
        state=lang(TEXT("Missing source"),TEXT("Source absente"));flag=amber;
        const int left=missing&~(fromTeam&(id==39?GivesMark:7));
        fact=id==38?lang(TEXT("Only your own Lightning can trigger this effect."),TEXT("Seule votre Foudre peut déclencher cet effet.")):
             left==3?lang(TEXT("Requires both Burn and Chill."),TEXT("Brûlure et Givre nécessaires.")):
             left==5?lang(TEXT("Requires your Burn and a Mark."),TEXT("Votre Brûlure et une Marque sont nécessaires.")):
             left==1?lang(TEXT("Burn required."),TEXT("Brûlure nécessaire.")):
             left==2?lang(TEXT("Chill required."),TEXT("Givre nécessaire.")):lang(TEXT("Mark required."),TEXT("Marque nécessaire."));
    }else if(missing){
        state=lang(TEXT("Ally source"),TEXT("Source alliée"));flag=hex(0x9cceff);
    }
    int bits=cardTerms(id);
    if(wordFocus&bits)bits=wordFocus;
    u.glossaryMask=bits;
    tablet(143,592,1314,163,opacity(ink,.98f),brass);
    diamond(166,619,6,flag);
    label(fr(cardInfo(id).name),184,619,23,gilding,0,240);
    label(fact,440,619,21,pearl,0,810);
    label(state,1430,619,21,flag,1,165);
    box(164,643,1272,1,steel);
    if(!bits){
        const auto line=classArt(id)?fr(Pilots[r.pilot].name)+TEXT("   •   ")+cardCue(id):cardCue(id);
        label(line,800,671,22,jade,.5f,1216);
        label(rankEffect(id,true),800,714,21,pearl,.5f,1216);
        return;
    }
    int columns=0,col=0;
    for(int t=1;t<=LastRune;t*=2)columns+=bool(bits&t);
    const float cell=1280.f/FMath::Min(columns,3);
    // Keep the personal resource visible before generic timing terms.
    // The owner can inspect the remaining words by hover or with F / RB.
    const int resources=BoneSign|StackSign|CrystalSign|OverhealSign|BleedSign;
    for(int pass=0;pass<2;++pass)for(int t=1;t<=LastRune&&col<3;t*=2)if((bits&t)&&bool(t&resources)==(pass==0)){
        const float left=160+cell*col++;
        if(col>1)box(left,658,1,79,steel);
        runeIcon(t,left+27,668);
        const auto projected=runeText(t,after,id,after.stack(id));
        FString caption=runeName(t);
        if(projected!=runeText(t,r))caption+=lang(TEXT("   •   If chosen"),TEXT("   •   Après choix"));
        label(caption,left+50,668,22,runeTone(t),0,cell-63);
        cardParagraph(projected,left+15,695,20,cell-29,57,pearl,0,false);
    }
}
