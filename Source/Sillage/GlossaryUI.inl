// These values describe the highlighted card before committing the pick.
FString classTip(int a)const{
    if(flight::wideFen(r.act)){
        if(r.pilot==6&&(a==0||a==3))return lang(TEXT("Each lit diamond is a crystal. Shift breaks nearby ones first so Fracture can hit chilled foes."),TEXT("Un losange par cristal. Maj brise d’abord les plus proches pour que Fracture profite du Givre."));
        if(r.pilot==5&&a==1)return lang(TEXT("Two green diamonds unlock the burst. Back away to spend them or press forward to keep your damage."),TEXT("Deux losanges verts arment l’onde. Reculez pour les dépenser ou avancez pour conserver vos dégâts."));
        if(r.pilot==3&&a==2)return lang(TEXT("The bar below your weapon shows how long a dodge can still echo from the blink origin."),TEXT("La barre sous votre arme indique le temps restant pour doubler les éclairs au départ du saut."));
        if(r.pilot==4&&a==7)return lang(TEXT("Start inside Sacred Dawn. Land near an ally to share the heal."),TEXT("Partez de l’Aube sacrée. Rejoignez un allié pour partager le soin."));
        if(r.pilot==7&&a==4)return lang(TEXT("Two wounds are enough to pass one on. A teammate can supply the mark."),TEXT("Deux plaies suffisent pour en transmettre une. Un allié peut poser la marque."));
    }
    if(r.pilot==2&&(a==3||a==5))return lang(TEXT("Your volley marks for 1.45 s. With Stalk, the marking hit gains the Barbed arrows bonus."),TEXT("Votre volée marque pendant 1,45 s. Avec Traque, la flèche qui marque profite déjà de Barbelures."));
    if(r.pilot==8&&a==3)return lang(TEXT("Use Shift before raising your army for the extra freeze and dodge recovery."),TEXT("Utilisez Maj avant de lever l’armée pour obtenir le gel et récupérer votre esquive."));
    if(r.pilot==5&&a==10)return lang(TEXT("Strike twice during the window. The first hit marks, the next hits harder."),TEXT("Frappez deux fois pendant cet effet. Le premier coup marque, le suivant frappe plus fort."));
    if(a>=4){
        if(r.pilot==7&&a==4)return lang(TEXT("Gravecall can steal life from bleeding foes twice per second."),TEXT("Appel des tombes peut voler de la vie deux fois par seconde avec les plaies."));
        const int other=flight::linkedOwned(r,a);
        if(other>=0)return FString(lang(TEXT("Works with    /    "),TEXT("Se combine avec    /    ")))+fr(flight::Arts[r.pilot][other].card.name);
        return lang(TEXT("Class art for this run. You can still learn other arts."),TEXT("Art de classe pour cette partie. Les autres arts restent accessibles."));
    }
    if(r.pilot==8&&a<2)return lang(TEXT("Kills and servants leave up to four bones for 8 s. Collect or detonate each bone once."),TEXT("Victimes et serviteurs laissent jusqu’à quatre os pendant 8 s. Ramassez ou faites exploser chaque os une fois."));
    if((r.pilot==0&&a==2)||(r.pilot==4&&!a)||(r.pilot==5&&!a)||(r.pilot==6&&a==2)||(r.pilot==8&&a==2)){
        if(r.pending==9)return lang(TEXT("Your oath blocks shield gain. Change oaths first."),TEXT("Le serment actuel bloque les gains de bouclier. Changez de serment."));
        return FString(lang(TEXT("Current shield cap   "),TEXT("Plafond actuel du bouclier   ")))+num(int(r.shieldCap()));
    }
    if(r.pilot==1&&a==1)return lang(TEXT("Build up shield before Earthsplitter. The base bonus works even at zero shield."),TEXT("Cherchez du bouclier avant Fendeterre. Le bonus de base fonctionne sans bouclier."));
    if(r.pilot==5&&a==1)return lang(TEXT("Keep facing the same enemy. Changing melee targets resets your streak."),TEXT("Gardez le même adversaire en face de vous. Changer de cible en mêlée interrompt la série."));
    if(r.pilot==6&&!a)return lang(TEXT("Crystals burst after 1 s, dealing damage and Chill within 3 m."),TEXT("Chaque cristal éclate après 1 s et inflige des dégâts et Givre sur 3 m."));
    if(r.pilot==3&&a==1)return lang(TEXT("Wait for enemies to close in before blinking away from the pack."),TEXT("Laissez la horde vous encercler puis téléportez-vous hors de sa portée."));
    if(r.pilot==7&&!a)return lang(TEXT("The second hit cannot spread again. Fight near two targets."),TEXT("Le deuxième impact ne se propage pas. Restez près de deux ennemis."));
    if(r.pilot==2&&!a)return lang(TEXT("Distance is checked at impact. Step back while the shot travels."),TEXT("La distance est mesurée à l’impact. Reculez pendant le trajet du projectile."));
    return lang(TEXT("Personal effect. Any specialization can use it. Allies keep their own choices."),TEXT("Effet personnel. Toutes les spécialisations peuvent en profiter. Chaque allié garde ses choix."));
}
void glossary(int slot){
    using namespace flight;
    int id=r.choice[slot];
    const int nextRank=FMath::Min(r.stack(id)+1,flight::MaxRank);
    const auto* card=cardInfo(id).name;
    int fromTeam=0;
    if(u.lobby.playing)for(int i=0;i<4;++i)
        if(i!=u.lobby.seat&&(u.lobby.mask&(1<<i)))fromTeam|=u.lobby.party[i].pose.elements;
    int missing=needs(id)&~elements(r);
    const bool supplied=missing&&hasCardSource(r,id,fromTeam);
    Color flag=jade;
    FString state=lang(TEXT("Available now"),TEXT("Disponible"));
    FString detail,trigger;
    if(id==38&&!conductor(r)){
        state=lang(TEXT("Requires Lightning"),TEXT("Foudre requise"));flag=amber;
        trigger=lang(TEXT("You have no Lightning source. Add Thunderstorm, Shattered Sky or a Stormbow. An ally’s bolts cannot trigger this."),
                     TEXT("Vous ne produisez pas de foudre. Ajoutez Orage, Ciel brisé ou un Arc de l’orage. Les éclairs alliés ne comptent pas."));
    }else if(id==29&&r.pilot==8){
        flag=ember;state=lang(TEXT("Incompatible"),TEXT("Incompatible"));
        trigger=lang(TEXT("Skeletons cannot intercept projectiles. This upgrade cannot trigger for your class."),
                     TEXT("Les squelettes n’interceptent aucun tir. Votre classe ne peut pas déclencher cet effet."));
    }else if((id==32||id==22||id==50)&&r.pending==9){
        flag=ember;state=lang(TEXT("Blocked by oath"),TEXT("Serment incompatible"));
        trigger=lang(TEXT("Your current oath prevents all shield gain. Replace it to enable this effect."),TEXT("Votre serment bloque tout gain de bouclier. Remplacez-le pour activer cet effet."));
    }else if(missing){
        if(supplied){
            state=lang(TEXT("Team combo"),TEXT("Synergie de groupe"));
            trigger=lang(TEXT("An ally can supply the missing effect. Time your hit or killing blow while it is active."),
                         TEXT("Un allié peut fournir l’effet manquant. Frappez ou achevez la cible pendant cet effet."));
        }else{
            if(id!=39)missing&=~fromTeam;
            else missing&=~(fromTeam&4); // Only your own burn can inherit Pyromancy.
            if(missing){
                flag=amber;state=lang(TEXT("Needs a source"),TEXT("Source requise"));
                trigger=missing==3?lang(TEXT("You still need both Burn and Chill. Apply them together before your weapon hits."),TEXT("Il vous manque le feu et le givre. Les deux doivent être actifs au moment du tir.")):
                    missing==5?lang(TEXT("You need your own Burn and a Mark on the same enemy."),TEXT("Il manque votre brûlure et une marque sur le même ennemi.")):
                    missing==1?lang(TEXT("You cannot apply Burn yet. Take Crown or Dragon Blood to ignite enemies."),TEXT("Vous ne pouvez pas encore embraser. Choisissez Couronne ou Sang de dragon.")):
                    missing==2?lang(TEXT("No source of Chill yet. Try Chill or Winter’s Bite."),TEXT("Aucune source de givre. Ajoutez Givre ou Morsure de l’hiver.")):
                    lang(TEXT("No source of Mark yet. Add Fang or Winter’s Bite."),TEXT("Aucune source de marque. Ajoutez Croc ou Morsure de l’hiver."));
            }
        }
    }
    bool fire=id==5||id==17||id==35||id==37||id==38||id==39||id==45;
    if(fire){
        detail=lang(TEXT("Burn   •   10.5 base damage/s. Only the longest duration applies."),
                    TEXT("Brûlure   •   10,5 dégâts de base/s. Seule la durée la plus longue s’applique."));
        detail+=r.pilot==4&&(id==5||r.perks[5])?lang(TEXT(" Paladin hits last 6 s."),TEXT(" Coups du paladin, 6 s.")):
            lang(TEXT(" 3 s normally, 4 s from dodge or blade."),TEXT(" 3 s, ou 4 s par esquive ou lame."));
        if(trigger.IsEmpty()){
            if(id==38)trigger=lang(TEXT("Your own Lightning hits apply Burn for 3 s and Mark for 4 s. Mark increases damage taken by 50%."),TEXT("Vos éclairs embrasent 3 s et marquent 4 s. La marque augmente les dégâts reçus de 50 %."));
            if(id==39)trigger=lang(TEXT("Your Burn deals 21 base damage/s against marked enemies, before Mark adds another 50%."),TEXT("Votre feu inflige 21 dégâts de base/s aux cibles marquées, avant le bonus de 50 % de la marque."));
            if(id==35)trigger=lang(TEXT("Land the killing blow while Burn is active. The blast deals 23 base damage within 2.3 m."),TEXT("Achevez une cible en feu. L’explosion inflige 23 dégâts de base sur 2,3 m."));
            if(id==17)trigger=lang(TEXT("Ignite enemies within 5 m of your starting point for 4 s."),TEXT("Embrasez pendant 4 s dans les 5 m autour du départ."));
            if(id==37)trigger=lang(TEXT("Hit a burning, chilled enemy with your weapon. Chill slows ordinary enemies by 66%."),TEXT("Frappez une cible en feu et givrée avec votre arme. Le givre ralentit les ennemis ordinaires de 66 %."));
            if(id==45)trigger=r.pilot==4?lang(TEXT("Replaces your 27 damage pulse with 55 damage and Burn every second within 4 m."),TEXT("Votre aura passe de 27 à 55 dégâts et embrase chaque seconde sur 4 m.")):
                lang(TEXT("A 3.5 m aura follows you. Each pulse deals 27 base damage and ignites enemies once per second."),TEXT("L’aura de 3,5 m vous suit. Elle inflige 27 dégâts de base et embrase chaque seconde."));
            if(trigger.IsEmpty())trigger=lang(TEXT("Your weapon ignites on hit. Refreshing Burn does not trigger an extra tick."),TEXT("L’arme embrase à l’impact. Renouveler le feu ne provoque pas de coup supplémentaire."));
        }
    }else if(id==7||id==30||id==57){
        detail=lang(TEXT("Lightning   •   Each strike jumps up to 15 m from the last hit. The chain ends if no target is in range."),TEXT("Foudre   •   Chaque éclair parcourt jusqu’à 15 m depuis le dernier impact. La chaîne s’arrête sans cible."));
        trigger=id==7?lang(TEXT("A weapon critical hit starts up to 2 jumps for 21 damage each. No other Lightning source needed."),TEXT("Un critique d’arme lance jusqu’à 2 éclairs de 21 dégâts. Aucune autre source requise.")):
            id==30?lang(TEXT("Casting your power creates up to 3 strikes for 42 damage each. No prior source needed."),TEXT("Le pouvoir déclenche jusqu’à 3 éclairs de 42 dégâts. Aucune autre source requise.")):
            lang(TEXT("Dodging creates up to 4 strikes for 50 damage each. No prior source needed."),TEXT("L’esquive déclenche jusqu’à 4 éclairs de 50 dégâts. Aucune autre source requise."));
    }else if(id==6||id==18||id==36||id==31){
        detail=lang(TEXT("Chill   •   Slows ordinary enemies by 66% and bosses by 32%. Slows do not stack."),TEXT("Givre   •   Ralentit les ennemis ordinaires de 66 % et les boss de 32 %. Aucun cumul."));
        if(trigger.IsEmpty())trigger=id==31?lang(TEXT("Power hits apply Chill for 3 s and Mark for 4 s. Mark increases incoming damage by 50%."),TEXT("Le pouvoir givre 3 s et marque 4 s. La marque augmente les dégâts reçus de 50 %.")):
            id==36?lang(TEXT("Kill a chilled enemy to fire five arrows with 12 base damage each."),TEXT("Achevez une cible givrée pour tirer cinq flèches de 12 dégâts de base.")):
            id==18?lang(TEXT("At the end of a dodge, deal 12 damage and apply Chill for 2 s within 4 m."),TEXT("Fin d’esquive, 12 dégâts et 2 s de givre sur 4 m.")):
            lang(TEXT("Shots and melee attacks apply Chill for 1.5 s."),TEXT("Vos tirs et vos coups de mêlée givrent pendant 1,5 s."));
    }else if((id>=25&&id<=34)||id==56){
        Run preview=r;preview.perks[id]=FMath::Min(flight::MaxRank,r.stack(id)+1);
        auto now=powerStats(r),next=powerStats(preview);
        detail=FString(lang(TEXT("Power   •   Base damage  "),TEXT("Pouvoir   •   Dégâts de base  ")))+measure(now.damage)+TEXT(" → ")+measure(next.damage)
            +lang(TEXT("     Cooldown  "),TEXT("     Recharge  "))+measure(now.delay)+TEXT(" → ")+measure(next.delay)+TEXT(" s     ")+shiftKey()+TEXT("   ")+measure(techniqueDelay(r))+TEXT(" → ")+measure(techniqueDelay(preview))+TEXT(" s");
        if(trigger.IsEmpty())trigger=lang(TEXT("Power upgrades also increase power damage and shorten both cooldowns. The bonus does not affect weapon damage."),TEXT("Ces choix augmentent aussi les dégâts du pouvoir et réduisent les deux recharges. Les dégâts de l’arme restent identiques."));
    }else if(id==22||id==44||id==48||id==50){
        detail=runeText(Guard,r,id,nextRank);
        if(trigger.IsEmpty())trigger=lang(TEXT("Shield gains stop at your cap. Taking damage spends shield before HP."),TEXT("Une fois le plafond atteint, aucun gain. Les coups entament le bouclier avant les PV."));
    }else if(id<15||id==53||id==55){
        detail=FString(lang(TEXT("Current weapon   •   Attacks/s   "),TEXT("Arme actuelle   •   Attaques/s   ")))+measure(attackRate(r))
            +lang(TEXT("     Auto crit   "),TEXT("     Critique auto   "))+measure(100*critChance(r,false))+TEXT("%")
            +lang(TEXT("     Manual crit   "),TEXT("     Critique manuel   "))+measure(100*critChance(r,true))+TEXT("%");
        trigger=id==9?lang(TEXT("Critical hits apply Mark for 3 s. Mark increases incoming damage by 50%."),TEXT("Un critique marque sa cible pendant 3 s. La marque augmente les dégâts reçus de 50 %.")):
            lang(TEXT("Weapon bonuses apply to your attacks. A critical shot deals 2.1× base damage before gear bonuses."),TEXT("Les bonus d’arme affectent vos attaques. Un tir critique inflige 2,1 fois les dégâts de base avant équipement."));
    }else if(id<25){
        detail=lang(TEXT("Dodge   •   Move in your chosen direction. Long Stride extends the initial 0.34 s of protection."),TEXT("Esquive   •   Avancez dans la direction choisie. Longue foulée prolonge les 0,34 s de protection initiales."));
        trigger=lang(TEXT("Dodge and Shift have separate cooldowns. You can use one while the other recharges."),TEXT("L’esquive et Maj ont des recharges distinctes. Vous pouvez utiliser l’une pendant la recharge de l’autre."));
    }else if(id==58){
        detail=lang(TEXT("Each revival   •   Restore 80% of max HP and gain 3 s of invulnerability."),TEXT("À chaque résurrection   •   Retrouvez 80 % de vos PV et gagnez 3 s d’invulnérabilité."));
        trigger=lang(TEXT("A lethal hit clears projectiles and triggers a 150-damage shockwave within 10 m."),TEXT("Un coup fatal efface les tirs et déclenche une onde de 150 dégâts sur 10 m."));
    }else if(id==43||id==41||id==42){
        detail=lang(TEXT("Taking a hit   •   Shielded hits count. Dodging through an attack does not."),TEXT("Coup reçu   •   Un coup bloqué par le bouclier compte. Un coup esquivé ne compte pas."));
        trigger=id==43?lang(TEXT("Haste adds 65% attack speed for 3 s. Repeated hits refresh the duration."),TEXT("La hâte ajoute 65 % de cadence pendant 3 s. Un nouveau coup renouvelle la durée.")):
            id==42?lang(TEXT("The shockwave deals 38 base damage within 6 m and pushes ordinary enemies back."),TEXT("L’onde inflige 38 dégâts de base sur 6 m et repousse les ennemis ordinaires.")):
            lang(TEXT("Every 10 kills in a streak, your dodge becomes available immediately."),TEXT("Chaque série de 10 éliminations réarme immédiatement votre esquive."));
    }else{
        detail=FString(lang(TEXT("This battle   •   Max HP   "),TEXT("Ce combat   •   PV max   ")))+num(FMath::CeilToInt(r.maxHp))
            +lang(TEXT("     Shield   "),TEXT("     Bouclier   "))+num(FMath::CeilToInt(r.shield))+TEXT(" / ")+num(int(r.shieldCap()));
        trigger=lang(TEXT("This choice belongs to your hero and lasts for the current run. Each ally chooses separately."),TEXT("Ce choix s’applique à votre héros pour la partie en cours. Chaque allié choisit séparément."));
    }
    if(r.stack(id)>0&&flag==jade&&!missing&&!supplied){
        trigger=rankLine(id,r.stack(id),true);
        state=r.stack(id)==2?lang(TEXT("Final rank"),TEXT("Dernier rang")):lang(TEXT("Upgrade"),TEXT("Amélioration"));
    }
    if(id==50&&r.act.active&&r.pending!=9){
        const int left=3-threeBits(r.act.done>>1);
        if(!left){
            flag=amber;state=lang(TEXT("No beacons left"),TEXT("Aucun relais restant"));
            trigger=lang(TEXT("All three battles are over. Banner cannot grant any more shield this act."),
                TEXT("Les trois combats sont terminés. Bannière ne donnera plus de bouclier dans cet acte."));
        }else{
            state=FString(lang(TEXT("Beacons left   "),TEXT("Relais restants   ")))+num(left)+TEXT(" / 3");
            trigger=lang(TEXT("Each win lights a beacon once. Banner adds shield up to your cap."),
                TEXT("Chaque victoire allume un relais une fois. Le bouclier reste plafonné."));
        }
    }
    if(supplied)flag=hex(0x9cceff);
    int bits=cardTerms(id);
    const bool isolated=(bits&wordFocus)!=0;
    if(isolated)bits=wordFocus;
    u.glossaryMask=bits;
    if(id==22&&r.pending!=9){
        const float after=FMath::Min(r.shieldCap(),r.shield+rankValue(id,nextRank));
        trigger=FString(lang(TEXT("Shield after your next dodge   "),TEXT("Bouclier après la prochaine esquive   ")))+
            measure(r.shield)+TEXT(" → ")+measure(after)+TEXT(" / ")+num(int(r.shieldCap()));
        if(r.shield>=r.shieldCap())state=lang(TEXT("Shield full"),TEXT("Bouclier plein"));
    }
    if(id==38&&conductor(r)){
        state=lang(TEXT("Lightning ready"),TEXT("Foudre disponible"));
        trigger=FString(lang(TEXT("Your lightning inflicts Burn for 3 s and Mark for "),TEXT("Vos éclairs appliquent Brûlure pendant 3 s et Marque pendant ")))+num(rankValue(38,nextRank))+TEXT(" s.");
    }
    if(id==39&&!missing&&!supplied){
        const float base=burnRate(r,false);
        trigger=FString(lang(TEXT("Burn against marked enemies   "),TEXT("Brûlure sur les cibles marquées   ")))+measure(burnRate(r,true))+TEXT(" → ")+measure(base*rankValue(id,nextRank))+lang(TEXT(" base DPS, before Mark’s 50% bonus."),TEXT(" dégâts de base/s, avant le bonus de 50 % de Marque."));
    }
    if(id==45&&r.stack(id)){
        float base=r.pilot==4?55.f:27.f;
        trigger=FString(lang(TEXT("Aura damage every second   "),TEXT("Dégâts de l’aura chaque seconde   ")))+measure(base*r.rankValue(45)*.01f)+TEXT(" → ")+measure(base*rankValue(45,nextRank)*.01f)+TEXT("  •  ")+measure(auraRadius(r))+TEXT(" m");
    }
    if(id==46)trigger=FString(lang(TEXT("Below "),TEXT("Sous ")))+measure(r.maxHp*.35f)+lang(TEXT(" HP, restore "),TEXT(" PV, récupérez "))+num(rankValue(id,nextRank))+lang(TEXT(" HP per second."),TEXT(" PV par seconde."));
    if(id==58)trigger=FString(lang(TEXT("Revival charges left   "),TEXT("Résurrections restantes   ")))+num(r.perks[58]-r.rules.spent)+TEXT(" → ")+num(nextRank-r.rules.spent)+TEXT("    •    ")+detail;
    if(classArt(id)){
        const int a=id-NPerks;
        const int tier=powerRarity(Normal,id);
        state=FString(rarity(tier))+TEXT("   •   ")+roleTag(id);
        flag=rarityColor(tier);
        trigger=classTip(a);
        detail=rankLine(id,r.stack(id),true)+lang(TEXT("    •    Personal   /   Any specialization"),TEXT("    •    Personnel   /   Toutes spécialisations"));
    }
    if(bits&&((!(id>=25&&id<=34)&&id!=56)||isolated)){
        tablet(143,592,1314,163,opacity(ink,.98f),brass);
        diamond(166,619,6,flag);
        label(fr(card),184,619,23,gilding,0,192);
        label(trigger,397,619,21,pearl,0,791);
        label(state,1430,619,21,flag,1,225);
        box(164,643,1272,1,steel);
        int columns=0,col=0;
        for(int t=1;t<=LastRune;t*=2)columns+=bool(bits&t);
        const float cell=1280.f/columns;
        for(int t=1;t<=LastRune;t*=2)if(bits&t){
            float left=160+cell*col++;
            if(col>1)box(left,658,1,79,steel);
            runeIcon(t,left+27,668);
            label(runeName(t),left+50,668,22,runeTone(t));
            cardParagraph(runeText(t,r,id,nextRank),left+15,695,20,cell-29,57,pearl,0,false);
        }
        return;
    }
    tablet(143,594,1314,157,opacity(ink,.96f),brass);
    diamond(173,623,6,flag);
    label(fr(card),193,623,24,amber,0,773);
    label(state,1422,623,23,flag,1,404);
    box(173,648,1254,1,opacity(brass,.65f));
    label(trigger,174,679,23,pearl,0,1250);
    label(detail,174,717,21,jade,0,1250);
}
