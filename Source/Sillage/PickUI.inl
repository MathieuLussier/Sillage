int preview()const{return u.lobby.playing?u.lobby.chosen:u.previewCard;}
bool confirmed()const{return u.lobby.playing&&(u.lobby.answered&(1<<u.lobby.seat))!=0;}
void previewChoice(int slot){
    request(Action::PreviewCard,preview()==slot?-1:slot);
}
// The value line carries the variable amount. Keep the effect valid for every rank.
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
    using namespace flight;
    if(id==DeepReserve&&r.shield>=55)return lang(TEXT("Make room for your next Shield gain."),TEXT("Gagnez de la place pour le prochain bouclier."));
    if(id==QuickReprieve&&r.pilot==8)return lang(TEXT("Skeleton kills count once."),TEXT("Une victime de squelette compte une fois."));
    if(!classArt(id))return {};
    const int a=id-NPerks;
    if(r.hollow()&&a==0)return lang(TEXT("Hollow Reliquary adds a burst on pickup."),TEXT("Reliquaire creux ajoute une explosion à la collecte."));
    if(r.hollow()&&a==1)return lang(TEXT("Your bone explosions now grant Shield."),TEXT("Vos explosions d’os donnent du bouclier."));
    if(r.pilot==2&&design(r.gear.pieces[1])==3&&a==3)return lang(TEXT("The Far Eye marks beyond 7 m."),TEXT("L’Œil lointain marque au-delà de 7 m."));
    if(r.pilot==7&&a==4&&design(r.gear.pieces[0])==3)return lang(TEXT("Gravecall heals on bleed ticks."),TEXT("Appel des tombes soigne à chaque pulsation."));
    if(r.pilot==0&&a==3&&r.art(0))return lang(TEXT("Mirrorsteel parries also charge your blade."),TEXT("Les parades d’Acier miroir chargent la lame."));
    if(r.pilot==8&&a<2&&r.art(1-a))return lang(TEXT("Collect or detonate each bone once."),TEXT("Chaque os sert une fois, collecte ou explosion."));
    if(r.pilot==2&&(a==3||a==5)&&!r.art(4))
        return lang(TEXT("Your volley marks for 1.45 s."),TEXT("Votre volée marque pendant 1,45 s."));
    if(r.pilot==2&&(a==4||a==5)&&r.art(9-a))
        return lang(TEXT("The marking shot gets the bonus."),TEXT("La flèche qui marque gagne le bonus."));
    if(wideFen(r.act)){
        if(r.pilot==0&&a==1)return lang(TEXT("One parry per blade, even behind you."),TEXT("Une parade par lame, même dans votre dos."));
        if(r.pilot==1&&a==0)return lang(TEXT("Shift marks targets for your next swing."),TEXT("Maj prépare la cible de votre prochaine frappe."));
        if(r.pilot==2&&a==2)return lang(TEXT("Mark a runner to move the trap."),TEXT("Marquez un fuyard pour déplacer le piège."));
        if(r.pilot==3&&a==2)return lang(TEXT("Leave enemies at both ends of your blink."),TEXT("Laissez des cibles aux deux bouts du saut."));
        if(r.pilot==4&&a==7)return lang(TEXT("Dodge to a wounded ally from your halo."),TEXT("Du halo, esquivez vers un allié blessé."));
        if(r.pilot==5&&a==1)return lang(TEXT("Dodge toward your rival to keep the streak."),TEXT("Esquivez vers le rival pour garder vos cumuls."));
        if(r.pilot==6&&(a==0||a==3))return lang(TEXT("Shift breaks crystals before hitting foes."),TEXT("Maj brise les cristaux avant de frapper."));
        if(r.pilot==7&&a==4)return lang(TEXT("Only a marked victim passes on wounds."),TEXT("Seule une victime marquée transmet ses plaies."));
        if(r.pilot==8&&(a==0||a==1))return lang(TEXT("Sacrifice leaves fresh bones after Shift."),TEXT("Le sacrifice laisse des os après Maj."));
    }
    const int other=linkedOwned(r,a);
    if(other>=0)return FString(lang(TEXT("Pairs with "),TEXT("Se combine avec ")))+fr(Arts[r.pilot][other].card.name);
    return {};
}
FString rankEffect(int id,bool upgrading=false)const{
    if(id>=flight::ArtEnd)return fr(cardInfo(id).desc);
    if(flight::classArt(id)){
        const auto& art=flight::Arts[r.pilot][id-flight::NPerks];
        int rank=FMath::Clamp(r.stack(id)+int(upgrading||u.page==Page::Draft),1,3);
        FString effect=fr(art.card.desc).Replace(TEXT("{n}"),*num(art.amount[rank-1]));
        if(!u.compareHand||!upgrading){
            if(r.pilot==5&&id==flight::NPerks+1)effect+=lang(TEXT(" Within 7 m, each spent stack deals 25 damage in 4 m and marks for 3 s."),TEXT(" À 7 m du rival, 25 dégâts par cumul et Marque 3 s sur 4 m."));
            if(r.pilot==8&&id==flight::NPerks+1)effect+=lang(TEXT(" With no servants, recover 1 s of power cooldown per bone, up to 2 s."),TEXT(" Sans serviteur, récupérez 1 s de recharge du pouvoir par os, maximum 2 s."));
        }
        return effect;
    }
    switch(id){
    case 0:return lang(TEXT("Extra shots fan out at 65% damage."),TEXT("Les tirs latéraux infligent 65 % des dégâts."));
    case 2:return lang(TEXT("Shots pass through more enemies."),TEXT("Vos tirs traversent davantage d’ennemis."));
    case 4:return lang(TEXT("Your shots turn toward nearby enemies. Higher ranks turn faster."),TEXT("Vos tirs suivent les ennemis proches. Les rangs supérieurs accélèrent les virages."));
    case 5:return r.pilot==4?
        lang(TEXT("Your weapon and halo inflict Burn for 6 s. The damage multiplier applies to all your Burns."),TEXT("Votre arme et votre halo embrasent 6 s. Le multiplicateur renforce toutes vos brûlures.")):
        lang(TEXT("Weapon hits inflict Burn for 3 s. The damage multiplier applies to all your Burns."),TEXT("Vos attaques embrasent 3 s. Le multiplicateur renforce toutes vos brûlures."));
    case 6:return lang(TEXT("Weapon hits apply Chill. Slows ordinary foes by 66% and bosses by 32%."),TEXT("Vos attaques appliquent Givre. Ralentit les ennemis de 66 % et les boss de 32 %."));
    case 7:return lang(TEXT("Weapon crits chain lightning to nearby foes for 21 damage per strike."),TEXT("Les critiques de l’arme propagent la foudre. Chaque éclair inflige 21 dégâts."));
    case 8:return lang(TEXT("Auto-attack multiplies your base critical chance."),TEXT("Multipliez vos chances de critique en tir automatique."));
    case 9:return lang(TEXT("Critical hits apply Mark. Everyone deals 50% more damage to the marked enemy."),TEXT("Les coups critiques appliquent Marque. Tous les héros infligent 50 % de plus à la cible."));
    case 10:return lang(TEXT("Increase both the speed and lifetime of your shots."),TEXT("Vos tirs vont plus vite et restent en vol plus longtemps."));
    case 11:return lang(TEXT("Your first weapon hit on each enemy deals bonus damage. Allies cannot spend it."),TEXT("Votre premier coup d’arme sur chaque ennemi est renforcé, même après un allié."));
    case 12:return lang(TEXT("Shots finish off ordinary enemies below the health threshold."),TEXT("Vos tirs achèvent les ennemis ordinaires sous ce seuil de vie."));
    case 13:return lang(TEXT("Your projectiles grow larger and hit harder."),TEXT("Vos projectiles grossissent et frappent plus fort."));
    case 14:return lang(TEXT("Each projectile hit can deal 13 extra damage within 2.4 m."),TEXT("Chaque impact de tir peut infliger 13 dégâts supplémentaires sur 2,4 m."));
    case 15:return lang(TEXT("Dodging fires arrows in all directions for 24 damage each."),TEXT("L’esquive libère des flèches dans toutes les directions. Chacune inflige 24 dégâts."));
    case 16:return lang(TEXT("Deal damage on contact while dodging through enemies."),TEXT("Blessez les ennemis que vous traversez pendant l’esquive."));
    case 17:return lang(TEXT("Inflict Burn for 4 s around your starting point when you dodge."),TEXT("À l’esquive, embrasez les ennemis autour du point de départ pendant 4 s."));
    case 18:return lang(TEXT("At the end of a dodge, deal 12 damage and apply Chill for 2 s."),TEXT("À la fin de l’esquive, infligez 12 dégâts et givrez pendant 2 s."));
    case 19:return lang(TEXT("Dodge into enemy shots to reflect them with multiplied damage."),TEXT("Esquivez à travers les tirs ennemis pour les renvoyer en multipliant leurs dégâts."));
    case 20:return lang(TEXT("Dodge again sooner."),TEXT("Votre esquive se recharge plus vite."));
    case 21:return lang(TEXT("Dodge farther and stay invulnerable longer."),TEXT("L’esquive porte plus loin et prolonge votre invulnérabilité."));
    case 22:return lang(TEXT("Dodging restores your shield."),TEXT("L’esquive recharge votre bouclier."));
    case 23:return lang(TEXT("Attack 65% faster after you dodge."),TEXT("Après une esquive, attaquez 65 % plus vite."));
    case 24:return lang(TEXT("Each dodge shortens your power’s remaining cooldown."),TEXT("Chaque esquive réduit le temps de recharge restant du pouvoir."));
    case 25:return r.pilot==8?
        lang(TEXT("Skeletons reach farther and their explosions cover a larger area."),TEXT("Augmentez la portée des squelettes et le rayon de leurs explosions.")):
        lang(TEXT("Your power covers a wider area."),TEXT("Votre pouvoir couvre une zone plus large."));
    case 26:return fr(flight::Powers[r.pilot].name)+lang(TEXT(" now restores HP on the first hit against each of up to 5 different enemies per cast."),TEXT(" vous rend des PV au premier impact sur chaque cible, jusqu’à 5 ennemis par lancement."));
    case 27:return lang(TEXT("Your power recharges faster."),TEXT("Votre pouvoir se recharge plus vite."));
    case 28:return lang(TEXT("Hit this many enemies with one power to reset dodge."),TEXT("Touchez ce nombre d’ennemis en un seul pouvoir pour réarmer l’esquive."));
    case 29:return lang(TEXT("Each shot intercepted by your power explodes within 2.3 m."),TEXT("Chaque tir intercepté par votre pouvoir explose sur 2,3 m."));
    case 30:return lang(TEXT("Casting your power starts a lightning chain for 42 damage per strike."),TEXT("Votre pouvoir déclenche une chaîne d’éclairs de 42 dégâts chacun."));
    case 31:return lang(TEXT("Power hits apply Chill for 3 s and Mark for the duration shown."),TEXT("Les impacts de votre pouvoir appliquent Givre pendant 3 s et Marque pour la durée indiquée."));
    case 32:return lang(TEXT("Casting your power grants a shield."),TEXT("Lancer un pouvoir vous donne du bouclier."));
    case 33:return lang(TEXT("Your power hits harder against enemies below half health."),TEXT("Votre pouvoir frappe plus fort les ennemis sous la moitié de leur vie."));
    case 34:return lang(TEXT("Casting your power slows enemies."),TEXT("Lancer un pouvoir ralentit les ennemis."));
    case 35:return lang(TEXT("Kill a burning enemy to trigger a blast within 2.3 m."),TEXT("Achevez une cible en feu pour déclencher une explosion sur 2,3 m."));
    case 36:return lang(TEXT("Kill a chilled enemy to release arrows for 12 damage each."),TEXT("Achevez un ennemi givré pour libérer des flèches de 12 dégâts chacune."));
    case 37:return lang(TEXT("Multiply shot and melee damage against enemies with both Burn and Chill."),TEXT("Multipliez les dégâts de tir et de mêlée contre les cibles en feu et givrées."));
    case 38:return lang(TEXT("Your lightning inflicts Burn for 3 s and applies Mark."),TEXT("Vos éclairs embrasent pendant 3 s et appliquent Marque."));
    case 39:return lang(TEXT("Multiply your own Burn damage against enemies marked by any hero."),TEXT("Multipliez les dégâts de vos brûlures sur les cibles marquées par vous ou un allié."));
    case 40:return lang(TEXT("Every eighth kill releases homing shots for 26 damage each."),TEXT("Une élimination sur huit libère des tirs guidés de 26 dégâts chacun."));
    case 41:return lang(TEXT("Defeat enemies without taking damage to reset dodge."),TEXT("Enchaînez les éliminations sans subir de dégâts pour réarmer l’esquive."));
    case 42:return lang(TEXT("Taking a hit releases a shockwave within 6 m."),TEXT("Un coup reçu libère une onde de choc sur 6 m."));
    case 43:return lang(TEXT("After taking damage, attack 65% faster."),TEXT("Après avoir subi des dégâts, attaquez 65 % plus vite."));
    case 44:return lang(TEXT("Killing an elite restores HP and 3 shield. Cooldown 4 s."),TEXT("Tuer une élite rend des PV et 3 de bouclier. Délai de 4 s."));
    case 45:return lang(TEXT("Each second your aura damages and burns nearby enemies."),TEXT("Chaque seconde, votre aura blesse et embrase les ennemis proches."));
    case 46:return lang(TEXT("Recover HP every second while below 35% of your maximum HP."),TEXT("Sous 35 % de vos PV maximum, récupérez des PV chaque seconde."));
    case 47:return lang(TEXT("Raise your maximum HP and heal fully."),TEXT("Augmentez vos PV maximum et retrouvez toute votre vie."));
    case 48:return lang(TEXT("Each shrine you collect grants shield and deals 85 damage within 8 m."),TEXT("Chaque autel collecté donne du bouclier et inflige 85 dégâts sur 8 m."));
    case 49:return lang(TEXT("Collect shrines from farther away. Each restores 15 HP instead of 9."),TEXT("Collectez les autels à distance. Chacun rend 15 PV au lieu de 9."));
    case 50:return lang(TEXT("When a beacon lights, gain shield."),TEXT("À chaque relais allumé, gagnez du bouclier."));
    case 51:return lang(TEXT("Within 3.5 m of the edge, move 22% faster and gain attack speed."),TEXT("À moins de 3,5 m du bord, courez 22 % plus vite et gagnez en cadence."));
    case 52:return lang(TEXT("Stand still to attack faster."),TEXT("Restez immobile pour attaquer plus vite."));
    case 53:return lang(TEXT("Below this health threshold, every attack is a critical hit."),TEXT("Sous ce seuil de vie, chaque attaque est critique."));
    case 54:return lang(TEXT("Restore HP now and each time you choose a shared upgrade or class art."),TEXT("Récupérez des PV maintenant et à chaque choix d’amélioration commune ou d’art de classe."));
    case 55:return lang(TEXT("Each volley launches homing spirits for 9 damage each."),TEXT("Chaque salve lance des esprits guidés de 9 dégâts chacun."));
    case 56:return lang(TEXT("After this many casts, use your power again as soon as it ends."),TEXT("Après ce nombre de lancers, votre pouvoir est utilisable dès la fin de son effet."));
    case 57:return lang(TEXT("Each dodge starts a lightning chain for 50 damage per strike."),TEXT("À l’esquive, lancez une chaîne d’éclairs de 50 dégâts chacun."));
    case 58:return lang(TEXT("On a lethal hit, spend one charge to revive at 80% HP and clear all shots."),TEXT("Un coup fatal consomme une charge pour vous ranimer à 80 % de PV et effacer les tirs."));
    case 59:return lang(TEXT("Every second a blast hits within 3 m of the enemy with the highest max HP."),TEXT("Chaque seconde, une explosion frappe sur 3 m autour de l’ennemi ayant le plus de PV maximum."));
    default:return fr(flight::Perks[id].desc);
    }
}
FString rankLine(int id,int rank,bool next)const{
    if(id>=flight::ArtEnd)return lang(TEXT("Once per run"),TEXT("Une fois par partie"));
    if(flight::classArt(id)){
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
        lang(TEXT("Homing strength"),TEXT("Guidage")),
        lang(TEXT("Burn damage %"),TEXT("Dégâts de feu %")),
        lang(TEXT("Chill (s)"),TEXT("Givre (s)")),
        lang(TEXT("Lightning targets"),TEXT("Cibles foudroyées")),
        lang(TEXT("Auto crit ×"),TEXT("Crit. auto ×")),
        lang(TEXT("Mark (s)"),TEXT("Marque (s)")),
        lang(TEXT("Speed and lifetime %"),TEXT("Vitesse et durée %")),
        lang(TEXT("Opening bonus %"),TEXT("Bonus initial %")),
        lang(TEXT("Execute below %"),TEXT("Exécution sous %")),
        lang(TEXT("Damage bonus %"),TEXT("Dégâts bonus %")),
        lang(TEXT("Shock chance %"),TEXT("Chance d’onde %")),
        lang(TEXT("Arrows"),TEXT("Flèches")),
        lang(TEXT("Collision damage"),TEXT("Dégâts de choc")),
        lang(TEXT("Burn radius (m)"),TEXT("Rayon de feu (m)")),
        lang(TEXT("Chill radius (m)"),TEXT("Rayon de givre (m)")),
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
FString namedAction(FString description){
    const auto skill=fr(flight::Skills[r.pilot].name);
    const auto power=fr(flight::Powers[r.pilot].name);
    if(description.Contains(TEXT("Shift"))||description.Contains(TEXT("Maj"))){
        description.ReplaceInline(TEXT("Press Shift"),*FString(FString(TEXT("Use "))+skill),ESearchCase::CaseSensitive);
        description.ReplaceInline(TEXT("Appuyez sur Maj"),*FString(FString(TEXT("Utilisez "))+skill),ESearchCase::CaseSensitive);
    }
    description.ReplaceInline(TEXT("Shift"),*skill,ESearchCase::CaseSensitive);
    description.ReplaceInline(TEXT("Maj"),*skill,ESearchCase::CaseSensitive);
    for(const auto* term:{TEXT("Right click"),TEXT("right click"),TEXT("Clic droit"),TEXT("clic droit")})
        description.ReplaceInline(term,*power,ESearchCase::CaseSensitive);
    return description;
}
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
    const int count=r.choice[0]==r.choice[1]?1:r.choice[0]==r.choice[2]?2:3;
    const bool passive=r.gift==flight::Attunement;
    const bool regular=r.gift==flight::Normal&&!flight::overdrive(r);
    const auto source=flight::discovery(r.act);
    const int waiting=flight::threeBits(flight::outstanding(r.act));
    const int levels=FMath::Max(1,r.level-r.act.offered+1+waiting);
    const TCHAR* origin=source==flight::Discovery::Tale?lang(TEXT("Side quest"),TEXT("Quête annexe")):
        source==flight::Discovery::Vault?lang(TEXT("Dungeon"),TEXT("Donjon")):
        source==flight::Discovery::Hunt?lang(TEXT("Mini-boss"),TEXT("Mini-boss")):nullptr;
    const float elapsed=u.time-u.offerAt;
    const float left=1266+x0,cy=707+y0,base=cy+59;
    const bool tab=tabFree()&&u.key==EKeys::Tab;
    if(tab){
        if(u.pickOpen&&u.compareHand)u.compareHand=false;
        else{u.pickOpen=true;u.compareHand=true;}
        u.sound=1;return;
    }
    const bool newRoll=flight::redrawn(r.act)&&u.redrawToken==flight::handNumber(r.act);
    if(elapsed<3.4f){
        const float alpha=1-FMath::SmoothStep(2.8f,3.4f,elapsed);
        const float y=(u.time-u.completionAt<3.35f?140.f:105.f)-14*(1-FMath::SmoothStep(0.f,.28f,elapsed));
        tablet(555,y-31,490,62,opacity(ink,.94f*alpha),opacity(gilding,alpha));
        for(float x:{578.f,1022.f})star(x,y,13,opacity(gilding,alpha));
        if(newRoll){
            label(lang(TEXT("Two new choices"),TEXT("Deux nouveaux choix")),800,y,27,opacity(jade,alpha),.5f,417);
        }else if(origin){
            label(FString(origin)+lang(TEXT("   /   Bonus skill"),TEXT("   /   Compétence bonus")),800,y,27,opacity(jade,alpha),.5f,417);
        }else label(levels==1?FString(lang(TEXT("LEVEL "),TEXT("NIVEAU ")))+num(r.act.offered)+lang(TEXT("   /   New choice"),TEXT("   /   Nouveau choix")):
            num(levels)+lang(TEXT(" upgrades ready"),TEXT(" choix en attente")),800,y,27,opacity(gilding,alpha),.5f,417);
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
        label((tabFree()?FString(TEXT("Tab   ")):FString())+
            (origin?origin:lang(TEXT("Show upgrades"),TEXT("Voir les améliorations")))+TEXT("  (")+num(levels)+TEXT(")"),left+155,base+20,21,gilding,.5f,284);
        if(u.pickHover&&click){u.pickOpen=true;u.compareHand=true;}
        return;
    }
    int picked=preview(),hover=-1;
    const bool valid=picked>=0&&picked<count;
    for(int i=0;i<count;++i){
        const float cx=left+155+(i-(count-1)*.5f)*107;
        const bool hot=FMath::Square(mx-cx)+FMath::Square(my-cy)<=48*48||over(cx-15,cy+35,30,20);
        if(hot)hover=i;
        const int id=r.choice[i];
        const auto& card=passive?flight::Pilots[r.pilot]:flight::offering(r,i);
        const int bits=passive?terms(passiveEffect(id)):regular?cardTerms(id):terms(fr(card.desc));
        const int sign=bits&-bits;
        const bool art=regular&&flight::classArt(id);
        const auto tone=art?gilding:sign?runeTone(sign):i==0?hex(0xe4acff):i==1?hex(0x89ddff):gilding;
        const bool chosen=i==picked;
        const auto border=chosen?jade:hot?pearl:rarityColor(flight::powerRarity(r.gift,id));
        disc(cx,cy,47,chosen?azure:art?hex(0x37281e):ink);
        ring(cx,cy,46,border,48,0,chosen?3:1.6f);
        ring(cx,cy,40,opacity(chosen?jade:tone,hot||chosen?.94f:.52f),48,0,1.3f);
        // A hero's weapon always identifies their art, even if its first
        // translated keyword is a common effect like a shield or a dash.
        if(art){
            const int artId=id-flight::NPerks;
            if(artId<6)weapon(cx,cy-2,24,r.pilot,tone);
            else skillPortrait(cx,cy-2,(artId-6)/2,r.pilot,tone,true);
            if(artId%2)ring(cx,cy-2,30,opacity(tone,.67f),6,.15f,1.4f);
            for(int side:{-1,1})diamond(cx+side*40,cy,5,gilding);
        }else if(sign)runeIcon(sign,cx,cy-2,1.73f);
        else emblem(cx,cy-2,27,regular?id:100+(passive?id:r.pilot*4+id),tone);
        if(regular){
            const int rank=r.stack(id)+1;
            for(int j=0;j<rank;++j){
                const float x=cx+(j-(rank-1)*.5f)*12;
                diamond(x,cy-39,6,ink);
                diamond(x,cy-39,4,chosen?jade:tone);
            }
        }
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
    box(left+8,base+7,48,26,later?jade:brass);
    label(lang(TEXT("Esc"),TEXT("Échap")),left+32,base+20,16,ink,.5f,43);
    label(lang(TEXT("Hide"),TEXT("Masquer")),left+93,base+20,18,pearl,.5f,62);
    tablet(left+136,base,174,40,valid?(ok?pearl:jade):deep,valid?jade:steel);
    box(left+145,base+7,62,26,valid?ink:steel);
    label(lang(TEXT("Enter"),TEXT("Entrée")),left+176,base+20,17,valid?jade:pearl,.5f,56);
    label(lang(TEXT("Confirm"),TEXT("Confirmer")),left+256,base+20,19,valid?ink:fog,.5f,88);
    if(levels>1){
        disc(left-27,base+20,20,ink);
        label(FString(TEXT("+"))+num(levels-1),left-27,base+20,19,gilding,.5f,36);
    }
    if(hover>=0)u.inspectChoice=hover;
    int detail=hover>=0?hover:valid?picked:over(left-265,cy-375,575,338)&&u.inspectChoice<count?u.inspectChoice:-1;
    if(u.compareHand&&(regular||passive||r.gift==flight::Calling||r.gift==flight::Evolution)){
        // Explicit comparison stays in the side column. The centre, dodge,
        // ability keys and the per-seat confirm button all remain available.
        constexpr float widthPanel=529.f;
        const float right=left+310,tx=right-widthPanel;
        for(int i=0;i<count;++i){
            const int id=r.choice[i];
            const auto& card=flight::offering(r,i);
            const float ty=cy-60-(count-i)*146;
            const bool hot=over(tx,ty,widthPanel,140);
            if(hot){hover=i;u.pickHover=true;}
            const auto tone=picked==i?jade:hot||hover==i?pearl:rarityColor(flight::powerRarity(r.gift,id));
            tablet(tx,ty,widthPanel,140,picked==i?opacity(azure,.99f):opacity(ink,.975f),tone);
            label(num(i+1)+TEXT("    ")+(passive?passiveName(id):fr(card.name)),tx+19,ty+28,26,picked==i?jade:gilding,0,368);
            if(!regular){
                const auto tier=flight::powerRarity(r.gift,id);
                const auto kind=passive?lang(TEXT("Passive"),TEXT("Passif")):
                    r.gift==flight::Calling?lang(TEXT("Specialization"),TEXT("Spécialisation")):
                    lang(TEXT("Power evolution"),TEXT("Évolution du pouvoir"));
                label(picked==i?lang(TEXT("Selected"),TEXT("Sélection")):lang(TEXT("New"),TEXT("Nouveau")),right-21,ty+28,20,
                    picked==i?jade:rarityColor(tier),1,111);
                box(tx+20,ty+49,widthPanel-40,1,opacity(tone,.45f));
                label(FString(kind)+TEXT("   /   ")+rarity(tier),tx+20,ty+64,18,rarityColor(tier),0,widthPanel-40);
                paragraph(namedAction(passive?passiveEffect(id):fr(card.desc)),tx+20,ty+84,20,widthPanel-40,pearl,0,true);
                continue;
            }
            label(picked==i?FString(lang(TEXT("Selected"),TEXT("Sélection"))):num(r.stack(id)+1)+TEXT(" / ")+num(flight::cardCap(id)),right-21,ty+28,21,picked==i?jade:pearl,1,111);
            box(tx+20,ty+49,widthPanel-40,1,opacity(tone,.45f));
            const FString tag=FString(flight::classArt(id)?lang(TEXT("Class"),TEXT("Classe")):lang(TEXT("General"),TEXT("Général")))+TEXT("  /  ")+roleTag(id)+
                TEXT("  /  ")+rarity(flight::powerRarity(r.gift,id));
            label(tag,tx+20,ty+63,17,rarityColor(flight::powerRarity(r.gift,id)),0,222);
            label(rankLine(id,r.stack(id),true),right-18,ty+63,17,fog,1,244);
            paragraph(namedAction(rankEffect(id,true)),tx+20,ty+84,20,widthPanel-40,pearl,0,true);
        }
    }else if(detail>=0){
        const int id=r.choice[detail];
        FString name,info,sub;
        if(passive){
            name=passiveName(id);info=passiveEffect(id);
            sub=lang(TEXT("Passive   /   One of two slots"),TEXT("Passif   /   Un des deux emplacements"));
        }else{
            const auto& card=flight::offering(r,detail);
            name=fr(card.name);info=regular?rankEffect(id,true):fr(card.desc);
            sub=regular?(r.stack(id)?FString(lang(TEXT("Rank "),TEXT("Rang ")))+num(r.stack(id))+TEXT(" → "):FString(lang(TEXT("New  •  "),TEXT("Nouveau  •  "))))+num(r.stack(id)+1)+TEXT("/")+num(flight::cardCap(id))+TEXT("    •    ")+rankLine(id,r.stack(id),true):
                r.gift==flight::Calling?lang(TEXT("Specialization"),TEXT("Spécialisation")):
                r.gift==flight::Evolution?lang(TEXT("Power evolution"),TEXT("Évolution du pouvoir")):
                lang(TEXT("This run only"),TEXT("Pour cette partie"));
        }
        const bool art=regular&&flight::classArt(id);
        const auto accent=rarityColor(flight::powerRarity(r.gift,id));
        const int branch=id-flight::NPerks;
        FString family=art?(branch<4?lang(TEXT("Class art"),TEXT("Art de classe")):
            branch<6?lang(TEXT("Weapon"),TEXT("Arme")):branch<8?lang(TEXT("Dodge"),TEXT("Esquive")):
            branch<10?*fr(flight::Powers[r.pilot].name):*fr(flight::Skills[r.pilot].name)):
            regular?lang(TEXT("General upgrade"),TEXT("Amélioration générale")):
            lang(TEXT("This run only"),TEXT("Pour cette partie"));
        if(regular){
            family=FString(art?lang(TEXT("Class"),TEXT("Classe")):lang(TEXT("General"),TEXT("Général")))+TEXT("  /  ")+roleTag(id)+
                TEXT("  /  ")+rarity(flight::powerRarity(r.gift,id));
        }
        if(regular&&flight::needs(id)){
            const int missing=flight::needs(id)&~flight::elements(r);
            if(missing){
                int allies=0;
                if(u.lobby.playing)for(int i=0;i<4;++i)
                    if(i!=u.lobby.seat&&(u.lobby.mask&(1<<i)))allies|=u.lobby.party[i].pose.elements;
                family=flight::hasCardSource(r,id,allies)?
                    lang(TEXT("Ally supplies"),TEXT("Effet allié")):lang(TEXT("Still needed"),TEXT("Effet manquant"));
                for(int bit=Flame;bit<=Brand;bit*=2)if(missing&bit)family+=FString(TEXT("   /   "))+runeName(bit);
            }
        }
        if(!regular||(flight::needs(id)&~flight::elements(r)))family+=FString(TEXT("  /  "))+rarity(flight::powerRarity(r.gift,id));
        info=namedAction(info);
        constexpr float textSize=27.f, panel=568.f, fit=panel-40.f;
        TArray<FString> words;
        info.ParseIntoArrayWS(words);
        int rows=1;
        FString row;
        for(const auto& word:words){
            FString next=row.IsEmpty()?word:row+TEXT(" ")+word;
            if(!row.IsEmpty()&&width(next,textSize)>fit){++rows;row=word;}
            else row=next;
        }
        const FString synergy=regular?cardLink(id):FString();
        const float h=168+(rows-1)*textSize*1.22f+(synergy.IsEmpty()?0:38);
        const float tx=left+310-panel,ty=cy-57-h;
        tablet(tx,ty,panel,h,opacity(ink,.98f),accent);
        fade(tx+12,ty+9,panel-24,57,opacity(accent,.11f),opacity(accent,0),true);
        diamond(tx+22,ty+23,4,accent);
        label(family,tx+34,ty+23,19,accent,0,290);
        label(detail==picked?FString(lang(TEXT("Selected"),TEXT("Sélection"))):TEXT("[")+num(detail+1)+TEXT("]"),
            tx+panel-20,ty+23,19,detail==picked?jade:fog,1,97);
        label(name,tx+20,ty+54,31,pearl,0,fit);
        box(tx+20,ty+75,fit,1,opacity(accent,.45f));
        label(sub,tx+20,ty+95,20,accent,0,fit);
        paragraph(info,tx+20,ty+130,textSize,fit,pearl,0,true);
        if(over(tx,ty,panel,h)){
            u.pickHover=true;
            if(wordFocus){
                tipBits=wordFocus;tipName=runeName(wordFocus);tipX=tx+panel*.5f;tipY=ty+h*.5f;tipRun=&r;
            }
        }
        if(!synergy.IsEmpty()){
            box(tx+19,ty+h-43,fit,1,opacity(jade,.52f));
            diamond(tx+25,ty+h-23,5,jade);
            label(synergy,tx+41,ty+h-23,19,jade,0,fit-22);
        }
    }
    if(regular&&valid&&!flight::redrawn(r.act)){
        int partySources=0;
        if(u.lobby.playing)for(int i=0;i<4;++i)
            if(i!=u.lobby.seat&&(u.lobby.mask&(1<<i)))partySources|=u.lobby.party[i].pose.elements;
        if(flight::canRedraw(r,partySources)){
            const float x=left-246,y=cy-48;
            const bool hot=over(x,y,232,68);
            u.pickHover|=hot;
            tablet(x,y,232,68,opacity(ink,.97f),hot?jade:brass);
            const FString hint=FString(lang(TEXT("Keep "),TEXT("Garder ")))+num(picked+1)+
                lang(TEXT(" • Redraw two"),TEXT(" • Relancer 2"));
            label(hint,x+116,y+21,21,hot?jade:gilding,.5f,210);
            bool freeKey=true;
            for(int i=0;i<BindCount;++i)if(s.key(i)==EKeys::R)freeKey=false;
            label((freeKey?FString(TEXT("[R]  ")):FString())+lang(TEXT("Once per run"),TEXT("Une fois par partie")),
                x+116,y+47,17,pearl,.5f,211);
            if((hot&&click&&elapsed>.16f)||(freeKey&&u.key==EKeys::R)){
                u.redrawToken=flight::handNumber(r.act)+1;
                request(Action::Choose,3+picked);return;
            }
        }
    }
    if(later&&click){u.pickOpen=false;return;}
    if(selecting||(click&&hover>=0&&elapsed>.16f))previewChoice(selecting?key:hover);
    else if(valid&&((ok&&click)||(!bound&&u.key==EKeys::Enter)))request(Action::Choose,picked);
}
// Timed Act I decisions reuse the large card layout. The hand stays
// visible after confirmation until the host seals the entire group.
void councilDraft(){
    auto& c=u.lobby;
    const auto origin=flight::discovery(r.act);
    const bool early=origin!=flight::Discovery::None;
    const bool passive=r.gift==flight::Attunement;
    const bool regular=r.gift==flight::Normal&&!flight::overdrive(r);
    const int count=r.choice[0]==r.choice[1]?1:r.choice[0]==r.choice[2]?2:3;
    const int picked=preview();
    const bool valid=picked>=0&&picked<count;
    const bool done=confirmed();
    const bool enabled=!c.stale&&c.secondsLeft>0;
    const float elapsed=u.time-u.offerAt;
    box(-x0,-y0,1600+2*x0,900+2*y0,opacity(ink,.84f));
    fade(-x0,0,1600+2*x0,900,opacity(ink,.05f),opacity(ink,.65f),true);
    const auto kind=passive?lang(TEXT("Passive"),TEXT("Passif")):r.gift==flight::Calling?
        lang(TEXT("Specialization"),TEXT("Spécialisation")):lang(TEXT("Power evolution"),TEXT("Évolution du pouvoir"));
    const auto source=origin==flight::Discovery::Hunt?lang(TEXT("Mini-boss"),TEXT("Mini-boss")):
        origin==flight::Discovery::Vault?lang(TEXT("Dungeon"),TEXT("Donjon")):lang(TEXT("Side quest"),TEXT("Quête annexe"));
    const auto headline=early?FString(source)+lang(TEXT("   •   Bonus first"),TEXT("   •   Bonus en premier")):
        SKY_TEXT("NIVEAU  ")+num(r.act.offered);
    label(headline,800,28,23,gilding,.5f,430);
    title(early?lang(TEXT("Choose your bonus"),TEXT("Choisissez votre bonus")):
        regular?SKY_TEXT("Choisissez un sort"):FString(kind),800,82,51,pearl,.5f,963);
    label(lang(TEXT("Combat paused"),TEXT("Combat en pause")),1395,55,21,jade,.5f,259);
    label(c.stale?FString(lang(TEXT("Reconnecting…"),TEXT("Reconnexion…"))):num(c.secondsLeft)+TEXT(" s"),1395,88,28,c.secondsLeft<=8?ember:pearl,.5f,250);
    const int hotkey=digit(u.key);
    auto left=[&](int slot){return 108.f+(3-count)*235.f+slot*470.f;};
    if(dx||dy)focus((u.focus+count+dx+dy)%count);
    if(hotkey>0&&hotkey<=count)focus(hotkey-1);
    else if((moved||age==0)&&!dx&&!dy){
        for(int i=0;i<count;++i)if(over(left(i),132,444,443))focus(i);
    }
    if(valid&&done&&!moved&&!dx&&!dy&&hotkey<1&&!over(108,130,1384,450))focus(picked);
    const int active=FMath::Clamp(int(u.focus),0,count-1);
    for(int i=0;i<count;++i){
        const int id=r.choice[i],tier=flight::powerRarity(r.gift,id);
        const bool chosen=picked==i,hot=i==active,art=regular&&flight::classArt(id);
        const auto& item=flight::offering(r,i);
        const auto name=passive?passiveName(id):fr(item.name);
        const auto info=namedAction(passive?passiveEffect(id):regular?rankEffect(id,true):fr(item.desc));
        const auto tone=rarityColor(tier);
        const auto edge=chosen?jade:hot?gilding:brass;
        const float x=left(i),cx=x+222,y=142-(hot||chosen?9.f:0.f)+10*FMath::Exp(-age*16);
        tablet(x,y,444,433,chosen?hex(0x183943):opacity(ink,.97f),edge);
        if(hot||chosen){
            trim(x+5,y+5,434,423,edge,29);
            box(x+22,y+3,400,chosen?4:2,edge);
            fade(x+8,y+8,428,210,opacity(edge,.1f),opacity(edge,0),true);
        }
        diamond(cx,y+433,5,edge);
        diamond(x+43,y+46,20,opacity(edge,.2f));label(num(i+1),x+43,y+46,23,pearl,.5f);
        label(regular?(art?FString(lang(TEXT("Class art"),TEXT("Art de classe"))):roleTag(id)):FString(kind),
            x+417,y+31,19,gilding,1,134);
        label(FString(rarity(tier)).ToUpper(),x+417,y+55,17,tone,1,121);
        const int bits=regular?cardTerms(id):terms(info);
        int k=0;
        for(int t=1;t<=LastRune&&k<4;t*=2)if(bits&t){
            const float tx=x+405-26*k++;
            runeIcon(t,tx,y+82,.82f);
            if(over(tx-12,y+68,24,28))wordFocus=t;
        }
        ring(cx,y+68,48,art?gilding:opacity(tone,.7f),art?6:36,0,1.7f);
        ring(cx,y+68,43,opacity(tone,.4f),24,0,1);
        if(art||(!regular&&!passive))weapon(cx,y+68,33,r.pilot,gilding);
        else if(passive&&bits)runeIcon(bits&-bits,cx,y+68,2.f);
        else emblem(cx,y+68,39,passive?100+id:id,chosen?gilding:tone);
        const int rank=regular?r.stack(id):0;
        const auto lineRank=regular?(rank?num(rank)+TEXT(" → "):FString())+num(rank+1)+TEXT(" / ")+num(flight::cardCap(id)):
            FString(lang(TEXT("This run only"),TEXT("Pour cette partie")));
        label(lineRank,cx,y+139,21,rank?jade:gilding,.5f,338);
        title(name,cx,y+176,Type::card,pearl,.5f,398);
        flourish(cx,y+207,169,edge);
        label(regular?rankLine(id,rank,true):fr(flight::Pilots[r.pilot].name),cx,y+232,21,jade,.5f,398);
        float size=21;
        TArray<FString> words;info.ParseIntoArrayWS(words);
        for(;size>15;size-=.5f){
            int rows=1;FString row;
            for(const auto& word:words){
                FString next=row.IsEmpty()?word:row+TEXT(" ")+word;
                if(!row.IsEmpty()&&width(next,size)>399){row=word;++rows;}else row=next;
            }
            if((rows-1)*size*1.22f<=87)break;
        }
        paragraph(info,cx,y+260,size,399,pearl,.5f,true);
        if((hot&&!valid)||chosen)actionFace(x+70,y+367,304,47,chosen?(done?lang(TEXT("Confirmed"),TEXT("Confirmé")):
            lang(TEXT("Deselect"),TEXT("Retirer"))):SKY_TEXT("Choisir"),true,chosen?jade:gilding);
        if(enabled&&age>0&&((elapsed>.18f&&hit(x,y,444,433))||hotkey==i+1||
            (hot&&u.key==EKeys::Enter&&!valid)))previewChoice(i);
    }
    if(!over(left(active),130,444,450))wordFocus=0;
    const int id=r.choice[active];
    if(regular&&id<flight::ArtEnd)glossary(active);
    else{
        const auto& item=flight::offering(r,active);
        const auto name=passive?passiveName(id):fr(item.name);
        const auto info=namedAction(passive?passiveEffect(id):fr(item.desc));
        const int bits=terms(info),term=(wordFocus&bits)?wordFocus:(bits&-bits);
        tablet(143,592,1314,163,opacity(ink,.98f),brass);
        diamond(166,619,6,jade);label(name,186,619,23,gilding,0,406);
        label(regular?cardLink(id):FString(kind),1428,619,21,jade,1,799);
        box(163,642,1274,1,steel);
        if(term){
            runeIcon(term,187,672);label(runeName(term),213,672,22,runeTone(term));
            label(runeText(term,r),181,712,21,pearl,0,1234);
        }else paragraph(info,800,680,22,1208,pearl,.5f,true);
    }
    int allies=0;
    for(int i=0;i<4;++i)if(i!=c.seat&&(c.mask&(1<<i)))allies|=c.party[i].pose.elements;
    if(regular&&valid&&!done&&!flight::redrawn(r.act)&&flight::canRedraw(r,allies)){
        const bool hot=over(109,39,274,62);
        tablet(109,39,274,62,hot?azure:ink,hot?jade:brass);
        label(FString(lang(TEXT("R   Keep "),TEXT("R   Garder ")))+num(picked+1)+lang(TEXT(" • Redraw two"),TEXT(" • Relancer 2")),246,59,19,gilding,.5f,250);
        label(lang(TEXT("Once per run"),TEXT("Une fois par partie")),246,84,17,fog,.5f,240);
        if(enabled&&elapsed>.18f&&((click&&hot)||u.key==EKeys::R)){
            u.redrawToken=flight::handNumber(r.act)+1;request(Action::Choose,3+picked);return;
        }
    }
    confirmBar(count);
}
void confirmBar(int count){
    auto& c=u.lobby;
    const bool valid=preview()>=0&&preview()<count&&(!c.playing||!r.act.active||(!c.stale&&c.secondsLeft>0));
    const bool done=confirmed();
    const float ax=c.playing?1105:907;
    const float ay=c.playing?768:784;
    const TCHAR* text=done?lang(TEXT("Enter    Change pick"),TEXT("Entrée    Modifier")):lang(TEXT("Enter    Confirm"),TEXT("Entrée    Confirmer"));
    actionFace(ax,ay,351,56,text,valid,done?amber:jade);
    if(!valid)box(ax,ay,351,56,opacity(ink,.45f));
    if(valid&&age>0&&((r.act.active?u.key==EKeys::Enter:accept)||((!r.act.active||age>.18f)&&hit(ax,ay,351,56)))){
        request(done?Action::PreviewCard:Action::Choose,preview());
        if(!c.playing)u.last=Page::Play;
    }
    if(c.playing){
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
            valid?lang(TEXT("Click again to clear   •   Your selection applies in"),TEXT("Reclique pour désélectionner   •   Choix retenu dans")):
            lang(TEXT("1 / 2 / 3    Select   •   Automatic pick in"),TEXT("1 / 2 / 3    Sélectionner   •   Choix automatique dans"));
        label(FString(msg)+TEXT("   ")+num(c.secondsLeft)+TEXT(" s"),800,850,23,c.secondsLeft<=5?ember:amber,.5f,1200);
        box(420,875,760,3,deep);box(420,875,760.f*c.secondsLeft/flight::PickSeconds,3,jade);
    }else{
        label(lang(TEXT("1 / 2 / 3    Select or clear     •     Esc    Pause"),TEXT("1 / 2 / 3    Choisir ou retirer     •     Échap    Pause")),585,812,23,fog,.5f,610);
        if(esc)set(Page::Pause);
    }
}
