int preview()const{return u.lobby.playing?u.lobby.chosen:u.previewCard;}
bool confirmed()const{return u.lobby.playing&&(u.lobby.answered&(1<<u.lobby.seat))!=0;}
void previewChoice(int slot){
    request(Action::PreviewCard,preview()==slot?-1:slot);
}
// The offer, collection and run inventory resolve the same bilingual templates.
const flight::Text& cardInfo(int id)const{
    if(id>=flight::ArtEnd)return flight::CommonTools[id-flight::ArtEnd];
    return id<flight::NPerks?flight::Perks[id]:flight::Arts[r.pilot][id-flight::NPerks].card;
}
FString roleTag(int id)const{
    const TCHAR* roles[]={
        lang(TEXT("Attack"),TEXT("Attaque")),lang(TEXT("Defense"),TEXT("Défense")),
        lang(TEXT("Mobility"),TEXT("Mobilité")),lang(TEXT("Control"),TEXT("Contrôle")),
        lang(TEXT("Support"),TEXT("Soutien")),lang(TEXT("Utility"),TEXT("Utilité"))};
    return roles[int(flight::cardRole(r.pilot,id))];
}
FString cardLink(int id)const{
    if(id==flight::DeepReserve)
        return runeName(Guard)+FString(TEXT("   "))+measure(r.shield)+TEXT(" / ")+measure(r.shieldCap());
    if(id==flight::QuickReprieve)
        return fr(flight::Powers[r.pilot].name)+TEXT("   •   ")+measure(r.power.cooldown)+
            lang(TEXT(" s remaining"),TEXT(" s restantes"));
    return {};
}
FString artDescription(int pilot,int index,int rank)const{
    const auto& art=flight::Arts[pilot][index];
    const int value=art.amount[FMath::Clamp(rank,1,flight::MaxRank)-1];
    FString text=fr(art.card.desc).Replace(TEXT("{n}"),*num(value));
    if(value==1&&pilot==8){
        text.ReplaceInline(TEXT("1 Squelettes"),TEXT("1 Squelette"));
        text.ReplaceInline(TEXT("1 Skeletons"),TEXT("1 Skeleton"));
    }
    return text;
}
FString rankAmount(int id,int rank,int hero)const{
    const int n=flight::rankValue(id,rank);
    if(id==8||id==21)return measure(n*.01f);
    if(id==6||id==23||id==24||id==34)return measure(n*.1f);
    if(id==45)return measure((hero==4?55.f:27.f)*.01f*n);
    return num(n);
}
FString rankEffect(int id,bool upgrading=false)const{
    using namespace flight;
    const bool previewing=upgrading||u.page==Page::Draft;
    const int rank=FMath::Clamp(r.stack(id)+int(previewing),1,cardCap(id));
    return effectAt(r,id,rank,previewing);
}
// A card in the Chronicles belongs to the inspected hero, even when
// another run is still resumable or the title screen has no active Act.
FString effectAt(const flight::Run& view,int id,int rank,bool previewing)const{
    using namespace flight;
    if(classArt(id))return artDescription(view.pilot,id-NPerks,rank);
    FString result=fr(cardInfo(id).desc);
    if(id==25&&view.pilot==8)result=lang(TEXT("Increase Skeleton attack range and the blast radius of {technique} by {n}%."),
        TEXT("Augmentez la portée des Squelettes et le rayon des explosions de {technique} de {n} %."));
    if(id==51&&!view.act.active)result=lang(TEXT("Beyond 16 m from the centre, gain 22% Movement Speed and {n}% Attack Speed."),
        TEXT("À plus de 16 m du centre, gagnez 22 % de vitesse de déplacement et {n} % de vitesse d’attaque."));
    if(id==50&&!view.act.active)result=lang(TEXT("Gain {n} Shield after each wave."),TEXT("Gagnez {n} de Bouclier à la fin de chaque vague."));
    result=bindActions(result,view.pilot);
    if(id<ArtEnd){
        const auto amount=rankAmount(id,rank,view.pilot);
        result.ReplaceInline(TEXT("{n}"),*amount);
        result.ReplaceInline(TEXT("{burn}"),*num(view.pilot==4&&(id==5||view.perks[5])?6:3));
        result.ReplaceInline(TEXT("{aura}"),*amount);
        result.ReplaceInline(TEXT("{radius}"),*measure(view.pilot==4?4.f:3.5f));
        if(id==47){
            const int gain=rankValue(id,rank)-(previewing?rankValue(id,rank-1):0);
            result.ReplaceInline(TEXT("{gain}"),*num(gain));
        }
        if(rankValue(id,rank)==1){
            result.ReplaceInline(TEXT("1 shots"),TEXT("1 shot"));
            result.ReplaceInline(TEXT("1 projectiles"),TEXT("1 projectile"));
            result.ReplaceInline(TEXT("1 more enemies"),TEXT("1 more enemy"));
            result.ReplaceInline(TEXT("1 ennemis de plus"),TEXT("1 ennemi de plus"));
            result.ReplaceInline(TEXT("1 distinct enemies"),TEXT("1 distinct enemy"));
            result.ReplaceInline(TEXT("1 ennemis distincts"),TEXT("1 ennemi distinct"));
        }
    }
    return result;
}
// The quantity shown on the card and in the guide is the same one that
// Run::art supplies to the simulation, including the eighth signature.
FString artScale(int hero,int art,int current,bool next,FString* caption=nullptr)const{
    const auto kind=flight::artMeasure(hero,art);
    using Metric=flight::ArtMeasure;
    const TCHAR* metricName=TEXT("");
    const TCHAR* unit=TEXT("");
    switch(kind){
    case Metric::Damage:metricName=lang(TEXT("Damage"),TEXT("Dégâts"));break;
    case Metric::Shield:metricName=lang(TEXT("Shield"),TEXT("Bouclier"));break;
    case Metric::Bolts:metricName=lang(TEXT("Lightning hits"),TEXT("Impacts de Foudre"));break;
    case Metric::Blades:metricName=lang(TEXT("Blades"),TEXT("Lames"));break;
    case Metric::Percent:
        metricName=hero==4&&art==0?lang(TEXT("Overheal converted"),TEXT("Sursoin converti")):
            hero==5&&art==8?lang(TEXT("Missing HP"),TEXT("PV manquants")):
            lang(TEXT("Bonus damage"),TEXT("Dégâts bonus"));
        unit=TEXT("%");break;
    case Metric::Duration:metricName=lang(TEXT("Duration"),TEXT("Durée"));unit=TEXT(" s");break;
    case Metric::Recovery:metricName=lang(TEXT("Cooldown cut"),TEXT("Recharge réduite de"));unit=TEXT(" s");break;
    case Metric::Range:metricName=lang(TEXT("Radius"),TEXT("Rayon"));unit=TEXT(" m");break;
    case Metric::Arrows:metricName=lang(TEXT("Arrows"),TEXT("Flèches"));break;
    case Metric::Targets:metricName=lang(TEXT("Targets"),TEXT("Cibles"));break;
    case Metric::Shards:metricName=lang(TEXT("Shards"),TEXT("Éclats"));break;
    case Metric::HitPoints:metricName=lang(TEXT("HP restored"),TEXT("PV rendus"));break;
    case Metric::Rays:metricName=lang(TEXT("Rays"),TEXT("Rayons"));break;
    case Metric::Axes:metricName=lang(TEXT("Axes"),TEXT("Haches"));break;
    case Metric::Bleed:metricName=lang(TEXT("Bleed DPS"),TEXT("Saignement/s"));break;
    case Metric::Shades:metricName=lang(TEXT("Shades"),TEXT("Ombres"));break;
    case Metric::Spirits:metricName=lang(TEXT("Spirits"),TEXT("Esprits"));break;
    case Metric::Servants:metricName=lang(TEXT("Skeletons"),TEXT("Squelettes"));break;
    }
    const auto& definition=flight::Arts[hero][art];
    FString result;
    if(caption)*caption=metricName;
    else result=FString(metricName)+TEXT("   ");
    if(current>0)result+=num(definition.amount[current-1])+unit;
    if(next&&current<flight::MaxRank){
        if(current>0)result+=TEXT(" → ");
        result+=num(definition.amount[current])+unit;
    }
    return result;
}
FString rankLine(int id,int rank,bool next,FString* caption=nullptr,int hero=-1)const{
    if(hero<0)hero=r.pilot;
    if(id>=flight::ArtEnd){
        if(caption)*caption=lang(TEXT("Availability"),TEXT("Disponibilité"));
        return lang(TEXT("Once per run"),TEXT("Une fois par partie"));
    }
    if(flight::classArt(id))return artScale(hero,id-flight::NPerks,rank,next,caption);
    const TCHAR* metric[]={
        lang(TEXT("Extra shots"),TEXT("Tirs ajoutés")),
        lang(TEXT("Rear shots"),TEXT("Tirs arrière")),
        lang(TEXT("Extra pierces"),TEXT("Cibles traversées")),
        lang(TEXT("Ricochets"),TEXT("Ricochets")),
        lang(TEXT("Homing strength"),TEXT("Guidage")),
        lang(TEXT("Burn damage %"),TEXT("Brûlure %")),
        lang(TEXT("Chill (s)"),TEXT("Givre (s)")),
        lang(TEXT("Lightning targets"),TEXT("Cibles foudroyées")),
        lang(TEXT("Auto-aim factor ×"),TEXT("Facteur de visée auto ×")),
        lang(TEXT("Knockback (m/s)"),TEXT("Recul (m/s)")),
        lang(TEXT("Speed and lifetime %"),TEXT("Vitesse et durée %")),
        lang(TEXT("Opening bonus %"),TEXT("Bonus initial %")),
        lang(TEXT("Execute below %"),TEXT("Exécution sous %")),
        lang(TEXT("Damage bonus %"),TEXT("Dégâts bonus %")),
        lang(TEXT("Shock chance %"),TEXT("Chance d’onde %")),
        lang(TEXT("Arrows"),TEXT("Flèches")),
        lang(TEXT("Collision damage"),TEXT("Dégâts de choc")),
        lang(TEXT("Burn radius (m)"),TEXT("Rayon de Brûlure (m)")),
        lang(TEXT("Chill radius (m)"),TEXT("Rayon de Givre (m)")),
        lang(TEXT("Reflection ×"),TEXT("Renvoi ×")),
        lang(TEXT("Cooldown cut %"),TEXT("Recharge réduite %")),
        lang(TEXT("Invulnerability (s)"),TEXT("Invulnérabilité (s)")),
        lang(TEXT("Shield"),TEXT("Bouclier")),
        lang(TEXT("Haste (s)"),TEXT("Hâte (s)")),
        lang(TEXT("Cooldown cut (s)"),TEXT("Gain (s)")),
        lang(TEXT("Radius bonus %"),TEXT("Rayon bonus %")),
        lang(TEXT("HP per hit"),TEXT("PV par cible")),
        lang(TEXT("Cooldown cut %"),TEXT("Recharge réduite %")),
        lang(TEXT("Hits to reset"),TEXT("Touches requises")),
        lang(TEXT("Blast damage"),TEXT("Dégâts de zone")),
        lang(TEXT("Lightning targets"),TEXT("Cibles foudroyées")),
        lang(TEXT("Chill (s)"),TEXT("Givre (s)")),
        lang(TEXT("Shield"),TEXT("Bouclier")),
        lang(TEXT("Damage ×"),TEXT("Dégâts ×")),
        lang(TEXT("Slow (s)"),TEXT("Ralenti (s)")),
        lang(TEXT("Blast damage"),TEXT("Dégâts de zone")),
        lang(TEXT("Arrows"),TEXT("Flèches")),
        lang(TEXT("Damage ×"),TEXT("Dégâts ×")),
        lang(TEXT("Burn (s)"),TEXT("Brûlure (s)")),
        lang(TEXT("Burn damage ×"),TEXT("Feu ×")),
        lang(TEXT("Homing shots"),TEXT("Tirs guidés")),
        lang(TEXT("Streak required"),TEXT("Série requise")),
        lang(TEXT("Pulse damage"),TEXT("Dégâts d’onde")),
        lang(TEXT("Haste (s)"),TEXT("Hâte (s)")),
        lang(TEXT("HP restored"),TEXT("PV rendus")),
        lang(TEXT("Aura damage"),TEXT("Dégâts d’aura")),
        lang(TEXT("HP per second"),TEXT("PV par seconde")),
        lang(TEXT("Max HP bonus"),TEXT("Bonus de PV max.")),
        lang(TEXT("Shield"),TEXT("Bouclier")),
        lang(TEXT("Extra reach (m)"),TEXT("Portée bonus (m)")),
        lang(TEXT("Shield"),TEXT("Bouclier")),
        lang(TEXT("Attack Speed %"),TEXT("Vitesse d’attaque %")),
        lang(TEXT("Attack Speed %"),TEXT("Vitesse d’attaque %")),
        lang(TEXT("Guaranteed at ≤ %"),TEXT("Critique si PV ≤ %")),
        lang(TEXT("HP restored"),TEXT("PV rendus")),
        lang(TEXT("Spirits"),TEXT("Esprits")),
        lang(TEXT("Casts per reset"),TEXT("Lancers par recharge")),
        lang(TEXT("Lightning targets"),TEXT("Cibles foudroyées")),
        lang(TEXT("Total revivals"),TEXT("Résurrections")),
        lang(TEXT("Blast damage"),TEXT("Dégâts de zone"))};
    static_assert(UE_ARRAY_COUNT(metric)==flight::NPerks);
    FString result=metric[id],unit;
    if(result.RemoveFromEnd(TEXT(" %")))unit=TEXT("%");
    else if(result.RemoveFromEnd(TEXT(" (s)")))unit=TEXT(" s");
    else if(result.RemoveFromEnd(TEXT(" (m)")))unit=TEXT(" m");
    else if(result.RemoveFromEnd(TEXT(" (m/s)")))unit=TEXT(" m/s");
    else if(result.RemoveFromEnd(TEXT(" ×")))unit=TEXT("×");
    if(caption){*caption=result;result.Reset();}
    else result+=TEXT("   ");
    auto amount=[&](int n){return rankAmount(id,n,hero);};
    if(rank)result+=amount(rank)+unit;
    if(next&&rank<flight::MaxRank){
        if(rank)result+=TEXT("   →   ");
        result+=amount(rank+1)+unit;
    }
    return result;
}
// Give long localized text a height budget as well as a width budget.
// y is the centre of the first line, matching paragraph and label.
int cardParagraph(const FString& str,float x,float y,float size,float fit,float room,Color co,float align=0,bool rich=true,int maximum=99,int hero=-1,float* fittedSize=nullptr){
    TArray<FString> words;
    str.ParseIntoArrayWS(words);
    TextRows rows;
    WordRunes codes;
    if(rich)identify(words,codes,hero);
    size=fitRows(words,codes,rows,size,fit,room,maximum);
    if(fittedSize)*fittedSize=size;
    return drawRows(codes,rows,x,y,size,fit,co,align,rich,true);
}
// Primary cue names the actual input or condition. Keep the value and
// the second quantity independent of translated punctuation and units.
FString cardCue(int id)const{
    using namespace flight;
    const auto powerKey=bind(Power)+TEXT("   •   ")+fr(Powers[r.pilot].name);
    const auto dodgeKey=bind(Dash)+TEXT("   •   ")+SKY_TEXT("Esquive");
    const auto skillKey=shiftKey()+TEXT("   •   ")+fr(Skills[r.pilot].name);
    const auto weaponHit=lang(TEXT("On a weapon hit"),TEXT("Quand votre arme touche"));
    if(classArt(id)){
        const int a=id-NPerks;
        if(r.pilot==5&&!a)return lang(TEXT("Land a melee hit"),TEXT("Touchez en mêlée"));
        if(r.pilot==5&&a==1)return lang(TEXT("Hit the same target within 2 s"),TEXT("Même cible dans les 2 s"));
        if(r.pilot==3&&a==3)return lang(TEXT("Last Lightning hit"),TEXT("Dernier impact de Foudre"));
        if(r.pilot==2&&!a)return lang(TEXT("Projectile hit"),TEXT("Impact de projectile"));
        if(r.pilot==2&&a==3)return lang(TEXT("On a kill"),TEXT("À l’élimination"));
        if(r.pilot==4&&a==3)return powerKey;
        if(r.pilot==8&&!a)return lang(TEXT("Walk over a Bone"),TEXT("Marchez sur un Os"));
        if(r.pilot==8&&a==2)return lang(TEXT("When you raise Skeletons"),TEXT("Quand vous levez des Squelettes"));
        if(r.pilot==0&&!a)return FString(lang(TEXT("Parry or "),TEXT("Parade ou ")))+fr(Skills[0].name);
        if(r.pilot==0&&a==3)return lang(TEXT("Parry or strike with Shield"),TEXT("Parez ou frappez sous Bouclier"));
        if(r.pilot==8&&a==4)return lang(TEXT("Sceptre hit"),TEXT("Impact du sceptre"));
        if(r.pilot==8&&a==5)return lang(TEXT("Every third bolt hit"),TEXT("Au 3e trait qui touche"));
        if(r.pilot==0&&a==5)return lang(TEXT("Third swing"),TEXT("Troisième frappe"));
        if(r.pilot==1&&a==5)return lang(TEXT("Heavy shot"),TEXT("Tir lourd"));
        if(r.pilot==5&&(a==4||a==5))return lang(TEXT("Second swing"),TEXT("Seconde frappe"));
        if(r.pilot==7&&a==5)return lang(TEXT("Returning blade"),TEXT("Retour de la lame"));
        switch(artAction(r.pilot,a)){
        case 'D':return dodgeKey;
        case 'S':return skillKey;
        case 'P':return powerKey;
        case 'H':return lang(TEXT("On healing"),TEXT("À chaque soin"));
        case 'K':return lang(TEXT("On a kill"),TEXT("À chaque élimination"));
        default:return weaponHit;
        }
    }
    if((id>=15&&id<25)||id==57)return dodgeKey;
    if((id>=25&&id<=34)||id==56)return powerKey;
    switch(id){
    case 2:case 3:case 4:case 10:case 12:case 13:return lang(TEXT("Weapon shots"),TEXT("Tirs de l’arme"));
    case 7:case 9:return lang(TEXT("Critical Strike"),TEXT("Coup critique"));
    case 8:return lang(TEXT("Auto-aim"),TEXT("Visée automatique"));
    case 11:return lang(TEXT("First hit on each target"),TEXT("Premier coup sur chaque cible"));
    case 35:case 36:return lang(TEXT("On a kill"),TEXT("À l’élimination"));
    case 37:return weaponHit;
    case 38:return lang(TEXT("When your Lightning hits"),TEXT("À chaque impact de Foudre"));
    case 39:return lang(TEXT("Your Burn"),TEXT("Votre Brûlure"));
    case 40:case 41:case QuickReprieve:return lang(TEXT("On a kill"),TEXT("À chaque élimination"));
    case 42:case 43:return lang(TEXT("When you take a hit"),TEXT("Quand vous encaissez un coup"));
    case 44:return lang(TEXT("Defeat an elite"),TEXT("À la mort d’une élite"));
    case 45:case 59:return lang(TEXT("Every second"),TEXT("Chaque seconde"));
    case 46:return lang(TEXT("Every second"),TEXT("Chaque seconde"));
    case 48:case 49:return lang(TEXT("Collect a Shrine"),TEXT("À la collecte d’un Autel"));
    case 50:return lang(TEXT("Main battle won"),TEXT("Combat principal gagné"));
    case 51:return r.act.active?lang(TEXT("Near a bank or building"),TEXT("Près d’une berge ou d’un bâtiment")):lang(TEXT("Beyond 16 m from centre"),TEXT("À plus de 16 m du centre"));
    case 52:return lang(TEXT("Below 1 m/s"),TEXT("Sous 1 m/s"));
    case 53:return lang(TEXT("At low HP"),TEXT("Quand vos PV sont bas"));
    case 54:return lang(TEXT("On taking a card or Oath"),TEXT("Carte ou serment choisi"));
    case 58:return lang(TEXT("On a lethal hit"),TEXT("Sur un coup fatal"));
    case 47:case DeepReserve:return lang(TEXT("Immediately"),TEXT("Dès la confirmation"));
    default:return id==5||id==6?FString(weaponHit):FString(lang(TEXT("Weapon attacks"),TEXT("Attaques de l’arme")));
    }
}
FString cardCondition(int id)const{
    if(flight::classArt(id)){
        const int a=id-flight::NPerks;
        if(r.pilot==5&&a==0)return lang(TEXT("Below 50% HP"),TEXT("Moins de 50 % de PV"));
        if(r.pilot==5&&a==5)return lang(TEXT("Target below half HP"),TEXT("Cible sous 50 % de PV"));
        if(r.pilot==2&&a==0)return lang(TEXT("More than 7 m away"),TEXT("À plus de 7 m"));
        if(r.pilot==2&&(a==3||a==5))return lang(TEXT("Marked target"),TEXT("Cible marquée"));
        if(r.pilot==1&&a==4)return lang(TEXT("Beyond 1 m"),TEXT("À plus de 1 m"));
        if(r.pilot==4&&(a==4||a==5))return lang(TEXT("Burning target"),TEXT("Cible en feu"));
        if(r.pilot==0&&a==4)return lang(TEXT("Shield above zero"),TEXT("Bouclier actif"));
        if(r.pilot==4&&a==0)return runeName(OverhealSign);
        if(r.pilot==6&&(a==4||a==5))return lang(TEXT("Chilled target"),TEXT("Cible givrée"));
        if(r.pilot==8&&a==4)return lang(TEXT("Active Skeletons"),TEXT("Squelettes actifs"));
        if(r.pilot==8&&a==1)return lang(TEXT("Bones on the ground"),TEXT("Os au sol"));
        if(r.pilot==7&&a==2)return lang(TEXT("Marked targets"),TEXT("Cibles marquées"));
        if(r.pilot==6&&a==2)return lang(TEXT("Chilled targets"),TEXT("Cibles givrées"));
        return {};
    }
    if(id==12)return lang(TEXT("Ordinary enemies"),TEXT("Ennemis ordinaires"));
    if(id==33)return lang(TEXT("Target below half HP"),TEXT("Cible sous 50 % de PV"));
    if(id==35)return lang(TEXT("Burning target"),TEXT("Cible en feu"));
    if(id==36)return lang(TEXT("Chilled target"),TEXT("Cible givrée"));
    if(id==37)return lang(TEXT("Burn and Chill"),TEXT("Brûlure et Givre"));
    if(id==39)return lang(TEXT("Marked target"),TEXT("Cible marquée"));
    if(id==46)return lang(TEXT("Below 35% HP"),TEXT("Moins de 35 % de PV"));
    return {};
}
bool tabFree()const{
    for(int i=0;i<BindCount;++i)if(s.key(i)==EKeys::Tab)return false;
    return true;
}
// Always on the Play page. Hover has no network side effect and Enter is
// deliberately separate from Space, the default dodge binding.
void pendingPick(){
    const int seconds=u.lobby.playing?u.lobby.secondsLeft:u.soloSeconds;
    if(r.act.active&&seconds>0&&u.page==Page::Play){
        const auto accent=seconds<=8?ember:jade;
        const auto message=flight::timedHand(r)?lang(TEXT("Level up   •   Combat paused"),TEXT("Niveau gagné   •   Combat en pause")):
            lang(TEXT("Waiting for allies"),TEXT("En attente des alliés"));
        FString progress;
        if(u.lobby.playing){
            int total=0,ready=0;
            for(int i=0;i<4;++i)if(u.lobby.participants&(1<<i)){++total;ready+=(u.lobby.answered>>i)&1;}
            progress=TEXT("    ")+num(ready)+TEXT("/")+num(total);
        }
        tablet(537,184,526,51,opacity(ink,.94f),accent);
        label(FString(message)+progress+TEXT("     ")+num(seconds)+TEXT(" s"),800,207,23,accent,.5f,495);
        box(550,229,500.f*seconds/flight::PickSeconds,3,accent);
    }
    if(!r.act.active||!r.reward||r.dead||u.page!=Page::Play||flight::guardianShot(r)>=0)return;
    // A folded offer only reopens the full hand. Never spend a choice from combat.
    const float left=1266+x0,base=766+y0;
    const bool tab=tabFree(),bonus=!flight::timedHand(r);
    u.pickHover=over(left,base,310,41);
    tablet(left,base,310,41,ink,u.pickHover?jade:brass);
    const auto hint=bonus?lang(TEXT("Choose bonus"),TEXT("Choisir le bonus")):
        lang(TEXT("Show upgrades"),TEXT("Voir les améliorations"));
    label((u.padHints?FString(TEXT("Y   ")):tab?FString(TEXT("Tab   ")):FString())+hint,left+155,base+20,21,gilding,.5f,284);
    if((tab&&u.key==EKeys::Tab)||u.key==EKeys::Gamepad_FaceButton_Top||(u.pickHover&&click)){u.trialPanel=false;u.pickOpen=true;u.sound=1;}
}
// All Act I rewards use the same hand. Only a shared council blocks the party.
void councilDraft(){
    auto& c=u.lobby;
    const auto origin=flight::discovery(r.act);
    const bool early=origin!=flight::Discovery::None;
    const bool passive=r.gift==flight::Attunement;
    const bool oath=flight::overdrive(r);
    const bool regular=r.gift==flight::Normal&&!oath;
    const int count=r.choice[0]==r.choice[1]?1:r.choice[0]==r.choice[2]?2:3;
    const int picked=preview();
    const bool valid=picked>=0&&picked<count;
    const bool done=confirmed();
    const int seconds=c.playing?c.secondsLeft:u.soloSeconds;
    const bool council=c.playing&&u.page==Page::Draft;
    const bool live=c.playing&&!council;
    const bool timed=council||flight::timedHand(r);
    const bool enabled=!c.playing||(!c.stale&&(!council||seconds>0));
    const float elapsed=u.time-u.offerAt;
    box(-x0,-y0,1600+2*x0,900+2*y0,opacity(ink,.84f));
    fade(-x0,0,1600+2*x0,900,opacity(ink,.05f),opacity(ink,.65f),true);
    const auto kind=oath?lang(TEXT("Oath"),TEXT("Serment")):passive?lang(TEXT("Passive"),TEXT("Passif")):r.gift==flight::Calling?
        lang(TEXT("Specialization"),TEXT("Spécialisation")):lang(TEXT("Power evolution"),TEXT("Évolution du pouvoir"));
    const auto source=origin==flight::Discovery::Hunt?lang(TEXT("Mini-boss"),TEXT("Mini-boss")):
        origin==flight::Discovery::Vault?lang(TEXT("Dungeon"),TEXT("Donjon")):lang(TEXT("Side quest"),TEXT("Quête annexe"));
    const auto headline=early?FString(source)+(council?lang(TEXT("   •   Bonus first"),TEXT("   •   Bonus en premier")):
        lang(TEXT("   •   Bonus skill"),TEXT("   •   Compétence bonus"))):
        SKY_TEXT("NIVEAU  ")+num(r.act.offered);
    label(headline,800,28,23,gilding,.5f,430);
    title(oath?FString(SKY_TEXT("Prêtez serment")):early?lang(TEXT("Choose your bonus"),TEXT("Choisissez votre bonus")):
        regular?SKY_TEXT("Choisissez une carte"):FString(kind),800,82,51,pearl,.5f,963);
    label(live?lang(TEXT("Combat continues"),TEXT("Combat en cours")):lang(TEXT("Combat paused"),TEXT("Combat en pause")),
        1395,55,21,live?amber:jade,.5f,259);
    if(c.playing&&c.stale)label(lang(TEXT("Reconnecting…"),TEXT("Reconnexion…")),1395,88,23,amber,.5f,250);
    else if(timed)label(num(seconds)+TEXT(" s"),1395,88,28,seconds<=8?ember:pearl,.5f,250);
    else label(u.padHints?lang(TEXT("Y   Hide"),TEXT("Y   Masquer")):lang(TEXT("Esc   Hide"),TEXT("Échap   Masquer")),1395,88,21,pearl,.5f,250);
    const int hotkey=digit(u.key);
    if(!c.playing&&elapsed<.05f&&preview()<0)u.focus=0;
    auto left=[&](int slot){return 108.f+(3-count)*235.f+slot*470.f;};
    const int padStep=int(u.key==EKeys::Gamepad_DPad_Right)-int(u.key==EKeys::Gamepad_DPad_Left);
    const bool padPick=u.key==EKeys::Gamepad_FaceButton_Bottom;
    const bool padClear=u.key==EKeys::Gamepad_FaceButton_Right;
    if(enabled&&padClear&&valid)request(Action::PreviewCard,-1);
    if(dx||dy||padStep)focus((u.focus+count+dx+dy+padStep)%count);
    if(hotkey>0&&hotkey<=count)focus(hotkey-1);
    else if((moved||age==0)&&!dx&&!dy&&!padStep){
        if(valid&&!over(108,130,1384,450))focus(picked);
        else for(int i=0;i<count;++i)if(over(left(i),132,444,443))focus(i);
    }
    if(valid&&done&&!moved&&!dx&&!dy&&!padStep&&hotkey<1&&!over(108,130,1384,450))focus(picked);
    const int active=FMath::Clamp(int(u.focus),0,count-1);
    for(int i=0;i<count;++i){
        const int id=r.choice[i],tier=oath?2:flight::powerRarity(r.gift,id);
        const bool chosen=picked==i,hot=i==active,art=regular&&flight::classArt(id);
        const auto& item=flight::offering(r,i);
        const auto name=passive?passiveName(id):fr(item.name);
        const auto info=regular?rankEffect(id,true):passive?passiveEffect(id):fr(item.desc);
        const auto tone=rarityColor(tier);
        const auto edge=chosen?jade:hot?gilding:brass;
        const float lift=u.access.reducedMotion?0.f:10*FMath::Exp(-elapsed*16)-(hot||chosen?8.f:0.f);
        const float x=left(i),cx=x+222,y=142+lift;
        tablet(x,y,444,433,chosen?hex(0x183943):opacity(ink,.98f),edge);
        if(hot||chosen){
            trim(x+5,y+5,434,423,edge,29);
            box(x+22,y+3,400,chosen?4:2,edge);
            fade(x+8,y+8,428,210,opacity(edge,.1f),opacity(edge,0),true);
        }
        diamond(cx,y+433,5,edge);
        const int rank=regular?r.stack(id):0;
        const auto owner=regular?roleTag(id):FString(kind);
        const int cap=regular?flight::cardCap(id):1;
        const auto level=regular?FString(lang(TEXT("Rank "),TEXT("Rang ")))+num(rank+1)+lang(TEXT(" of "),TEXT(" sur "))+num(cap):
            FString();
        ring(x+56,y+56,35,art?gilding:opacity(tone,.7f),art?6:36,0,1.7f);
        ring(x+56,y+56,30,opacity(tone,.4f),24,0,1);
        const int bits=regular?cardTerms(id):terms(info);
        choiceIcon(offeredMark(id),r.pilot,x+56,y+56,21,art||chosen?gilding:tone);
        label(owner,x+107,y+36,19,fog,0,262);
        diamond(x+400,y+37,16,opacity(edge,.25f));label(num(i+1),x+400,y+37,21,pearl,.5f);
        title(name,x+107,y+77,29,pearl,0,314);
        auto field=[&](float ty,const FString& caption,const FString& value,Color tint){
            label(caption,x+23,y+ty,19,fog,0,160);
            label(value,x+421,y+ty,21,tint,1,230);
            box(x+23,y+ty+21,398,1,opacity(steel,.87f));
        };
        if(regular){
            FString primaryName;
            const auto primaryValue=rankLine(id,rank,true,&primaryName);
            const auto condition=cardCondition(id);
            const bool constrained=!condition.IsEmpty();
            if(constrained){
                // A single header for both prerequisites leaves four lines
                // for the effect, even on a card with two distinct cues.
                label(lang(TEXT("Condition"),TEXT("Condition")),x+23,y+110,17,fog,0,183);
                label(lang(TEXT("Trigger"),TEXT("Déclencheur")),x+421,y+110,17,fog,1,197);
                label(condition,x+23,y+135,20,pearl,0,183);
                label(cardCue(id),x+421,y+135,20,pearl,1,202);
                box(x+23,y+152,398,1,steel);
            }else{
                label(cardCue(id),x+23,y+121,21,pearl,0,398);
                box(x+23,y+142,398,1,opacity(steel,.87f));
            }
            float typeSize=0;
            // Reserve the same bottom edge for the two header layouts.
            // Four lines at 23 px now fit even under a separate condition.
            const float room=constrained?100.f:108.f;
            const int lines=cardParagraph(info,x+23,y+(constrained?172:164),20,398,room,pearl,0,true,99,r.pilot,&typeSize);
            if(u.measureOffers){
                TArray<FString> testWords;info.ParseIntoArrayWS(testWords);
                TextRows testRows;
                WordRunes testCodes;identify(testWords,testCodes,r.pilot);
                auto recordLines=[&](int slot,float size){
                    FString trace=FString::Printf(TEXT("%d\t%d\t%d\t%d\t%d\t%.2f"),
                        r.pilot,id,rank+1,int(u.access.text),slot,size);
                    for(const auto& line:testRows){trace+=TEXT("\t");trace+=line;}
                    u.measuredLines.Add(MoveTemp(trace));
                };
                wrapLines(testWords,testCodes,testRows,typeSize,398);
                recordLines(0,typeSize);
                if(flight::classArt(id)){
                    const float bookSize=fitRows(testWords,testCodes,testRows,BookFont,BookWidth,BookRoom,BookLines);
                    recordLines(1,bookSize);
                }
                const auto cue=cardCue(id);
                auto fitSize=[&](const FString& value,float available,float normal){
                    const float requested=normal*u.access.textScale();
                    return requested*FMath::Min(1.f,available/FMath::Max(1.f,width(value,requested)));
                };
                const float cueSize=fitSize(cue,constrained?202.f:230.f,constrained?20.f:21.f);
                const float fieldSize=FMath::Min(cueSize,fitSize(condition,183.f,20.f));
                u.measuredOffers.Add(FString::Printf(TEXT("%d\t%d\t%d\t%d\t%d\t%.2f\t%.2f\t%.2f\t%d\t%s\t%s\t%s\t%s\t%s\t%s"),
                    r.pilot,id,rank+1,int(u.access.text),lines,typeSize,room,fieldSize,bits,
                    *name,*condition,*cue,*info,*primaryName,*primaryValue));
                if(!u.access.text){
                    if(!u.cardPreview.IsValid())u.cardPreview=MakeShared<flight::Run>();
                    auto& projected=*u.cardPreview;
                    flight::projectRank(r,id,projected);
                    for(int t=1;t<=LastRune;t*=2)if(bits&t){
                        u.measuredTerms.Add(FString::Printf(TEXT("%d\t%d\t%d\t%d\t%s\t%s\t%s"),
                            r.pilot,id,rank+1,t,runeName(t),*runeText(t,r),
                            *runeText(t,projected,id,projected.stack(id))));
                    }
                    if(id==0&&rank==0){
                        // Words inside proper names, singular keywords and
                        // the Arcanist's range after choosing Zenith.
                        projected.talents|=1<<5;
                        const int falseTerms=terms(TEXT("Burnished Éclaircie Silencieux Brise-givre Saigneur"));
                        u.measuredTerms.Add(FString::Printf(TEXT("%d\t-1\t0\t%d\t%s\t%s\t%s"),
                            r.pilot,falseTerms,runeName(BlinkSign),*runeText(BlinkSign,r),*runeText(BlinkSign,projected)));
                    }
                }
            }
            box(x+23,y+272,398,1,steel);
            field(294,primaryName,primaryValue,jade);
        }else{
            if(oath&&r.pending)field(125,lang(TEXT("Replaces"),TEXT("Remplace")),fr(flight::stance(r).name),gilding);
            else if(passive&&id==flight::Tempo){
                const float now=flight::attackRate(r);
                field(125,lang(TEXT("Attacks/s"),TEXT("Attaques/s")),measure(now)+TEXT(" → ")+measure(now*flight::TempoFactor),jade);
            }else if(passive){
                field(125,lang(TEXT("Slot"),TEXT("Emplacement")),r.resonance.passives[0]?TEXT("2 / 2"):TEXT("1 / 2"),jade);
            }else field(125,lang(TEXT("Hero"),TEXT("Héros")),fr(flight::Pilots[r.pilot].name),pearl);
            cardParagraph(info,x+23,y+169,22,398,117,pearl);
            box(x+23,y+315,398,1,steel);
        }
        for(int n=0;regular&&n<cap;++n){
            const float at=x+27+n*14;
            diamond(at,y+336,4.7f,n<=rank?jade:fog);
            if(n>rank)diamond(at,y+336,3,ink);
        }
        if(regular)label(level,x+33+cap*14,y+336,19,jade,0,123);
        // Oaths come from a separate bag. Their IDs are not rarity indices.
        if(!oath)label(rarity(tier),x+421,y+336,19,tone,1,92);
        int index=0;
        for(int t=1;t<=LastRune&&index<4;t*=2)if(bits&t){
            const float tx=x+304-26*index++;
            runeIcon(t,tx,y+336,.82f);
            if(over(tx-12,y+322,24,28))wordFocus=t;
        }
        const auto prompt=chosen?(done?lang(TEXT("Confirmed"),TEXT("Confirmé")):lang(TEXT("Selected"),TEXT("Sélectionné"))):
            lang(TEXT("Select"),TEXT("Choisir"));
        actionFace(x+56,y+362,332,49,prompt,enabled&&(chosen||hot),chosen?jade:gilding);
        if(!enabled||age<=0)continue;
        // Clicking the card or its caption always previews or clears it.
        if((elapsed>.18f&&hit(x,y,444,433))||hotkey==i+1||
            (hot&&((u.key==EKeys::Enter&&!valid)||(padPick&&!chosen))))previewChoice(i);
    }
    if(!over(left(active),130,444,450))wordFocus=0;
    const int id=r.choice[active];
    const int termsHere=regular?cardTerms(id):terms(passive?passiveEffect(id):fr(flight::offering(r,active).desc));
    if(termsHere){
        wordFocus=focusRune((oath?80000:int(r.gift)*10000)+r.pilot*100+id,termsHere,hit(143,592,1314,163));
        label(shortcut(TEXT("F"),TEXT("RB"),lang(TEXT("Terms"),TEXT("Lexique"))),1395,118,17,fog,.5f,250);
    }
    if(regular)glossary(active);
    else{
        const auto& item=flight::offering(r,active);
        const auto name=passive?passiveName(id):fr(item.name);
        const auto info=passive?passiveEffect(id):fr(item.desc);
        const int bits=termsHere,term=(wordFocus&bits)?wordFocus:(bits&-bits);
        tablet(143,592,1314,163,opacity(ink,.98f),brass);
        diamond(166,619,6,jade);label(name,186,619,23,gilding,0,406);
        FString summary(kind);
        if(passive){
            summary=r.resonance.passives[0]?
                lang(TEXT("Second hexagon   ·   Both passives stay active this run"),TEXT("Second hexagone   ·   Les deux passifs restent actifs cette partie")):
                lang(TEXT("First hexagon   ·   Choose another passive at level 7"),TEXT("Premier hexagone   ·   Autre passif au niveau 7"));
        }
        if(oath){
            if(!u.cardPreview)u.cardPreview=MakeShared<flight::Run>();
            const auto change=flight::previewOath(r,active,*u.cardPreview);
            summary=lang(TEXT("On taking this Oath"),TEXT("À la confirmation"));
            if(change.hp>0)summary+=TEXT("   •   +")+measure(change.hp)+lang(TEXT(" HP"),TEXT(" PV"));
            if(FMath::Abs(change.shield)>.005f)summary+=FString(change.shield>0?TEXT("   •   +"):TEXT("   •   "))+measure(change.shield)+lang(TEXT(" Shield"),TEXT(" de Bouclier"));
            if(change.coins>0)summary+=TEXT("   •   +")+num(change.coins)+SKY_TEXT("  éclats");
            if(change.card>=0)summary+=TEXT("   •   ")+fr(cardInfo(change.card).name)+lang(TEXT("  Rank "),TEXT("  Rang "))+num(change.rank);
            if(change.hp==0&&change.shield==0&&change.coins==0&&change.card<0)
                summary=kind;
        }
        label(summary,1428,619,21,jade,1,799);
        box(163,642,1274,1,steel);
        if(term){
            runeIcon(term,187,672);label(runeName(term),213,672,22,runeTone(term));
            label(runeText(term,r),181,712,21,pearl,0,1234);
        }else if(oath)label(SKY_TEXT("Un seul serment peut vous lier à la fois."),800,692,23,pearl,.5f,1160);
        else paragraph(info,800,680,22,1208,pearl,.5f,true);
    }
    int allies=0;
    if(c.playing)for(int i=0;i<4;++i)if(i!=c.seat&&(c.mask&(1<<i)))allies|=c.party[i].pose.elements;
    if(regular&&valid&&!done&&!flight::redrawn(r.act)&&flight::canRedraw(r,allies)){
        const bool hot=over(109,39,274,62);
        tablet(109,39,274,62,hot?azure:ink,hot?jade:brass);
        label(shortcut(TEXT("R"),TEXT("X"),lang(TEXT("Keep card "),TEXT("Garder la carte ")))+num(picked+1),246,59,19,gilding,.5f,250);
        label(lang(TEXT("Redraw both others once per run"),TEXT("Relancer les autres · 1 / partie")),246,84,17,fog,.5f,256);
        if(enabled&&elapsed>.18f&&((click&&hot)||u.key==EKeys::R||u.key==EKeys::Gamepad_FaceButton_Left)){
            request(Action::Choose,3+picked);
        }
    }
    confirmBar(count,enabled,padPick&&picked==active);
}
void confirmBar(int count,bool enabled=true,bool padConfirm=false){
    auto& c=u.lobby;
    const bool valid=enabled&&preview()>=0&&preview()<count;
    const bool council=c.playing&&(!r.act.active||u.page==Page::Draft);
    const bool done=confirmed();
    const float ax=c.playing?1105:r.act.active?1064:907;
    const float ay=c.playing||r.act.active?768:784;
    const bool pad=u.padHints&&r.act.active;
    const TCHAR* text=pad?(done?lang(TEXT("A    Change pick"),TEXT("A    Modifier")):lang(TEXT("A    Confirm"),TEXT("A    Confirmer"))):
        done?lang(TEXT("Enter    Change pick"),TEXT("Entrée    Modifier")):lang(TEXT("Enter    Confirm"),TEXT("Entrée    Confirmer"));
    // A selects the highlighted card first. It confirms only while the
    // selection still has focus, even if a different card is pinned.
    const bool canSubmit=valid&&(!pad||preview()==u.focus);
    actionFace(ax,ay,351,56,text,canSubmit,done?amber:jade);
    if(!canSubmit)box(ax,ay,351,56,opacity(ink,.45f));
    const bool submit=r.act.active?(u.key==EKeys::Enter||padConfirm):accept;
    if(valid&&age>0&&u.action==Action::None&&(submit||hit(ax,ay,351,56))){
        request(done?Action::PreviewCard:Action::Choose,preview());
        if(!c.playing)u.last=Page::Play;
    }
    if(council){
        int players=0,column=0;
        for(int i=0;i<4;++i)players+=(c.mask>>i)&1;
        for(int i=0;i<4;++i)if(c.mask&(1<<i)){
            float x=610+(column++-(players-1)*.5f)*236;
            bool ready=(c.answered&(1<<i))!=0;
            const bool observer=r.act.active&&!(c.participants&(1<<i));
            tablet(x-111,772,222,46,deep,ready?jade:brass);
            if(ready){
                line({x-98,795},{x-92,801},jade,3);line({x-92,801},{x-81,788},jade,3);
            }else if(observer)box(x-96,794,13,2,fog);
            else diamond(x-90,795,6,fog);
            const int bits=c.party[i].pose.elements&(Flame|Frost|Brand);
            int icons=0;
            for(int t=Flame;t<=Brand;t*=2)if(bits&t)++icons;
            label(c.party[i].name,x+6-11*icons,795,21,ready?jade:pearl,.5f,171-22*icons);
            float xx=x+111-22*icons;
            for(int t=Flame;t<=Brand;t*=2)if(bits&t){runeIcon(t,xx,795,.72f);xx+=22;}
            if(bits)inspectArea(x-111,772,222,46,c.party[i].name,bits,
                lang(TEXT("Effects available for your team’s combos."),TEXT("Effets disponibles pour les enchaînements du groupe.")));
        }
        const auto* msg=c.stale?lang(TEXT("Reconnecting"),TEXT("Reconnexion")):
            r.act.active&&flight::discovery(r.act)!=flight::Discovery::None?
                lang(TEXT("Choose this bonus first, then your level upgrade"),TEXT("Choisis ce bonus puis ton amélioration de niveau")):
            done?lang(TEXT("Confirmed   •   Waiting for allies"),TEXT("Confirmé   •   En attente des alliés")):
            pad?(valid?lang(TEXT("B   Clear     •     Selection applies in"),TEXT("B   Retirer     •     Choix retenu dans")):
                        lang(TEXT("A   Select     •     Automatic pick in"),TEXT("A   Sélectionner     •     Choix automatique dans"))):
            valid?lang(TEXT("Click again to clear   •   Your selection applies in"),TEXT("Reclique pour désélectionner   •   Choix retenu dans")):
            lang(TEXT("1 / 2 / 3    Select   •   Automatic pick in"),TEXT("1 / 2 / 3    Sélectionner   •   Choix automatique dans"));
        label(FString(msg)+TEXT("   ")+num(c.secondsLeft)+TEXT(" s"),800,850,23,c.secondsLeft<=5?ember:amber,.5f,1200);
        box(420,875,760,3,deep);box(420,875,760.f*c.secondsLeft/flight::PickSeconds,3,jade);
    }else if(r.act.active){
        label(pad?lang(TEXT("D-pad   Browse    •    A   Select    •    B   Clear    •    Y   Hide"),TEXT("Croix   Parcourir    •    A   Choisir    •    B   Retirer    •    Y   Masquer")):
            lang(TEXT("1 / 2 / 3   Select or clear    •    Esc   Hide"),TEXT("1 / 2 / 3   Choisir ou retirer    •    Échap   Masquer")),590,796,23,pearl,.5f,785);
        if(!flight::timedHand(r))return;
        const auto* message=valid?lang(TEXT("Your selection applies in "),TEXT("Votre sélection s’applique dans ")):
            lang(TEXT("Automatic pick in "),TEXT("Choix automatique dans "));
        label(FString(message)+num(u.soloSeconds)+TEXT(" s"),800,850,22,u.soloSeconds<=5?ember:amber,.5f,875);
        box(420,875,760,3,deep);box(420,875,760.f*u.soloSeconds/flight::PickSeconds,3,jade);
    }else{
        label(lang(TEXT("1 / 2 / 3    Select or clear     •     Esc    Pause"),TEXT("1 / 2 / 3    Choisir ou retirer     •     Échap    Pause")),585,812,23,fog,.5f,610);
        if(esc)set(Page::Pause);
    }
}
