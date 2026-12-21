// Local clues only. A separate party on the other bank never receives
// someone else's objective card. All inputs still go through the host.
const TCHAR* hallTitle(int site)const{
    if(site==7&&localProvince()>=0)return arcVault(localProvince());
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
    const bool braided=flight::braidedFen(marsh);
    if(flight::twinsDen(marsh)&&!(marsh.done&64)){
        const float distance=marchDistance(flight::land(marsh).sites[6].p);
        if(distance<((marsh.started&64)?17.f:10.f)){
            if(marsh.started&64){
                card(lang(TEXT("The twins of the mire"),TEXT("Les jumeaux de la tourbe")),
                    marsh.progress[6]<1?lang(TEXT("A second guardian stirs at 55% health"),TEXT("À 55 % de vie, le second gardien se réveille")):
                    lang(TEXT("Escape the pull and sidestep the charge"),TEXT("Sortez du tourbillon et esquivez la charge")),ember);
            }else card(lang(TEXT("Blood pact   •   Extreme danger"),TEXT("Pacte de sang   •   Danger extrême")),
                distance>2.65f?lang(TEXT("Approach to challenge two guardians"),TEXT("Approchez pour défier deux gardiens")):
                lang(TEXT("Hold E to wake both guardians"),TEXT("Maintenez E pour défier les deux gardiens")),
                ember,marsh.next[6]/flight::DenHold,
                lang(TEXT("Epic or better gear if you survive the act"),TEXT("Équipement épique ou mieux si vous terminez l’acte")));
            return;
        }
    }
    if(braided)for(int id:{6,7})if(flight::dungeon(marsh,id)){
        if(!flight::hallStep(marsh,id)&&marchDistance(flight::chamber(marsh,id,0))<14){
            card(hallTitle(id),lang(TEXT("Light two braziers, then clear the inner hall"),TEXT("Allumez deux brasiers puis libérez la salle du fond")),
                amber,0,lang(TEXT("Optional dungeon   •   Personal gear"),TEXT("Donjon facultatif   •   Équipement personnel")));
            return;
        }
        if((marsh.done&(1<<id))&&marsh.next[id]>0&&marchDistance(flight::chamber(marsh,id,2))<21){
            card(hallTitle(id),lang(TEXT("Dungeon cleared   •   The treasure is yours"),TEXT("Donjon conquis   •   Le trésor est à vous")),jade);
            return;
        }
    }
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
                    id==7&&localProvince()>=0?arcCache(localProvince()):lang(TEXT("Hidden cache"),TEXT("Réserve cachée")),
                    lang(TEXT("Touch the reliquary for a shield and fresh skills"),TEXT("Touchez le reliquaire pour un bouclier et une recharge")),jade);
                return;
            }
            if(!s.hints||marchDistance(flight::chamber(marsh,id,1))>8)continue;
            const TCHAR* traps[]={
                lang(TEXT("Burial circles erupt in turn. Step between them."),TEXT("Les cercles éclatent tour à tour. Passez entre eux.")),
                lang(TEXT("Spore mines alternate sides. Weave between them."),TEXT("Les spores alternent de côté. Avancez en zigzag.")),
                lang(TEXT("Dodge across each wave of light."),TEXT("Traversez chaque vague de lumière en esquivant.")),
                lang(TEXT("Stay in the middle, then leave before it closes."),TEXT("Restez au centre, puis sortez avant la fermeture."))};
            card(hallTitle(id),id==7&&localProvince()>=0?arcAvoid(localProvince()):traps[flight::hallFamily(marsh,id)],amber);
            return;
        }
        if(s.hints&&r.campaign.ruler()>=0&&flight::gateOpen(marsh)&&
           marchDistance(flight::land(marsh).sites[3].p)<13.f&&!u.actChart&&r.nZones==0)
            card(lang(TEXT("On the broken stones"),TEXT("Sur les pierres brisées")),arcOmen(r.campaign.ruler()),jade);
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
    auto clue=text[kind];
    if(braided)switch(kind){
        case flight::WispTrail:clue.goal=lang(TEXT("Stay in each light until it leaves a mine"),TEXT("Restez dans chaque lueur jusqu’à la mine"));break;
        case flight::ForbiddenRite:clue.goal=lang(TEXT("Break three seals in 9 s and escape the blasts"),TEXT("Brisez trois sceaux en 9 s et évitez les explosions"));break;
        case flight::ElderHeart:clue.goal=lang(TEXT("Stand on each root for 3 s"),TEXT("Restez 3 s sur chaque racine"));break;
        case flight::GreatHunt:clue.goal=lang(TEXT("Inspect both tracks, then hunt the beast"),TEXT("Examinez les deux traces puis traquez la bête"));break;
        case flight::LostCemetery:clue.goal=lang(TEXT("Stay at each grave until the dead rise"),TEXT("Veillez chaque tombe jusqu’au réveil des morts"));break;
        case flight::LastSurvivors:clue.goal=lang(TEXT("Keep the gold circle clear for 21 s"),TEXT("Gardez le cercle doré libre pendant 21 s"));break;
        case flight::CursedChest:
            if(step>=4&&flight::mimicChest(marsh,focus)){
                clue.name=lang(TEXT("The mimic"),TEXT("La mimique"));
                clue.goal=lang(TEXT("Sidestep the jaws and kill the mimic"),TEXT("Esquivez les crocs et tuez la mimique"));
            }
            break;
        default:break;
    }
    const float distance=marchDistance(flight::encounterPoint(marsh,focus));
    if(step==7){card(clue.name,lang(TEXT("The seals closed"),TEXT("Les sceaux se sont refermés")),ember);return;}
    if(step==6){
        const bool paid=marsh.beat[0]&flight::encounterFlag(focus);
        card(FString(clue.name)+lang(TEXT("   •   Complete"),TEXT("   •   Terminé")),
            paid?FString(clue.reward)+TEXT("   +")+decimal(flight::EncounterXP)+TEXT(" XP"):FString(lang(TEXT("Return to the starting mark to collect"),TEXT("Revenez au point de départ pour la récompense"))),jade);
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
    if(kind==flight::ForbiddenRite||kind==flight::LastSurvivors){
        name+=TEXT("   •   ")+num(FMath::CeilToInt(timer))+TEXT(" s");
        if(kind==flight::ForbiddenRite&&braided)name+=TEXT("   •   ")+num(step)+TEXT(" / 3");
        if(kind==flight::LastSurvivors)fill=1-timer/(braided?21.f:12.f);
    }else if(!flight::quarryReleased(kind,step)){
        const bool two=kind==flight::ElderHeart||kind==flight::GreatHunt;
        name+=TEXT("   •   ")+num(step)+(two?TEXT(" / 2"):TEXT(" / 3"));
        const float dwell=flight::taleDwell(marsh,kind);
        if(dwell>0)fill=timer/dwell;
        else fill=1-timer/flight::taleInterval(marsh);
    }else for(int j=0;j<r.nEnemies;++j){
        const auto& foe=r.enemies[j];
        if((foe.uid&0xffffff)==flight::encounterTarget(marsh)&&foe.maxHp>0){fill=foe.hp/foe.maxHp;break;}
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
