int preview()const{return u.lobby.playing?u.lobby.chosen:u.previewCard;}
bool confirmed()const{return u.lobby.playing&&(u.lobby.answered&(1<<u.lobby.seat))!=0;}
void previewChoice(int slot){
    request(Action::PreviewCard,preview()==slot?-1:slot);
}
// The value line carries the variable amount. Keep the effect valid for every rank.
const flight::Text& cardInfo(int id)const{
    return id<flight::NPerks?flight::Perks[id]:flight::Arts[r.pilot][id-flight::NPerks].card;
}
FString rankEffect(int id,bool upgrading=false)const{
    if(id>=flight::NPerks){
        const auto& art=flight::Arts[r.pilot][id-flight::NPerks];
        int rank=FMath::Clamp(r.stack(id)+int(upgrading||u.page==Page::Draft),1,3);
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
        // The first amount is already in the effect sentence. Only repeat
        // it on an upgrade, where the comparison adds information.
        if(!rank&&next)return fr(flight::Pilots[r.pilot].name);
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
// Always on the Play page. Hover has no network side effect and Enter is
// deliberately separate from Space, the default dodge binding.
void pendingPick(){
    if(!r.act.active||!r.reward||r.dead||u.page!=Page::Play||flight::guardianShot(r)>=0)return;
    const int count=r.choice[0]==r.choice[1]?1:r.choice[0]==r.choice[2]?2:3;
    const bool passive=r.gift==flight::Attunement;
    const bool regular=r.gift==flight::Normal&&!flight::overdrive(r);
    const int levels=FMath::Max(1,r.level-r.act.offered+1);
    const float elapsed=u.time-u.offerAt;
    const float left=1266+x0,cy=707+y0,base=cy+59;
    const bool tab=tabFree()&&u.key==EKeys::Tab;
    if(tab){u.pickOpen=!u.pickOpen;u.sound=1;return;}
    if(elapsed<2.45f){
        const float alpha=1-FMath::SmoothStep(1.96f,2.45f,elapsed);
        const float y=(u.time-u.completionAt<3.35f?140.f:105.f)-14*(1-FMath::SmoothStep(0.f,.28f,elapsed));
        tablet(612,y-24,376,48,opacity(ink,.94f*alpha),opacity(gilding,alpha));
        for(float x:{636.f,964.f})star(x,y,10,opacity(gilding,alpha));
        label(levels==1?FString(lang(TEXT("Upgrade ready"),TEXT("Amélioration disponible"))):
            num(levels)+lang(TEXT(" upgrades ready"),TEXT(" choix en attente")),800,y,22,opacity(gilding,alpha),.5f,302);
    }
    if(u.lobby.playing&&u.lobby.stale){
        tablet(left,base,310,41,ink,brass);
        label(lang(TEXT("Reconnecting…"),TEXT("Reconnexion…")),left+155,base+20,21,amber,.5f,270);
        return;
    }
    bool bound=false;
    for(int j=0;j<BindCount;++j)bound|=s.key(j)==u.key;
    const int key=bound?-1:digit(u.key)-1;
    const bool selecting=key>=0&&key<count;
    if(selecting)u.pickOpen=true;
    if(!u.pickOpen){
        u.pickHover=over(left,base,310,41);
        tablet(left,base,310,41,ink,u.pickHover?jade:brass);
        label((tabFree()?FString(TEXT("Tab    ")):FString())+num(levels)+
            lang(TEXT("  •  Upgrade"),TEXT("  •  Amélioration")),left+155,base+20,21,gilding,.5f,284);
        if(u.pickHover&&click)u.pickOpen=true;
        return;
    }
    int picked=preview(),hover=-1;
    const bool valid=picked>=0&&picked<count;
    auto disc=[&](float x,float y,float size,Color tone){
        for(int j=0;j<32;++j){
            const float a=j*UE_TWO_PI/32,b=a+UE_TWO_PI/32;
            tri({x,y},{x+size*FMath::Cos(a),y+size*FMath::Sin(a)},
                {x+size*FMath::Cos(b),y+size*FMath::Sin(b)},tone);
        }
    };
    for(int i=0;i<count;++i){
        const float cx=left+155+(i-(count-1)*.5f)*107;
        const bool hot=FMath::Square(mx-cx)+FMath::Square(my-cy)<=48*48||over(cx-15,cy+35,30,20);
        if(hot)hover=i;
        const int id=r.choice[i];
        const auto& card=passive?flight::Pilots[r.pilot]:flight::offering(r,i);
        const int bits=passive?terms(passiveEffect(id)):regular?cardTerms(id):terms(fr(card.desc));
        const int sign=bits&-bits;
        const auto tone=sign?runeTone(sign):i==0?hex(0xe4acff):i==1?hex(0x89ddff):gilding;
        const bool chosen=i==picked;
        const auto border=chosen?jade:hot?pearl:brass;
        disc(cx,cy,47,chosen?azure:ink);
        ring(cx,cy,46,border,48,0,chosen?3:1.6f);
        ring(cx,cy,40,opacity(chosen?jade:tone,hot||chosen?.94f:.52f),48,0,1.3f);
        if(sign)runeIcon(sign,cx,cy-2,1.73f);
        else if(regular&&id>=flight::NPerks)weapon(cx,cy-2,25,r.pilot,tone);
        else emblem(cx,cy-2,27,regular?id:100+(passive?id:r.pilot*3+i),tone);
        if(chosen){
            diamond(cx+32,cy-30,12,jade);
            line({cx+27,cy-30},{cx+31,cy-26},ink,2.3f);
            line({cx+31,cy-26},{cx+37,cy-34},ink,2.3f);
        }
        disc(cx,cy+40,14,ink);
        ring(cx,cy+40,14,border,24,0,1.5f);
        label(num(i+1),cx,cy+39,19,chosen?jade:gilding,.5f);
    }
    const bool later=over(left,base,132,40),ok=over(left+136,base,174,40);
    u.pickHover=hover>=0||later||ok;
    tablet(left,base,132,40,ink,later?jade:brass);
    label(lang(TEXT("Esc  Later"),TEXT("Échap  Replier")),left+66,base+20,18,pearl,.5f,116);
    tablet(left+136,base,174,40,valid?(ok?pearl:jade):deep,valid?jade:steel);
    label(lang(TEXT("Enter  Confirm"),TEXT("Entrée  Confirmer")),left+223,base+20,18,valid?ink:fog,.5f,157);
    if(levels>1){
        disc(left-27,base+20,20,ink);
        label(FString(TEXT("+"))+num(levels-1),left-27,base+20,19,gilding,.5f,36);
    }
    int detail=hover>=0?hover:valid?picked:-1;
    if(detail>=0){
        const int id=r.choice[detail];
        FString name,info,sub;
        if(passive){
            name=passiveName(id);info=passiveEffect(id);
            sub=lang(TEXT("Passive   •   This run only"),TEXT("Passif   •   Pour cette partie"));
        }else{
            const auto& card=flight::offering(r,detail);
            name=fr(card.name);info=regular?rankEffect(id,true):fr(card.desc);
            sub=regular?lang(TEXT("Rank "),TEXT("Rang "))+num(r.stack(id)+1)+TEXT("/3    •    ")+rankLine(id,r.stack(id),true):
                r.gift==flight::Calling?lang(TEXT("Specialization"),TEXT("Spécialisation")):
                r.gift==flight::Evolution?lang(TEXT("Power evolution"),TEXT("Évolution du pouvoir")):
                lang(TEXT("This run only"),TEXT("Pour cette partie"));
        }
        const float textSize=width(info,19)>1320?16.f:19.f;
        TArray<FString> words;
        info.ParseIntoArrayWS(words);
        int rows=1;
        FString row;
        for(const auto& word:words){
            FString next=row.IsEmpty()?word:row+TEXT(" ")+word;
            if(!row.IsEmpty()&&width(next,textSize)>352){++rows;row=word;}
            else row=next;
        }
        const float h=110+(rows-1)*textSize*1.22f;
        const float tx=left-78,ty=cy-57-h;
        tablet(tx,ty,388,h,opacity(ink,.98f),jade);
        label(name,tx+18,ty+26,24,jade,0,302);
        label(TEXT("[")+num(detail+1)+TEXT("]"),tx+370,ty+26,18,fog,1,42);
        label(sub,tx+18,ty+54,19,gilding,0,352);
        paragraph(info,tx+18,ty+84,textSize,352,pearl,0,true);
    }
    if(later&&click){u.pickOpen=false;return;}
    if(selecting||(click&&hover>=0&&elapsed>.16f))previewChoice(selecting?key:hover);
    else if(valid&&((ok&&click)||(!bound&&u.key==EKeys::Enter)))request(Action::Choose,picked);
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
