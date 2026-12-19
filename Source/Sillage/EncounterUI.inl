// Local clues only. A separate party on the other bank never receives
// someone else's objective card. All inputs still go through the host.
const TCHAR* hallTitle(int site)const{
    switch(flight::hallFamily(r.act,site)){
        case 0:return lang(TEXT("Crypt of Ashes"),TEXT("Crypte des Cendres"));
        case 1:return lang(TEXT("Spore Caverns"),TEXT("Grottes des Spores"));
        case 2:return lang(TEXT("Sunken Temple"),TEXT("Temple englouti"));
        default:return lang(TEXT("Iron Cells"),TEXT("Geôles de fer"));
    }
}
void encounterPrompt(){
    const auto& marsh=r.act;
    if(!flight::wideFen(marsh)||r.dead||u.lobby.help||u.noticeUntil>u.time||u.callTime>0||
       u.time<u.actFindUntil||(r.reward&&u.pickOpen)||(marsh.started&16))return;
    if(s.hints&&r.seconds<8&&!marsh.started)return;
    if(over(682,817+y0,492,63))return;
    if(u.lobby.playing)for(int i=0;i<4;++i)if((u.lobby.mask&(1<<i))&&
        u.lobby.rescues[i].time>0&&marchDistance(u.lobby.party[i].pose.p)<=2.9f)return;
    for(int site=5;site<flight::SiteCount;++site)
        if((marsh.loot&(1<<site))&&marchDistance(marsh.cache[site])<(site==6?8:13))return;
    auto card=[&](const FString& name,const FString& hint,Color tone,float fill=0,const TCHAR* prize=nullptr){
        const float top=(prize?636:659)+y0;
        tablet(527,top,546,prize?93:70,opacity(ink,.94f),opacity(tone,.9f));
        fade(539,top+4,385,31,opacity(tone,.11f),opacity(tone,0));
        diamond(551,top+20,6,tone);diamond(1049,top+20,6,tone);
        label(name,800,top+20,22,tone,.5f,472);
        label(hint,800,top+47,20,pearl,.5f,510);
        if(prize)label(prize,800,top+70,18,jade,.5f,510);
        if(fill>0)gauge(553,top+(prize?85:62),494,3,fill,1,tone);
    };
    int focus=-1;
    float closest=1e6f;
    for(int slot=0;slot<flight::encounterCount(marsh);++slot){
        const int step=flight::encounterStage(marsh,slot);
        const float distance=marchDistance(flight::encounterPoint(marsh,slot));
        const bool paid=marsh.beat[0]&flight::encounterFlag(slot);
        if((paid||step==7)&&flight::encounterDelay(marsh,slot)<=0)continue;
        if(distance>(step?16.f:7.5f))continue;
        const float score=distance+(step&&step<6?-6.f:0.f);
        if(score<closest){focus=slot;closest=score;}
    }
    if(focus<0){
        for(int id:{6,7})if(flight::dungeon(marsh,id)){
            if(flight::secretHall(marsh,id)&&flight::hallStep(marsh,id)==2&&
               marchDistance(flight::hiddenRoom(marsh,id))<6){
                if(!(marsh.beat[0]&flight::chamberFlag(id)))card(
                    lang(TEXT("Hidden cache"),TEXT("Réserve cachée")),
                    lang(TEXT("Touch the reliquary for a shield and fresh skills"),TEXT("Touchez le reliquaire pour un bouclier et une recharge")),jade);
                return;
            }
            if(!s.hints||marchDistance(flight::chamber(marsh,id,1))>8)continue;
            const TCHAR* traps[]={
                lang(TEXT("Burial circles erupt in turn. Step between them."),TEXT("Les cercles éclatent tour à tour. Passez entre eux.")),
                lang(TEXT("Spore mines alternate sides. Weave between them."),TEXT("Les spores alternent de côté. Avancez en zigzag.")),
                lang(TEXT("Dodge across each wave of light."),TEXT("Traversez chaque vague de lumière en esquivant.")),
                lang(TEXT("Stay in the middle, then leave before it closes."),TEXT("Restez au centre, puis sortez avant la fermeture."))};
            card(hallTitle(id),traps[flight::hallFamily(marsh,id)],amber);
            return;
        }
        return;
    }
    const int kind=flight::encounterKind(marsh,focus),step=flight::encounterStage(marsh,focus);
    const float timer=flight::encounterDelay(marsh,focus);
    struct Clue {const TCHAR* name;const TCHAR* goal;const TCHAR* reward;};
    const Clue text[]={
        {lang(TEXT("The drowned bell"),TEXT("La cloche noyée")),lang(TEXT("Stay in the ring through three tolls"),TEXT("Restez dans le cercle pendant trois coups")),lang(TEXT("22 shield"),TEXT("22 de bouclier"))},
        {lang(TEXT("Blood altar"),TEXT("Autel de sang")),lang(TEXT("Offer 12 HP at the altar"),TEXT("Offrez 12 PV à l’autel")),lang(TEXT("Power and skill cooldowns cleared, 12 s of frenzy"),TEXT("Recharges annulées et frénésie de 12 s"))},
        {lang(TEXT("Errant wisp"),TEXT("Feu follet")),lang(TEXT("Follow the three lights"),TEXT("Suivez les trois lumières")),lang(TEXT("Dodge ready, 3 s invulnerable"),TEXT("Esquive prête et invincibilité de 3 s"))},
        {lang(TEXT("Last survivors"),TEXT("Derniers survivants")),lang(TEXT("Keep enemies out of the inner circle"),TEXT("Gardez le petit cercle libre de tout ennemi")),lang(TEXT("22 HP and 8 shield"),TEXT("22 PV et 8 de bouclier"))},
        {lang(TEXT("Forgotten cemetery"),TEXT("Cimetière oublié")),lang(TEXT("Visit the three marked graves"),TEXT("Rejoignez les trois tombes marquées")),lang(TEXT("12 shield and Shift ready"),TEXT("12 de bouclier et Maj prête"))},
        {lang(TEXT("Forbidden rite"),TEXT("Rite interdit")),lang(TEXT("Break both seals within 7 s"),TEXT("Brisez les deux sceaux en 7 s")),lang(TEXT("Power ready, 9 s of frenzy"),TEXT("Pouvoir prêt et frénésie de 9 s"))},
        {lang(TEXT("Heart of the elder"),TEXT("Cœur du doyen")),lang(TEXT("Stand on each root for 1.5 s"),TEXT("Restez 1,5 s sur chaque racine")),lang(TEXT("26 HP"),TEXT("26 PV"))},
        {lang(TEXT("The great hunt"),TEXT("La grande chasse")),lang(TEXT("Track the beast by its prints"),TEXT("Suivez les traces de la bête")),lang(TEXT("Dodge ready, 14 s of frenzy"),TEXT("Esquive prête et frénésie de 14 s"))},
        {lang(TEXT("Cursed chest"),TEXT("Coffre maudit")),lang(TEXT("Stay in the ring and avoid the mines"),TEXT("Restez dans le cercle et évitez les mines")),lang(TEXT("15 HP and 16 shield"),TEXT("15 PV et 16 de bouclier"))},
        {lang(TEXT("Silent hearth"),TEXT("Foyer silencieux")),lang(TEXT("Linger at each echo, then return"),TEXT("Écoutez chaque écho, puis revenez")),lang(TEXT("10 shield, 3 s invulnerable"),TEXT("10 de bouclier et invincibilité de 3 s"))},
        {lang(TEXT("False night"),TEXT("La nuit trompeuse")),lang(TEXT("Survive three assaults in the ring"),TEXT("Survivez à trois assauts dans le cercle")),lang(TEXT("Both powers ready and 25 shield"),TEXT("Pouvoirs prêts et 25 de bouclier"))},
        {lang(TEXT("Fallen champion"),TEXT("Champion déchu")),lang(TEXT("Slay the crowned champion"),TEXT("Abattez le champion couronné")),lang(TEXT("20 shield and 11 s of frenzy"),TEXT("20 de bouclier et frénésie de 11 s"))}
    };
    static_assert(UE_ARRAY_COUNT(text)==flight::TaleCount);
    const auto& clue=text[kind];
    const float distance=marchDistance(flight::encounterPoint(marsh,focus));
    if(step==7){card(clue.name,lang(TEXT("The seals closed"),TEXT("Les sceaux se sont refermés")),ember);return;}
    if(step==6){
        const bool paid=marsh.beat[0]&flight::encounterFlag(focus);
        card(FString(clue.name)+lang(TEXT("   •   Complete"),TEXT("   •   Terminé")),
            paid?FString(clue.reward)+TEXT("   +12 XP"):FString(lang(TEXT("Return to the starting mark to collect"),TEXT("Revenez au point de départ pour la récompense"))),jade);
        return;
    }
    if(!step){
        const bool blood=kind==flight::BloodAltar;
        if(marsh.beat[0]&flight::encounterFlag(focus))return;
        const auto* key=distance>2.65f?lang(TEXT("Approach"),TEXT("Approchez")):
            blood&&r.hp<=12?lang(TEXT("Too little HP"),TEXT("PV insuffisants")):
            blood?lang(TEXT("Stand still and hold E"),TEXT("Arrêtez-vous et maintenez E")):
            lang(TEXT("Hold E"),TEXT("Maintenez E"));
        FString name=FString(clue.name)+TEXT("   •   ")+key;
        if(distance>2.65f)name+=TEXT("   ")+num(FMath::CeilToInt(distance))+TEXT(" m");
        const float fill=blood&&(marsh.beat[5]>>29)!=marsh.seat?0:timer/flight::encounterHold(kind);
        FString prize=clue.reward;
        if(!blood&&flight::awaitsDiscovery(marsh,flight::Discovery::Tale))
            prize+=lang(TEXT("   +   Bonus skill"),TEXT("   +   Compétence bonus"));
        card(name,clue.goal,blood?ember:amber,fill,distance<=2.65f?*prize:nullptr);
        return;
    }
    FString name=clue.name;
    const auto* action=kind==flight::GreatHunt&&step==3?lang(TEXT("Slay the crowned beast"),TEXT("Abattez la bête couronnée")):clue.goal;
    float fill=0;
    if(kind==flight::ForbiddenRite||kind==flight::LastSurvivors)
        name+=TEXT("   •   ")+num(FMath::CeilToInt(timer))+TEXT(" s");
    else if(!flight::quarryReleased(kind,step)){
        const bool two=kind==flight::ElderHeart||kind==flight::GreatHunt;
        name+=TEXT("   •   ")+num(step)+(two?TEXT(" / 2"):TEXT(" / 3"));
        if(kind==flight::ElderHeart||kind==flight::SilentHome)fill=timer/(two?1.5f:.72f);
    }
    if(kind==flight::LastSurvivors)for(int i=0;i<r.nEnemies;++i){
        const auto point=flight::encounterPoint(marsh,focus);
        const auto& foe=r.enemies[i];
        if(foe.hp>0&&FMath::Square(foe.p.x-point.x)+FMath::Square(foe.p.y-point.y)<9){
            action=lang(TEXT("Drive foes out of the gold circle to resume"),TEXT("Chassez les ennemis du cercle doré pour reprendre"));
            break;
        }
    }
    card(name,action,jade,fill);
}
