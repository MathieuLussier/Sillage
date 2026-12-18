int preview()const{return u.lobby.playing?u.lobby.chosen:u.previewCard;}
bool confirmed()const{return u.lobby.playing&&(u.lobby.answered&(1<<u.lobby.seat))!=0;}
void previewChoice(int slot){
    request(Action::PreviewCard,preview()==slot?-1:slot);
}
// The value line carries the variable amount. Keep the effect valid for every rank.
const flight::Text& cardInfo(int id)const{
    return id<flight::NPerks?flight::Perks[id]:flight::Arts[r.pilot][id-flight::NPerks].card;
}
FString rankEffect(int id)const{
    if(id>=flight::NPerks){
        const auto& art=flight::Arts[r.pilot][id-flight::NPerks];
        int rank=FMath::Clamp(r.stack(id)+int(u.page==Page::Draft),1,3);
        return fr(art.card.desc).Replace(TEXT("{n}"),*num(art.amount[rank-1]));
    }
    switch(id){
    case 0:return lang(TEXT("Extra shots fan out at 65% damage."),TEXT("Les tirs latéraux infligent 65 % des dégâts."));
    case 2:return lang(TEXT("Shots pass through more enemies."),TEXT("Vos tirs traversent davantage d’ennemis."));
    case 7:return lang(TEXT("Critical hits chain lightning between nearby enemies."),TEXT("Les coups critiques propagent la foudre entre les ennemis proches."));
    case 8:return lang(TEXT("Auto-attack multiplies your base critical chance."),TEXT("Multipliez vos chances de critique en tir automatique."));
    case 11:return lang(TEXT("Shots deal extra damage to enemies at full health."),TEXT("Vos tirs frappent plus fort les ennemis indemnes."));
    case 12:return lang(TEXT("Shots finish off ordinary enemies below the health threshold."),TEXT("Vos tirs achèvent les ennemis ordinaires sous ce seuil de vie."));
    case 13:return lang(TEXT("Your projectiles grow larger and hit harder."),TEXT("Vos projectiles grossissent et frappent plus fort."));
    case 14:return lang(TEXT("Each hit can trigger a shockwave."),TEXT("Chaque impact peut déclencher une onde de choc."));
    case 15:return lang(TEXT("Dodging fires arrows in all directions."),TEXT("L’esquive libère des flèches dans toutes les directions."));
    case 20:return lang(TEXT("Dodge again sooner."),TEXT("Votre esquive se recharge plus vite."));
    case 22:return lang(TEXT("Dodging restores your shield."),TEXT("L’esquive recharge votre bouclier."));
    case 24:return lang(TEXT("Each dodge shortens your power’s remaining cooldown."),TEXT("Chaque esquive réduit le temps de recharge restant du pouvoir."));
    case 25:return lang(TEXT("Your power covers a wider area."),TEXT("Votre pouvoir couvre une zone plus large."));
    case 26:return lang(TEXT("Your power heals you for each of the first five distinct enemies hit."),TEXT("Votre pouvoir vous soigne pour chacune des cinq premières cibles distinctes touchées."));
    case 27:return lang(TEXT("Your right-click power recharges faster."),TEXT("Votre pouvoir du clic droit se recharge plus vite."));
    case 28:return lang(TEXT("Hit this many enemies with one power to reset dodge."),TEXT("Touchez ce nombre d’ennemis en un seul pouvoir pour réarmer l’esquive."));
    case 30:return lang(TEXT("Casting your power starts a lightning chain."),TEXT("Lancer un pouvoir déclenche une chaîne d’éclairs."));
    case 31:return lang(TEXT("Power hits apply Chill for 3 s and Mark for the duration shown."),TEXT("Les impacts de votre pouvoir appliquent Givre pendant 3 s et Marque pour la durée indiquée."));
    case 32:return lang(TEXT("Casting your power grants a shield."),TEXT("Lancer un pouvoir vous donne du bouclier."));
    case 33:return lang(TEXT("Your power hits harder against enemies below half health."),TEXT("Votre pouvoir frappe plus fort les ennemis sous la moitié de leur vie."));
    case 34:return lang(TEXT("Casting your power slows enemies."),TEXT("Lancer un pouvoir ralentit les ennemis."));
    case 36:return lang(TEXT("Chilled enemies release arrows on death."),TEXT("Les ennemis gelés libèrent des flèches en mourant."));
    case 37:return lang(TEXT("Multiply weapon damage against enemies affected by both Burn and Chill."),TEXT("Multipliez les dégâts d’arme contre les cibles à la fois en feu et gelées."));
    case 39:return lang(TEXT("Burn deals more damage to marked enemies."),TEXT("Le feu inflige plus de dégâts aux cibles marquées."));
    case 40:return lang(TEXT("Every eighth kill releases homing shots."),TEXT("Une élimination sur huit libère des projectiles guidés."));
    case 41:return lang(TEXT("Defeat enemies without taking damage to reset dodge."),TEXT("Enchaînez les éliminations sans subir de dégâts pour réarmer l’esquive."));
    case 42:return lang(TEXT("Taking a hit releases a shockwave within 6 m."),TEXT("Un coup reçu libère une onde de choc sur 6 m."));
    case 43:return lang(TEXT("After taking damage, attack 65% faster."),TEXT("Après avoir subi des dégâts, attaquez 65 % plus vite."));
    case 44:return lang(TEXT("Killing an elite restores HP and 3 shield. Cooldown 4 s."),TEXT("Tuer une élite rend des PV et 3 de bouclier. Délai de 4 s."));
    case 47:return lang(TEXT("Raise your maximum HP and heal fully."),TEXT("Augmentez vos PV maximum et retrouvez toute votre vie."));
    case 50:return lang(TEXT("When a beacon lights, gain shield."),TEXT("À chaque relais allumé, gagnez du bouclier."));
    case 51:return lang(TEXT("Move and attack faster near the edge of the path."),TEXT("Courez et attaquez plus vite près du bord du chemin."));
    case 52:return lang(TEXT("Stand still to attack faster."),TEXT("Restez immobile pour attaquer plus vite."));
    case 53:return lang(TEXT("Below this health threshold, every attack is a critical hit."),TEXT("Sous ce seuil de vie, chaque attaque est critique."));
    case 54:return lang(TEXT("Choosing a spell restores health."),TEXT("Choisir un sort vous rend des PV."));
    case 55:return lang(TEXT("Each volley sends spirits after your enemies."),TEXT("Des esprits traquent vos ennemis à chaque salve."));
    case 56:return lang(TEXT("At this interval your power is ready again when its effect ends."),TEXT("À cette fréquence, votre pouvoir est prêt dès la fin de son effet."));
    case 57:return lang(TEXT("Dodging starts a lightning chain."),TEXT("L’esquive déclenche une chaîne d’éclairs."));
    case 58:return lang(TEXT("Each remaining charge revives you and clears all projectiles."),TEXT("Chaque charge restante vous ranime et efface tous les projectiles."));
    default:return fr(flight::Perks[id].desc);
    }
}
FString rankLine(int id,int rank,bool next)const{
    if(id>=flight::NPerks){
        const auto& art=flight::Arts[r.pilot][id-flight::NPerks];
        FString text=fr(flight::Pilots[r.pilot].name)+TEXT("    ");
        if(rank)text+=num(art.amount[rank-1]);
        if(next&&rank<3){if(rank)text+=TEXT(" → ");text+=num(art.amount[rank]);}
        return text;
    }
    const TCHAR* metric[]={
        lang(TEXT("Side shots"),TEXT("Tirs latéraux")),
        lang(TEXT("Rear shots"),TEXT("Tirs arrière")),
        lang(TEXT("Extra pierces"),TEXT("Cibles traversées")),
        lang(TEXT("Ricochets"),TEXT("Ricochets")),
        lang(TEXT("Homing"),TEXT("Guidage")),
        lang(TEXT("Burn damage %"),TEXT("Dégâts de feu %")),
        lang(TEXT("Chill (s)"),TEXT("Gel (s)")),
        lang(TEXT("Lightning targets"),TEXT("Cibles foudroyées")),
        lang(TEXT("Auto crit ×"),TEXT("Crit. auto ×")),
        lang(TEXT("Mark (s)"),TEXT("Marque (s)")),
        lang(TEXT("Range bonus %"),TEXT("Portée bonus %")),
        lang(TEXT("Opening bonus %"),TEXT("Bonus initial %")),
        lang(TEXT("Execute below %"),TEXT("Exécution sous %")),
        lang(TEXT("Damage bonus %"),TEXT("Dégâts bonus %")),
        lang(TEXT("Shock chance %"),TEXT("Chance d’onde %")),
        lang(TEXT("Arrows"),TEXT("Flèches")),
        lang(TEXT("Collision damage"),TEXT("Dégâts de choc")),
        lang(TEXT("Burn radius (m)"),TEXT("Rayon de feu (m)")),
        lang(TEXT("Ice radius (m)"),TEXT("Rayon de gel (m)")),
        lang(TEXT("Reflection ×"),TEXT("Renvoi ×")),
        lang(TEXT("Cooldown cut %"),TEXT("Recharge réduite %")),
        lang(TEXT("Protection (s)"),TEXT("Protection (s)")),
        lang(TEXT("Shield"),TEXT("Bouclier")),
        lang(TEXT("Burst (s)"),TEXT("Rafale (s)")),
        lang(TEXT("Cooldown cut (s)"),TEXT("Gain (s)")),
        lang(TEXT("Radius bonus %"),TEXT("Rayon bonus %")),
        lang(TEXT("HP per hit"),TEXT("PV par cible")),
        lang(TEXT("Cooldown cut %"),TEXT("Recharge réduite %")),
        lang(TEXT("Hits to reset"),TEXT("Touches requises")),
        lang(TEXT("Blast damage"),TEXT("Dégâts de zone")),
        lang(TEXT("Lightning targets"),TEXT("Cibles foudroyées")),
        lang(TEXT("Mark (s)"),TEXT("Marque (s)")),
        lang(TEXT("Shield"),TEXT("Bouclier")),
        lang(TEXT("Damage ×"),TEXT("Dégâts ×")),
        lang(TEXT("Slow (s)"),TEXT("Ralenti (s)")),
        lang(TEXT("Blast damage"),TEXT("Dégâts de zone")),
        lang(TEXT("Arrows"),TEXT("Flèches")),
        lang(TEXT("Damage ×"),TEXT("Dégâts ×")),
        lang(TEXT("Mark (s)"),TEXT("Marque (s)")),
        lang(TEXT("Burn damage ×"),TEXT("Feu ×")),
        lang(TEXT("Homing shots"),TEXT("Tirs guidés")),
        lang(TEXT("Streak required"),TEXT("Série requise")),
        lang(TEXT("Pulse damage"),TEXT("Dégâts d’onde")),
        lang(TEXT("Burst (s)"),TEXT("Rafale (s)")),
        lang(TEXT("HP restored"),TEXT("PV rendus")),
        lang(TEXT("Aura damage %"),TEXT("Dégâts d’aura %")),
        lang(TEXT("HP per second"),TEXT("PV par seconde")),
        lang(TEXT("Bonus HP"),TEXT("PV bonus")),
        lang(TEXT("Shield"),TEXT("Bouclier")),
        lang(TEXT("Extra reach (m)"),TEXT("Portée bonus (m)")),
        lang(TEXT("Shield"),TEXT("Bouclier")),
        lang(TEXT("Fire rate bonus %"),TEXT("Cadence bonus %")),
        lang(TEXT("Fire rate bonus %"),TEXT("Cadence bonus %")),
        lang(TEXT("Critical below %"),TEXT("Critique sous %")),
        lang(TEXT("Healing"),TEXT("Soins")),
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
    else if(result.RemoveFromEnd(TEXT(" ×")))unit=TEXT("×");
    result+=TEXT("   ");
    auto amount=[&](int n){
        int value=flight::rankValue(id,n);
        if(id==21||id==8)return measure(value*.01f);
        if(id==6||id==9||id==23||id==24||id==34)return measure(value*.1f);
        return num(value);
    };
    if(rank)result+=amount(rank)+unit;
    if(next&&rank<flight::MaxRank){
        if(rank)result+=TEXT("   →   ");
        result+=amount(rank+1)+unit;
    }
    return result;
}
bool tabFree()const{
    for(int i=0;i<BindCount;++i)if(s.key(i)==EKeys::Tab)return false;
    return true;
}
void pendingPick(){
    if(!r.act.active||!r.reward||r.dead)return;
    // One continuous clickable surface, from the notification to its
    // resting place under the roster. No duplicate banner or idle timer.
    const float elapsed=u.time-u.offerAt;
    const float enter=FMath::SmoothStep(0.f,.26f,elapsed);
    const float emphasis=1.f-FMath::SmoothStep(2.18f,2.84f,elapsed);
    const float cx=FMath::Lerp(202-x0,800.f,emphasis);
    const float cy=FMath::Lerp(372.f,165.f-25.f*(1-enter),emphasis);
    const float w=342+120*emphasis,h=70+20*emphasis;
    const float x=cx-w*.5f,y=cy-h*.5f;
    const bool hot=over(x,y,w,h);
    const bool keyboard=tabFree();
    const int levels=FMath::Max(1,r.level-r.act.offered+1);
    const float wave=.5f+.5f*FMath::Cos(u.time*3);
    const auto edge=hot?jade:gilding;
    tablet(x,y,w,h,opacity(ink,.96f),edge);
    fade(x+10,y+5,w-20,h-10,opacity(edge,.09f+wave*.07f),opacity(edge,0));
    const float badge=x+35+14*emphasis;
    ring(badge,cy,20+6*emphasis,edge,4,.7854f*emphasis*(1-enter),1.8f);
    star(badge,cy,11+2*wave+5*emphasis,edge);
    const float inset=70+17*emphasis;
    const float left=x+inset+(w-inset-18)*.5f*emphasis;
    label(levels==1?FString(lang(TEXT("Upgrade ready"),TEXT("Amélioration disponible"))):
        num(levels)+lang(TEXT(" upgrades ready"),TEXT(" choix en attente")),
        left,cy-13-3*emphasis,23+9*emphasis,edge,.5f*emphasis,w-inset-18);
    label(keyboard?lang(TEXT("Tab   •   Choose when safe"),TEXT("Tab   •   Choisir à l’abri")):
        lang(TEXT("Click when safe"),TEXT("Cliquez une fois à l’abri")),
        left,cy+14+4*emphasis,20+3*emphasis,jade,.5f*emphasis,w-inset-18);
    if(emphasis>.01f){
        const float sweep=FMath::SmoothStep(0.f,.61f,elapsed)*emphasis;
        for(int hand:{-1,1}){
            const float tip=cx+hand*(w*.5f+56*sweep);
            line({cx+hand*w*.5,cy},{tip,cy},opacity(edge,emphasis),1.8f);
            diamond(tip,cy,4*emphasis,edge);
        }
    }
    if((hot&&click)||(keyboard&&u.key==EKeys::Tab)){
        u.pickOpen=true;
        set(Page::Draft);
    }
}
// A side panel keeps the local player, allies, attack warnings and HP in view.
// The host owns the offer until an explicit confirmation. Closing only folds the panel.
void actDraft(){
    const bool online=u.lobby.playing;
    const bool passive=r.gift==flight::Attunement;
    const bool regular=r.gift==flight::Normal&&!flight::overdrive(r);
    if(online){
        play();combatExtras();companyHUD();
    }else{
        backdrop();
        crest(454,311,87,amber);
        title(lang(TEXT("Resonance"),TEXT("Résonance")),454,464,62,pearl,.5f,688);
        flourish(454,514,305,brass);
        paragraph(lang(TEXT("Take one passive for this run. Its effect combines automatically with compatible abilities."),
            TEXT("Choisissez un passif pour cette partie. Son effet se combine automatiquement aux capacités compatibles.")),
            454,563,26,602,fog,.5f,true);
        const int previous=r.resonance.passives[0];
        if(previous)label(FString(lang(TEXT("Already active   /   "),TEXT("Déjà actif   /   ")))+passiveName(previous),454,674,25,jade,.5f,624);
    }
    const float x=online?968.f+x0:892.f,ww=600.f;
    const int count=r.choice[0]==r.choice[1]?1:r.choice[0]==r.choice[2]?2:3;
    const auto* head=passive?lang(TEXT("Choose a passive"),TEXT("Choisir un passif")):
        r.gift==flight::Calling?lang(TEXT("Specialization"),TEXT("Spécialisation")):
        r.gift==flight::Evolution?lang(TEXT("Power evolution"),TEXT("Évolution du pouvoir")):
        r.gift==flight::Legendary?lang(TEXT("Choose a relic"),TEXT("Choisir une relique")):
        regular?lang(TEXT("Choose a spell"),TEXT("Choisir un sort")):lang(TEXT("Take an oath"),TEXT("Prêter serment"));
    box(x-7,15,ww+14,868,opacity(ink,.44f));
    tablet(x,20,ww,856,opacity(ink,.985f),brass);
    trim(x+7,27,ww-14,842,brass,18);
    title(head,x+28,64,34,pearl,0,430);
    label(passive?FString(r.resonance.passives[0]?TEXT("2 / 2"):TEXT("1 / 2")):
        FString(lang(TEXT("Lv. "),TEXT("Niv. ")))+num(r.act.offered),x+ww-32,64,23,jade,1,100);
    label(online?lang(TEXT("Combat continues   •   You can choose later"),TEXT("Le combat continue   •   Choix reportable")):
        lang(TEXT("Two passive slots   •   Active until the run ends"),TEXT("Deux emplacements   •   Actif jusqu’à la fin de la partie")),
        x+30,106,22,online?amber:fog,0,538);
    if(dx||dy)focus((u.focus+count+dx+dy)%count);
    const int key=digit(u.key);
    if(key>0&&key<=count)focus(key-1);
    const int pending=preview();
    const float left=x+21,w=ww-42;
    for(int i=0;i<count;++i){
        const float y=137+187.f*i+(3-count)*93;
        const bool hot=selected(i,left,y,w,177);
        const int id=r.choice[i];
        const bool marked=i==pending;
        const Color tone=marked?jade:hot?amber:brass;
        const Color effect=passive||marked?jade:regular&&flight::rareCard(id)?gilding:amber;
        tablet(left,y,w,177,hot||marked?azure:deep,tone);
        if(hot||marked){
            box(left+4,y+18,3,141,tone);
            fade(left+9,y+5,w-18,77,opacity(tone,.12f),opacity(tone,0),true);
        }
        ring(left+37,y+36,18,tone,4,0,2);
        label(num(i+1),left+37,y+36,21,marked?jade:gilding,.5f);
        if(marked){
            ring(left+w-32,y+36,13,jade,20,0,2);
            line({left+w-39,y+36},{left+w-34,y+41},jade,2.5f);
            line({left+w-34,y+41},{left+w-25,y+31},jade,2.5f);
        }
        FString name,explanation,extra;
        if(passive){
            name=passiveName(id);explanation=passiveEffect(id);
            extra=lang(TEXT("Passive   •   This run only"),TEXT("Passif   •   Pour cette partie"));
            ring(left+37,y+110,22,effect,6,0,2);star(left+37,y+110,15,effect);
        }else{
            const auto& card=flight::offering(r,i);
            name=fr(card.name);explanation=regular?rankEffect(id):fr(card.desc);
            if(regular){
                const int rank=r.stack(id);
                extra=num(rank+1)+TEXT("/3    •    ")+rankLine(id,rank,true);
                if(id<flight::NPerks)emblem(left+37,y+110,22,id,effect);
                else weapon(left+37,y+110,21,r.pilot,effect);
            }else{
                extra=lang(TEXT("This run only"),TEXT("Pour cette partie"));
                weapon(left+37,y+110,21,r.pilot,effect);
            }
        }
        title(name,left+77,y+35,27,pearl,0,w-143);
        label(extra,left+77,y+70,21,effect,0,w-97);
        paragraph(explanation,left+77,y+101,20,w-97,pearl,0,true);
        if(over(left,y,w,177))inspectArea(left,y,w,177,name,regular?cardTerms(id):terms(explanation));
        if(age>0&&((hot&&accept&&pending<0)||(age>.16f&&hit(left,y,w,177))||key==i+1))previewChoice(i);
    }
    const bool valid=pending>=0&&pending<count;
    label(lang(TEXT("1 / 2 / 3   •   Select or clear"),TEXT("1 / 2 / 3   •   Choisir ou retirer")),x+ww/2,723,22,fog,.5f,530);
    const float ay=755;
    actionFace(left,ay,238,63,online?lang(TEXT("Esc    Later"),TEXT("Échap    Plus tard")):
        lang(TEXT("Esc    Pause"),TEXT("Échap    Pause")),over(left,ay,238,63),amber);
    actionFace(left+253,ay,w-253,63,lang(TEXT("Enter    Confirm"),TEXT("Entrée    Confirmer")),valid,jade);
    if(!valid)box(left+253,ay,w-253,63,opacity(ink,.45f));
    if(esc||hit(left,ay,238,63)||(online&&tabFree()&&u.key==EKeys::Tab)){
        u.pickOpen=false;set(online?Page::Play:Page::Pause);
    }else if(valid&&age>0&&(accept||hit(left+253,ay,w-253,63))){
        request(Action::Choose,pending);u.pickOpen=false;u.last=Page::Play;
    }
    if(online&&u.lobby.stale)label(lang(TEXT("Reconnecting…"),TEXT("Reconnexion…")),x+ww/2,844,22,ember,.5f);
}
void confirmBar(int count){
    auto& c=u.lobby;
    const bool valid=preview()>=0&&preview()<count;
    const bool done=confirmed();
    const float ax=c.playing?1105:907;
    const float ay=c.playing?768:784;
    const TCHAR* text=done?lang(TEXT("Enter    Change pick"),TEXT("Entrée    Modifier")):lang(TEXT("Enter    Confirm"),TEXT("Entrée    Confirmer"));
    actionFace(ax,ay,351,56,text,valid,done?amber:jade);
    if(!valid)box(ax,ay,351,56,opacity(ink,.45f));
    if(valid&&age>0&&(accept||hit(ax,ay,351,56))){
        request(done?Action::PreviewCard:Action::Choose,preview());
        if(!c.playing)u.last=Page::Play;
    }
    if(c.playing){
        int players=0,column=0;
        for(int i=0;i<4;++i)players+=(c.mask>>i)&1;
        for(int i=0;i<4;++i)if(c.mask&(1<<i)){
            float x=610+(column++-(players-1)*.5f)*236;
            bool ready=(c.answered&(1<<i))!=0;
            tablet(x-111,772,222,46,deep,ready?jade:brass);
            diamond(x-90,795,6,ready?jade:fog);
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
            done?lang(TEXT("Confirmed   •   Waiting for allies"),TEXT("Confirmé   •   En attente des alliés")):
            valid?lang(TEXT("Click again to clear   •   Your selection applies in"),TEXT("Reclique pour désélectionner   •   Choix retenu dans")):
            lang(TEXT("1 / 2 / 3    Select   •   Automatic pick in"),TEXT("1 / 2 / 3    Sélectionner   •   Choix automatique dans"));
        label(FString(msg)+TEXT("   ")+num(c.secondsLeft)+TEXT(" s"),800,850,23,c.secondsLeft<=5?ember:amber,.5f,1200);
        box(420,875,760,3,deep);box(420,875,760.f*c.secondsLeft/flight::PickSeconds,3,jade);
    }else{
        label(lang(TEXT("1 / 2 / 3    Select or clear     •     Esc    Pause"),TEXT("1 / 2 / 3    Choisir ou retirer     •     Échap    Pause")),585,812,23,fog,.5f,610);
        if(esc)set(Page::Pause);
    }
}
