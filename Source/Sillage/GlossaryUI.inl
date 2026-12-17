// These values describe the highlighted card before committing the pick.
void glossary(int slot){
    using namespace flight;
    int id=r.choice[slot];
    const auto* card=Perks[id].name;
    int fromTeam=0;
    if(u.lobby.playing)for(int i=0;i<4;++i)
        if(i!=u.lobby.seat&&(u.lobby.mask&(1<<i)))fromTeam|=u.lobby.party[i].pose.elements;
    int missing=needs(id)&~elements(r);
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
        if(!(missing&~fromTeam)&&id!=39){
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
                    missing==2?lang(TEXT("No source of Chill yet. Add Frost or Winter’s Bite."),TEXT("Aucune source de givre. Ajoutez Givre ou Morsure de l’hiver.")):
                    lang(TEXT("No source of Mark yet. Add Fang or Winter’s Bite."),TEXT("Aucune source de marque. Ajoutez Croc ou Morsure de l’hiver."));
            }
        }
    }
    bool fire=id==5||id==17||id==35||id==37||id==38||id==39||id==45;
    if(fire){
        detail=lang(TEXT("Burn   •   10.5 base damage/s at 60 ticks/s. Keeps the longer duration without stacking."),
                    TEXT("Brûlure   •   10,5 dégâts de base/s en 60 portions. Garde la durée la plus longue, sans cumul."));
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
            lang(TEXT("Shots apply Chill for 1.5 s. Melee attacks apply it for 1.4 s."),TEXT("Vos tirs givrent 1,5 s. Vos coups de mêlée givrent 1,4 s."));
    }else if((id>=25&&id<=34)||id==56){
        Run preview=r;preview.perks[id]=1;
        auto now=powerStats(r),next=powerStats(preview);
        detail=FString(lang(TEXT("Power   •   Base damage  "),TEXT("Pouvoir   •   Dégâts de base  ")))+measure(now.damage)+TEXT(" → ")+measure(next.damage)
            +lang(TEXT("     Cooldown  "),TEXT("     Recharge  "))+measure(now.delay)+TEXT(" → ")+measure(next.delay)+TEXT(" s     ")+shiftKey()+TEXT("   ")+measure(techniqueDelay(r))+TEXT(" → ")+measure(techniqueDelay(preview))+TEXT(" s");
        if(trigger.IsEmpty())trigger=lang(TEXT("Power upgrades also increase power damage and shorten both cooldowns. The bonus does not affect weapon damage."),TEXT("Ces choix augmentent aussi les dégâts du pouvoir et réduisent les deux recharges. Les dégâts de l’arme restent identiques."));
    }else if(id==22||id==44||id==48||id==50){
        detail=lang(TEXT("Shield   •   Absorbs damage up to a total of 60. Later Survival waves pierce part of it."),TEXT("Bouclier   •   Absorbe les dégâts jusqu’à 60 points. En Survie, les vagues avancées le percent en partie."));
        if(trigger.IsEmpty())trigger=lang(TEXT("Invulnerability avoids the entire hit, including the portion that pierces shields."),TEXT("L’invulnérabilité évite tout le coup, y compris la part qui traverse le bouclier."));
    }else if(id<15||id==53||id==55){
        detail=FString(lang(TEXT("Current weapon   •   Attacks/s   "),TEXT("Arme actuelle   •   Attaques/s   ")))+measure(attackRate(r))
            +lang(TEXT("     Auto crit   "),TEXT("     Critique auto   "))+measure(100*critChance(r,false))+TEXT("%")
            +lang(TEXT("     Manual crit   "),TEXT("     Critique manuel   "))+measure(100*critChance(r,true))+TEXT("%");
        trigger=id==9?lang(TEXT("Mark increases incoming damage by 50% for 3 s on projectile hits or 2.4 s on melee hits."),TEXT("La marque augmente les dégâts reçus de 50 % pendant 3 s par tir ou 2,4 s en mêlée.")):
            lang(TEXT("Weapon bonuses apply to your attacks. A critical shot deals 2.1× base damage before gear bonuses."),TEXT("Les bonus d’arme affectent vos attaques. Un tir critique inflige 2,1 fois les dégâts de base avant équipement."));
    }else if(id<25){
        detail=lang(TEXT("Dodge   •   Move in your chosen direction and avoid damage for 0.34 s, or 0.52 s with the extended dodge."),TEXT("Esquive   •   Avancez dans la direction choisie et évitez les coups 0,34 s ou 0,52 s avec l’esquive prolongée."));
        trigger=lang(TEXT("Dodge and Shift have separate cooldowns. You can use one while the other recharges."),TEXT("L’esquive et Maj ont des recharges distinctes. Vous pouvez utiliser l’une pendant la recharge de l’autre."));
    }else if(id==58){
        detail=lang(TEXT("Once per run   •   Restore 80% of max HP and gain 3 s of invulnerability."),TEXT("Une fois par partie   •   Retrouvez 80 % de vos PV et gagnez 3 s d’invulnérabilité."));
        trigger=lang(TEXT("A lethal hit clears projectiles and triggers a 150-damage shockwave within 10 m."),TEXT("Un coup fatal efface les tirs et déclenche une onde de 150 dégâts sur 10 m."));
    }else if(id==43||id==41||id==42){
        detail=lang(TEXT("Taking a hit   •   Shielded hits count. Dodging through an attack does not."),TEXT("Coup reçu   •   Un coup bloqué par le bouclier compte. Un coup esquivé ne compte pas."));
        trigger=id==43?lang(TEXT("Haste adds 65% attack speed for 3 s. Repeated hits refresh the duration."),TEXT("La hâte ajoute 65 % de cadence pendant 3 s. Un nouveau coup renouvelle la durée.")):
            id==42?lang(TEXT("The shockwave deals 38 base damage within 6 m and pushes ordinary enemies back."),TEXT("L’onde inflige 38 dégâts de base sur 6 m et repousse les ennemis ordinaires.")):
            lang(TEXT("Every 10 kills in a streak, your dodge becomes available immediately."),TEXT("Chaque série de 10 éliminations réarme immédiatement votre esquive."));
    }else{
        detail=FString(lang(TEXT("This battle   •   Max HP   "),TEXT("Ce combat   •   PV max   ")))+num(FMath::CeilToInt(r.maxHp))
            +lang(TEXT("     Shield   "),TEXT("     Bouclier   "))+num(FMath::CeilToInt(r.shield))+TEXT(" / 60");
        trigger=lang(TEXT("This choice belongs to your hero and lasts for the current run. Each ally chooses separately."),TEXT("Ce choix s’applique à votre héros pour la partie en cours. Chaque allié choisit séparément."));
    }
    tablet(143,594,1314,157,opacity(ink,.96f),brass);
    diamond(173,623,6,flag);
    label(fr(card),193,623,24,amber,0,773);
    label(state,1422,623,23,flag,1,404);
    box(173,648,1254,1,opacity(brass,.65f));
    label(trigger,174,679,23,pearl,0,1250);
    label(detail,174,717,21,jade,0,1250);
}
