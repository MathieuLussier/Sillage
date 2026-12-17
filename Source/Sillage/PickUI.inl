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
