"""Bilingual combat source. python -B Tools/Rulebook.py --check verifies compiled tables.
Rows follow saved IDs. @P and @T always resolve to the actual class abilities.
A row in ARTS is name EN|FR, amounts, unit, trigger+role, related arts (priority
first), then the two descriptions. Only Game code resolves an effect.
"""
import argparse
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / "Source/Sillage"
LOCALE = ROOT / "Content/Locale/en.tsv"

def lines(block):
    return [row.split("|") for row in block.strip().splitlines() if row and not row.startswith("#")]

HEROES = lines("""
Knight|Chevalier|Steel Dance|Danse d’acier|Rampart|Rempart
Ironbreaker|Brisefer|Earthsplitter|Fendeterre|Iron Grip|Aimant de fer
Ranger|Rôdeuse|Briarfall|Ronceciel|Fan of Arrows|Éventail
Arcanist|Arcaniste|Astral Step|Pas astral|Living Storm|Foudre vive
Paladin|Paladin|Sacred Dawn|Aube sacrée|Grace|Grâce
Blood Berserker|Berserker écarlate|Blood Feast|Festin rouge|Bloodlust|Soif de sang
Frost Oracle|Oracle du givre|Polar Night|Nuit polaire|Shatter|Fracture
Void Reaper|Faucheuse du Néant|Soul Harvest|Moisson d’âmes|Judgment|Sentence
Necromancer|Nécromancien|Grave Legion|Légion funèbre|Ossuary|Ossuaire
""")

# Native combat. Auto-attack, Power, Technique. Each optional final field
# is the initial value in an Act I reference run, for the static catalogue.
NATIVE = lines("""
Parry a shot to gain {guard} Shield once per second. Every third swing reaches {extension} m farther and adds {bonus} damage to both sword and centre shot. Dodge readies your sword and grants Haste for 1 s. Melee hits during Dodge are Critical Strikes.|Parer un tir donne {guard} de Bouclier une fois par seconde. Chaque 3e frappe porte {extension} m plus loin et ajoute {bonus} dégâts à l’épée et au tir central. L’Esquive réarme l’épée et donne Hâte 1 s. Vos coups en mêlée pendant l’Esquive sont des Coups critiques.|guard=3 extension=1.2 bonus=14
Strike {beats} times while moving. Reflect shots for 1.4 s. Gain Invulnerability for the first 0.42 s.|Frappez {beats} fois en mouvement. Renvoyez les tirs 1,4 s. Gagnez Invulnérabilité pendant les 0,42 premières secondes.|beats=4
Gain {ward} Shield. Destroy enemy shots within {reach} m for 3 s.|Gagnez {ward} de Bouclier. Détruisez les tirs ennemis à {reach} m pendant 3 s.|ward=18 reach=3
Axe hits interrupt charges and load a heavy shot. Gain {heavy} Shield on its first hit and {cleave} Shield when one swing hits 3 foes.|La hache interrompt les charges et arme un tir lourd. Gagnez {heavy} de Bouclier au premier impact du tir et {cleave} si la hache touche 3 cibles à la fois.|cleave=3 heavy=2
Send 6 eruptions in a line. Each clears shots and interrupts charges. The final blast has 52% more radius.|Déclenchez 6 éruptions en ligne. Chacune dissipe les tirs et interrompt les charges. Le rayon de la dernière augmente de 52 %.
Deal {damage} damage within {reach} m. Pull lesser enemies towards you.|Infligez {damage} dégâts sur {reach} m. Attirez les ennemis mineurs vers vous.|damage=60 reach=8
Arrows pierce {pierce} enemies and accelerate by 25% on the first hit. Hits after the first grant 3 Shield every 1.35 s. Manual aim adds 37 points of Critical Strike Chance.|Les flèches traversent {pierce} ennemis et accélèrent de 25 % au premier impact. Les impacts suivants donnent 3 de Bouclier toutes les 1,35 s. Visée manuelle, +37 points de Coup critique.|pierce=4
Fire {beats} volleys at the target area. Each clears shots, interrupts charges and applies Mark for {mark} s.|Tirez {beats} salves sur la zone visée. Chacune dissipe les tirs, interrompt les charges et applique Marque {mark} s.|beats=5 mark=1.45
Fire a fan of {count} arrows for {damage} base damage each.|Tirez {count} flèches en éventail pour {damage} dégâts de base chacune.|count=9 damage=32
Your auto-attack fires {orbs} homing orbs that converge 4 m ahead. Two consecutive hits on one foe within 0.5 s form a pair. Dodge has a base Cooldown of 1.12 s.|Votre attaque automatique tire {orbs} orbes guidés qui convergent 4 m devant vous. Deux impacts consécutifs sur une cible en 0,5 s forment une paire. La recharge de base de l’Esquive est de 1,12 s.|orbs=2
Blink up to {blink} m. Each wave hits the path and both ends once. Gain {immune} s of Invulnerability and 3 Shield per distinct foe, up to 6 Shield.|Téléportez-vous sur {blink} m au plus. Chaque onde frappe le trajet et les extrémités. Gagnez Invulnérabilité {immune} s et 3 de Bouclier par cible distincte, maximum 6 de Bouclier.|blink=11 immune=0.54
Chain Lightning up to {count} times for {damage} damage per hit.|La Foudre frappe jusqu’à {count} fois pour {damage} dégâts par impact.|count=7 damage=52
Hammer hits apply Burn for {burn} s. Once per swing, the nearest foe hit that already had Burn bursts for {burst} damage within {splash} m.|Le marteau applique Brûlure {burn} s. Une fois par frappe, la plus proche des cibles touchées déjà en feu explose pour {burst} dégâts sur {splash} m.|burn=3 burst=12 splash=1.65
Create a halo for 5 s. Each pulse applies Burn for {burn} s. Inside, recover {heal} HP and gain {shield} Shield per pulse.|Créez un halo pendant 5 s. Chaque pulsation applique Brûlure {burn} s. À l’intérieur, récupérez {heal} PV et gagnez {shield} de Bouclier par pulsation.|burn=3 heal=3 shield=3
You and living allies within {reach} m recover {cure} HP. Their active Skeletons deal 60% more damage for 8 s.|Vous et les alliés vivants à {reach} m récupérez {cure} PV. Les Squelettes actifs infligent 60 % de dégâts en plus pendant 8 s.|reach=8 cure=20
Follow a wide swing with a longer return stroke for 14 more damage. Gain up to 85% Attack Speed as you lose HP.|Après une taille large, le revers porte plus loin et inflige 14 dégâts de plus. Gagnez jusqu’à 85 % de vitesse d’attaque en perdant des PV.
Strike {beats} times while moving. Recover {heal} HP per distinct enemy hit, up to 8 enemies.|Frappez {beats} fois en mouvement. Récupérez {heal} PV par ennemi distinct touché, jusqu’à 8 ennemis.|beats=6 heal=2
For 4 s, gain Haste and recover {cure} HP per kill. Each return stroke that hits a surviving boss also restores {cure} HP once.|Pendant 4 s, gagnez Hâte et récupérez {cure} PV par élimination. Un revers qui touche un chef sans le tuer rend aussi {cure} PV une seule fois.|cure=3
Fire 3 shards that apply Chill for {cold} s. The centre shard hits up to {ice} targets.|Tirez 3 éclats qui appliquent Givre {cold} s. L’éclat central touche jusqu’à {ice} cibles.|cold=1.25 ice=2
Strike the target area {beats} times. Each wave destroys shots and applies Chill for 2.6 s.|Frappez {beats} fois la zone visée. Chaque vague détruit les tirs et applique Givre 2,6 s.|beats=4
Deal {damage} damage within {reach} m, or {special} to enemies with Chill. Gain {ward} Shield per chilled foe hit, up to {cap}.|Infligez {damage} dégâts sur {reach} m, ou {special} aux cibles sous Givre. Gagnez {ward} de Bouclier par cible givrée touchée, maximum {cap}.|damage=45 reach=10 special=135 ward=4 cap=12
Scythe swings apply Mark for {scythe} s. Hitting a marked foe in melee restores 4 HP every 1.65 s. The blade can hit again on return.|La faux applique Marque {scythe} s en mêlée. Un coup de mêlée sur cible marquée rend 4 PV toutes les 1,65 s. La lame peut frapper au retour.|scythe=2.4
Pull lesser enemies into a rift. After 3 pulses, it implodes for {mult} times the damage. Each pulse clears shots.|Attirez les ennemis mineurs dans une faille. Après 3 pulsations, elle implose pour {mult} fois les dégâts. Chaque pulsation dissipe les tirs.|mult=4
Deal {damage} damage within {reach} m, or {marked} including Mark. Gain {ward} Shield per marked foe, up to {cap}.|Infligez {damage} dégâts sur {reach} m, ou {marked} avec Marque. Gagnez {ward} de Bouclier par cible marquée, maximum {cap}.|damage=66 reach=7 marked=297 ward=5 cap=20
On first hit, a surviving target draws Skeletons for 2 s and advances their attacks by 0.12 s. Their hits on it grant 4 Shield every 1.5 s. A lethal first hit bounces the centre bolt within 9 m.|Au premier impact, si la cible survit, les Squelettes la visent 2 s et attaquent 0,12 s plus tôt. Leurs coups sur elle donnent 4 de Bouclier toutes les 1,5 s. Si elle meurt, le trait central rebondit à 9 m.
Raise {count} Skeletons for {duration} s. They attack every {interval} s. Their first 3 distinct targets grant 2 Shield each within 6 m, or 4 if ordered.|Levez {count} Squelettes pour {duration} s. Frappe toutes les {interval} s. Les 3 premières cibles distinctes donnent chacune 2 de Bouclier à 6 m, ou 4 si désignées.|count=3 duration=12 interval=0.75
Sacrifice each Skeleton for {damage} damage within {reach} m of it and recover {cure} HP. With none, deal {special} damage around you.|Sacrifiez chaque Squelette pour infliger {damage} dégâts à {reach} m de lui et récupérer {cure} PV. Sans Squelette, infligez {special} dégâts autour de vous.|damage=155 reach=4 cure=5 special=80
""")
VARIANTS = lines("""
Destroy enemy shots within {reach} m for 3 s. Your oath prevents all Shield gains.|Détruisez les tirs ennemis à {reach} m pendant 3 s. Votre serment empêche tout gain de Bouclier.
Fire {count} arrows in a ring for {damage} base damage each.|Tirez {count} flèches en cercle pour {damage} dégâts de base chacune.
Each Skeleton deals {damage} damage within {reach} m and keeps fighting. No healing. With none, deal {special} damage around you.|Chaque Squelette inflige {damage} dégâts à {reach} m et reste en vie. Aucun soin. Sans Squelette, infligez {special} dégâts autour de vous.
""")
LIVE = {
    "extension":"flight::SwordFinishReach","bonus":"flight::SwordFinishDamage",
    "guard":"flight::swordGuard(a)","heavy":"flight::heavyGuard(a)",
    "beats":"v.beats","ward":"tech.shield","reach":"tech.radius","cleave":"a.talent(4)?7:3",
    "damage":"tech.damage","pierce":"flight::projectilePierce(a)","mark":"a.talent(8)?3.5f:1.45f",
    "count":"tech.count","orbs":"flight::attackProfile(a).count","blink":"flight::blinkRange(a)",
    "immune":"a.path==3?1.f:.54f","burn":"flight::burnTime(a)",
    "burst":"flight::hammerBurst(a)","splash":"flight::hammerRadius(a)","heal":"v.heal","shield":"v.shield",
    "cure":"tech.heal","cold":"flight::tridentChill(a)","ice":"1+flight::projectilePierce(a)+flight::shardPierce(a)","special":"tech.conditional",
    "cap":"tech.shield*(a.pilot==6?3:4)","scythe":"a.talent(3)?3.5f:2.4f","mult":"v.finish/v.damage",
    "marked":"tech.conditional*flight::MarkMultiplier","duration":"v.ticks*flight::Dt",
    "interval":"flight::skeletonInterval(a)",
}

def initial_native(index):
    en,fr,*fields=NATIVE[index]
    params=dict(item.split("=") for item in fields[0].split()) if fields else {}
    assert set(params)==set(re.findall(r"{(\w+)}",en))==set(re.findall(r"{(\w+)}",fr)),en
    return en.format(**params),fr.format(**{k:v.replace(".",",") for k,v in params.items()})

def native_ui():
    lines=["// Generated by Tools/Rulebook.py. Resolve each numeric slot from the live hero.",
        "FString nativeRule(const flight::Run& a,int field,const flight::PowerStats& v,const flight::TechniqueStats& tech)const{",
        "    int id=3*a.pilot+field;",
        "    if(field==2){",
        "        if(a.pilot==0&&a.pending==9)id=27;",
        "        if(a.pilot==2&&a.spec==2)id=28;",
        "        if(a.pilot==8&&flight::legion(a).keep)id=29;",
        "    }","    FString rule;","    switch(id){"]
    for i,(en,fr,*_) in enumerate(NATIVE+VARIANTS):
        ids=re.findall(r"{(\w+)}",en)
        assert sorted(ids)==sorted(re.findall(r"{(\w+)}",fr))
        lines.extend([f'    case {i}:',f'        rule=lang(TEXT("{en}"),TEXT("{fr}"));'])
        for key in dict.fromkeys(ids):
            lines.append(f'        rule.ReplaceInline(TEXT("{{{key}}}"),*measure({LIVE[key]}));')
        lines.append('        break;')
    return "\n".join(lines+['    }','    return rule;','}',""])
ARTS = lines("""
# Knight
Mirrorsteel|Acier miroir|38,65,105|Damage|GA|1,3|Parry a shot or use @T to deal {n} damage within 4 m and push foes back. Cooldown 1 s.|Parez un tir ou utilisez @T pour infliger {n} dégâts sur 4 m et repousser les ennemis. Recharge 1 s.
Blade Road|Chemin de lames|24,42,68|Damage|DD|0,3,7|Dodge leaves 3 blades. After 0.6 s each deals {n} damage and parries one shot within 2.5 m.|Esquive laisse 3 lames. Après 0,6 s, chacune inflige {n} dégâts et pare un tir à 2,5 m.
Walking Fortress|Bastion mobile|3,5,8|Shield|PD|10,4,8|When @P starts, gain {n} Shield per enemy within 6 m, up to 5 enemies.|Au début de @P, gagnez {n} de Bouclier par ennemi à 6 m, jusqu’à 5 ennemis.
Thunder Oath|Serment du tonnerre|4,7,11|Bolts|GA|5,1,6|Your next melee hit chains Lightning up to {n} times. Each hit deals 45 damage after a parry or 26 after 3 swings that hit while you have Shield.|Au prochain coup de mêlée, la Foudre frappe jusqu’à {n} fois. Chaque éclair inflige 45 dégâts après une parade ou 26 après 3 frappes réussies sous Bouclier.
Royal Edge|Tranchant royal|14,24,36|Percent|WA|5,6,2|With Shield, swing in a wider arc and deal {n}% more melee damage.|Sous Bouclier, frappez sur un arc plus large et infligez {n} % de dégâts de mêlée en plus.
Guard Point|Pointe du guet|4,6,9|Shield|WD|4,3|If your third swing hits, gain {n} Shield once.|Si la troisième frappe touche, gagnez {n} de Bouclier une seule fois.
Iron Footfall|Pas de fer|3,5,8|Shield|DD|4,3,10|Dodge to gain {n} Shield and push lesser enemies back within 3 m.|Esquive confère {n} de Bouclier et repousse les ennemis mineurs à 3 m.
Herald Volley|Salve héraldique|5,8,12|Blades|DA|1,6|Dodge fires {n} blades ahead of you for 18 damage each.|Esquive lance {n} lames devant vous pour 18 dégâts chacune.
Fixed Guard|Garde fixe|21,34,52|Damage|PA|2|Each @P swing also deals {n} damage in its starting circle to enemies outside your moving circle.|À chaque frappe de @P, les ennemis restés dans le cercle initial mais hors du cercle mobile subissent {n} dégâts.
Rally|Ralliement|2,3,5|Recovery|PU|11,10|Starting @P reduces the Cooldown of @T by {n} s.|Au début de @P, réduisez la recharge de @T de {n} s.
Bastion Shock|Choc du rempart|38,65,94|Damage|SA|2,5,6|Before granting Shield, @T deals {n} damage plus your current Shield within 5 m.|Avant de donner du Bouclier, @T inflige {n} dégâts plus votre Bouclier actuel sur 5 m.
Lion Guard|Garde du lion|2,4,6|Duration|SA|9,0|For {n} s after @T, each attack sends a second piercing blade straight ahead for 23 damage.|Pendant {n} s après @T, chaque attaque lance une seconde lame perforante vers l’avant pour 23 dégâts.
# Ironbreaker
Aftershock|Contrecoup|28,52,90|Damage|WA|2,4,5|Melee hits deal {n} damage in a 3 m burst behind the target every 0.6 s. Hit 2 foes in a swing to gain 3 Shield.|En mêlée, infligez {n} dégâts sur 3 m derrière la cible toutes les 0,6 s. Touchez 2 ennemis d’un coup pour gagner 3 de Bouclier.
Forge Bellows|Soufflet de forge|60,110,180|Damage|PA|7,10,0|@P spends up to 12 Shield. Its final blast gains {n} damage plus 6 per point spent.|@P dépense jusqu’à 12 de Bouclier. Sa dernière explosion gagne {n} dégâts plus 6 par point dépensé.
Magnetic Step|Pas magnétique|5,7,10|Range|DC|7,0,3|Dodge pulls lesser enemies within {n} m to your starting point.|Esquive attire les ennemis mineurs à {n} m vers votre point de départ.
Twin Fault|Faille jumelle|85,155,250|Damage|SA|11,2,7|After 0.8 s, @T deals {n} damage and pushes foes back within 6 m of the cast point.|Après 0,8 s, @T inflige {n} dégâts et repousse sur 6 m au point de lancement.
Anvil|Enclume|20,36,52|Percent|WA|6,5,0|Axe swings deal {n}% more damage to enemies farther than 1 m away.|La hache inflige {n} % de dégâts de mêlée en plus au-delà de 1 m.
Spall|Éclats de roche|2,4,6|Shards|WA|4,0|The first hit of a heavy centre shot releases {n} splinters for 18 damage each.|Au premier impact, le tir central lourd libère {n} éclats de 18 dégâts chacun.
Hard Stop|Arrêt net|3,4,6|Range|DC|4,2|When Dodge ends, deal 24 damage and push foes back within {n} m.|À la fin de l’Esquive, infligez 24 dégâts et repoussez les ennemis sur {n} m.
Scrap Iron|Ferraille|1,2,3|Shield|DD|1,2|When Dodge starts, gain {n} Shield per enemy within 5 m, up to 4 enemies.|Au départ de l’Esquive, gagnez {n} de Bouclier par ennemi à 5 m, jusqu’à 4 ennemis.
Crucible|Creuset|5,7,9|Range|PC|0,7|@P pulls lesser enemies within {n} m to the start of the fissure.|@P attire les ennemis mineurs à {n} m vers le départ de la faille.
Basalt Chips|Éclats de basalte|8,13,18|Shards|PA|1|The final blast of @P fires {n} shards in a ring for 35 damage each.|La dernière explosion de @P lance {n} éclats en cercle pour 35 dégâts chacun.
Iron Core|Cœur de fer|10,17,26|Shield|SD|1,3|Gain {n} Shield when you use @T, before the pull.|@T confère {n} de Bouclier avant l’attraction.
Fault Line|Ligne de faille|65,108,160|Damage|SA|3,8|@T also strikes a 10 m line in the aimed direction for {n} damage.|@T frappe aussi en ligne sur 10 m dans la direction visée pour {n} dégâts.
# Ranger
Lookout|Vigie|28,48,78|Percent|WA|6,7,4|Weapon arrows deal {n}% more damage if you are over 7 m from the target on impact.|Vos flèches d’arme infligent {n} % de dégâts en plus si vous êtes à plus de 7 m de la cible à l’impact.
Roundup|Rabattage|7,9,12|Range|PC|2,9|Before its first volley, @P pulls lesser enemies within {n} m to the centre.|Avant la première salve, @P attire les ennemis mineurs à {n} m vers le centre.
Spring Snare|Lacet|44,86,135|Damage|DC|4,1,11|Dodge sets a trap. After 0.6 s it moves to the nearest marked foe within 6 m if possible, pulls and deals {n} damage within 4 m.|Esquive pose un piège. Après 0,6 s, il rejoint la cible marquée la plus proche à 6 m si possible, attire et inflige {n} dégâts sur 4 m.
Wild Hunt|Chasse sauvage|5,8,12|Arrows|KA|11,4|Kill a marked foe to apply Mark for 2 s within 3 m of it and fire {n} arrows from it for 24 damage each. Cooldown 0.5 s.|Tuez une cible marquée pour appliquer Marque 2 s sur 3 m autour d’elle et y lancer {n} flèches de 24 dégâts. Recharge 0,5 s.
Stalk|Affût|1,2,4|Duration|WC|5,2,3|After each auto-attack hit, apply Mark to the target for {n} s.|Après chaque impact d’attaque automatique, appliquez Marque à la cible pendant {n} s.
Barbed Arrows|Flèches barbelées|15,26,40|Damage|WA|4,11|The first marked foe each weapon arrow hits releases 2 barbs for {n} damage each.|La première cible déjà marquée touchée par chaque flèche d’arme libère 2 pointes de {n} dégâts.
Breakaway|Décrochage|3,5,7|Range|DM|0,7|Dodge to deal 8 damage and push foes back within {n} m.|Esquive inflige 8 dégâts et repousse les ennemis sur {n} m.
Briar Rain|Pluie de ronces|1,2,3|Duration|DA|10,6,0|For {n} s after Dodge, your weapon arrows deal 35% more damage.|Pendant {n} s après une Esquive, vos flèches d’arme infligent 35 % de dégâts en plus.
Creeping Briars|Ronces rampantes|5,7,9|Range|PC|9,1|After the first volley, each @P volley pulls lesser enemies within {n} m to the centre.|Après la première salve, chaque salve de @P attire les ennemis mineurs à {n} m vers le centre.
Thorn Ring|Cercle d’épines|6,10,16|Arrows|PA|1,8|@P fires {n} arrows outwards from the centre for 30 damage each.|@P lance {n} flèches depuis le centre vers l’extérieur pour 30 dégâts chacune.
Covering Fire|Tir de couverture|1,2,3|Recovery|SM|7,0|@T pushes foes back within 4 m and reduces your Dodge Cooldown by {n} s.|@T repousse les ennemis sur 4 m et réduit la recharge de l’Esquive de {n} s.
Flare|Fusée éclairante|2,4,7|Duration|SC|3,5,2|Before firing, @T applies Mark for {n} s and deals 35 damage in a 12 m cone.|Avant de tirer, @T applique Marque {n} s et inflige 35 dégâts dans un cône de 12 m.
# Arcanist
Astral Relay|Relais astral|3,5,8|Bolts|PA|3,8|On arrival, @P chains Lightning up to {n} times for 34 damage per hit.|À l’arrivée de @P, la Foudre frappe jusqu’à {n} fois pour 34 dégâts par impact.
Astral Echo|Écho astral|72,130,215|Damage|PA|7,9,11|After 0.8 s, @P deals {n} damage within 5 m of your departure point.|Après 0,8 s, @P inflige {n} dégâts à 5 m du départ.
Slipstream|Traînée astrale|3,5,8|Bolts|DA|7,3,6|Dodge chains Lightning up to {n} times for 29 damage per hit. Once within 4 s of @P, add 2 hits from its start if visible and at least 4 m away.|À l’Esquive, la Foudre frappe jusqu’à {n} fois pour 29 dégâts. Une fois dans les 4 s après @P, ajoutez 2 éclairs au départ s’il est visible à 4 m ou plus.
Grounding|Mise à la terre|22,36,54|Damage|WA|4,0,2|The last hit of each Lightning chain deals {n} extra damage within 2.5 m.|Le dernier impact de chaque chaîne de Foudre inflige {n} dégâts de plus sur 2,5 m.
Arc Overload|Surcharge|2,3,5|Bolts|WA|3,5|Hit one enemy with 2 consecutive auto-attack orbs within 0.5 s. Chain Lightning up to {n} times for 18 damage per hit, starting with another foe.|Touchez la même cible avec 2 orbes d’attaque automatique de suite en 0,5 s. La Foudre frappe jusqu’à {n} fois pour 18 dégâts par impact en commençant sur une autre cible.
Binary Star|Étoile double|10,16,24|Damage|WA|4,6|Each attack fires an extra homing orb for {n} damage, alternating between your left and right.|Chaque attaque tire un orbe guidé de plus pour {n} dégâts, en alternant à gauche et à droite.
Gravity Well|Puits de gravité|3,5,7|Range|DC|2,7|Dodge pulls lesser enemies within {n} m towards your starting point.|Esquive attire les ennemis mineurs à {n} m vers le point de départ.
Broken Mirror|Miroir brisé|5,8,12|Shards|DA|1,2,6|Dodge fires {n} seeking shards for 22 damage each. Within 4 s of @P, they fly from its departure point instead.|Esquive tire {n} éclats guidés de 22 dégâts. Pendant les 4 s après @P, ils partent du point quitté.
Singularity|Singularité|5,7,10|Range|PC|9,0|On arrival, @P pulls lesser enemies within {n} m towards you.|À l’arrivée de @P, attirez les ennemis mineurs à {n} m.
Twin Nova|Nova jumelle|38,62,95|Damage|PA|8,1|@P deals {n} extra damage within 3 m of each end. Both bursts can hit the same target.|@P inflige {n} dégâts de plus à 3 m de chaque extrémité. Les deux explosions peuvent toucher la même cible.
Storm Rod|Paratonnerre|2,3,5|Shield|SD|11,6|@T grants {n} Shield per enemy within 8 m, up to 5 enemies.|@T confère {n} de Bouclier par ennemi à 8 m, jusqu’à 5 ennemis.
Afterbolt|Foudre retardée|48,86,135|Damage|SA|1,10|After 0.7 s, @T deals {n} damage within 6 m of the cast point. Within 4 s of @P, use its departure point instead.|Après 0,7 s, @T inflige {n} dégâts à 6 m du lancement. Si @P date de moins de 4 s, frappez plutôt à son départ.
# Paladin
Overflowing Grace|Grâce surabondante|40,70,100|Percent|HD|5,7|Convert {n}% of your Overheal into Shield.|Convertissez {n} % de votre Sursoin en Bouclier.
Ember Road|Route de braise|22,38,62|Damage|DA|4,5|Dodge leaves 3 embers. After 0.6 s each deals {n} damage and applies Burn for 3 s within 2.5 m.|L’Esquive laisse 3 braises. Après 0,6 s, chacune inflige {n} dégâts et applique Brûlure 3 s sur 2,5 m.
Sun Rite|Rite solaire|7,10,14|Range|SC|11,4|@T first applies Burn for 4 s within {n} m.|@T applique d’abord Brûlure pendant 4 s sur {n} m.
Day Pilgrim|Pèlerin du jour|58,100,170|Damage|MA|7,6|Outside @P, each pulse deals {n} damage and applies Burn for 3 s within 5 m of you. With a moving halo, move to trigger it.|Hors de @P, chaque pulsation inflige {n} dégâts et applique Brûlure 3 s à 5 m de vous. Si le halo vous suit, déplacez-vous pour déclencher l’effet.
Kindled Hammer|Marteau de braise|24,39,62|Damage|WA|5,2,1|Your hammer burst now deals {n} damage and applies Burn for 3 s within 3 m.|L’explosion du marteau inflige désormais {n} dégâts et applique Brûlure 3 s sur 3 m.
Life Tithe|Dîme de vie|1,2,3|HitPoints|WS|0,4|Recover {n} HP per burning enemy hit by your hammer, up to 2 per swing.|Récupérez {n} PV par ennemi déjà en feu touché au marteau, jusqu’à 2 ennemis par frappe.
Just Stride|Pas du juste|20,33,52|Damage|DA|2,3,9|When Dodge ends, deal {n} damage within 4 m. Double against enemies with Burn.|À la fin de l’Esquive, infligez {n} dégâts sur 4 m. Doublez-les contre les ennemis sous Brûlure.
Incense|Encens|3,5,7|Shield|DS|0,3|Dodge grants {n} Shield and 2 HP. Start inside @P to heal yourself and allies within 5 m for 4 HP on landing.|L’Esquive confère {n} de Bouclier et 2 PV. Partez de @P pour rendre 4 PV à vous et aux alliés à 5 m de l’arrivée.
Pilgrim’s Bell|Cloche du pèlerin|5,7,9|Range|PC|9,4|When @P starts, pull lesser enemies within {n} m towards the centre.|Au début de @P, attirez les ennemis mineurs à {n} m vers le centre.
Rose Window|Rosace|8,14,20|Rays|PA|8,4|@P fires {n} rays in a ring. Each deals 30 damage and applies Burn for 3 s.|@P lance {n} rayons en cercle. Chacun inflige 30 dégâts et applique Brûlure 3 s.
Absolution|Absolution|2,4,6|Duration|SU|5,8|For {n} s after @T, each hammer hit reduces the Cooldown of @P by 0.3 s.|Pendant {n} s après @T, chaque coup de marteau réduit la recharge de @P de 0,3 s.
Sun Verdict|Verdict solaire|42,72,112|Damage|SA|2,9|@T deals {n} damage within 6 m. Double against enemies with Burn.|@T inflige {n} dégâts sur 6 m. Doublez-les contre les ennemis sous Brûlure.
# Blood Berserker
Defiance|Défi|4,7,11|Shield|WD|3,7|While below 50% HP, gain {n} Shield when you hit in melee. Cooldown 1 s.|Sous 50 % de PV, gagnez {n} de Bouclier quand vous touchez en mêlée. Recharge 1 s.
Blood Duel|Duel sanglant|15,26,40|Percent|WA|7,6,4|Hit the same foe again in melee within 2 s to gain a Stack (+{n}%, max 3). Dodge away within 7 m to spend 2+ Stacks for 25 damage each within 4 m of that foe.|Refrappez la même cible en mêlée sous 2 s pour un cumul (+{n} %, max. 3). Dès 2 cumuls, une Esquive en retrait à 7 m ou moins les dépense. Chacun inflige 25 dégâts à 4 m de la cible.
Wolf Hunger|Faim du loup|12,21,33|HitPoints|SS|11,10|@T immediately restores {n} HP and deals 85 damage within 5 m.|@T rend immédiatement {n} PV et inflige 85 dégâts sur 5 m.
Crimson Rush|Ruée écarlate|45,75,120|Damage|DA|0,6,7|Dodge deals {n} damage within 4 m of your starting point. Double below 35% HP.|L’Esquive inflige {n} dégâts à 4 m du départ. Doublez-les sous 35 % de PV.
Backswing|Revers|24,38,60|Damage|WA|5,1|The second swing of each pair also strikes behind you for {n} base damage.|Le second coup de chaque paire frappe aussi derrière vous pour {n} dégâts de base.
Ravenous|Voracité|2,3,5|HitPoints|WS|4,0|If your second swing hits a foe below 50% HP, recover {n} HP once.|Si le second coup touche un ennemi sous 50 % de PV, récupérez {n} PV une fois.
Pack Rush|Ruée de la meute|4,5,7|Range|DC|7,3,9|Dodge pulls lesser enemies within {n} m of a point 3 m ahead towards that point.|L’Esquive attire les ennemis mineurs vers un point situé 3 m devant vous, dans un rayon de {n} m.
Hard Landing|Réception brutale|32,54,84|Damage|DA|1,6,0|When Dodge ends, deal {n} damage within 4 m, plus 1% per 1% of HP missing.|À la fin de l’Esquive, infligez {n} dégâts sur 4 m, plus 1 % par 1 % de PV manquants.
Second Helpings|Dernière bouchée|18,28,42|Percent|PS|0,3|On the final strike of @P, recover {n}% of your missing HP.|À la dernière frappe de @P, récupérez {n} % de vos PV manquants.
Whirling Axes|Haches tournoyantes|7,12,18|Axes|PA|6,10|When @P starts, throw {n} axes in a ring for 32 damage each.|Au début de @P, lancez {n} haches en cercle pour 32 dégâts chacune.
Battle Madness|Folie guerrière|3,5,8|Duration|SU|11,2,4|Each kill during @T extends it by 0.5 s, up to {n} extra seconds per use.|Chaque élimination pendant @T prolonge l’effet de 0,5 s, jusqu’à {n} s de plus par utilisation.
Howl|Hurlement|44,78,120|Damage|KA|10,2|During @T, kills deal {n} damage and push foes back within 4 m of the victim. Cooldown 0.5 s.|Pendant @T, les éliminations infligent {n} dégâts et repoussent sur 4 m autour de la victime. Recharge 0,5 s.
# Frost Oracle
Living Prism|Prisme vivant|38,70,112|Damage|PA|2,8,3,5|The centre shard leaves a Crystal where it stops on a foe. So do @P and shots it blocks. Each bursts after 1 s for {n} damage and 2 s of Chill within 3 m.|L’éclat central arrêté par une cible, @P et les tirs que le pouvoir bloque laissent un Cristal. Après 1 s, il inflige {n} dégâts et Givre 2 s sur 3 m.
Avalanche|Avalanche|65,115,190|Damage|SA|2,10|Before @T hits, strike a 15 m line for {n} damage and apply Chill for 3 s.|Avant l’impact de @T, frappez sur 15 m en ligne pour {n} dégâts et appliquez Givre 3 s.
Glacier Heart|Cœur du glacier|3,5,8|Shield|SD|1,0,3,7|@T grants {n} extra Shield per chilled foe within 10 m, up to 6 foes.|@T confère {n} de Bouclier supplémentaire par ennemi givré à 10 m, jusqu’à 6 ennemis.
Hail Trail|Traînée de grêle|34,54,88|Damage|DA|6,2|Dodge leaves 3 Crystals. Each bursts after 0.6 s for {n} damage and 2 s of Chill within 3 m.|L’Esquive laisse 3 Cristaux. Chacun éclate après 0,6 s pour {n} dégâts et 2 s de Givre sur 3 m.
Rime Needles|Aiguilles de givre|16,28,42|Percent|WA|11,5,7|Trident hits deal {n}% more damage to enemies already affected by Chill.|Le trident inflige {n} % de dégâts en plus aux cibles déjà sous Givre.
Ice Splinters|Échardes de glace|3,5,7|Shards|WA|4,11,10|The centre shard splits on the first chilled enemy it hits. Fire {n} shards for 17 damage and 2 s of Chill each.|L’éclat central se divise sur la première cible déjà givrée en {n} éclats de 17 dégâts et 2 s de Givre chacun.
Undertow of Ice|Reflux glacial|3,5,7|Range|DC|3,7|Dodge pulls lesser enemies within {n} m to the start of your trail.|L’Esquive attire les ennemis mineurs à {n} m vers le départ de votre traînée.
Silver Skate|Patin d’argent|4,6,9|Shield|DD|2,4|Dodge grants {n} Shield and applies Chill for 2 s within 4 m.|L’Esquive confère {n} de Bouclier et applique Givre 2 s sur 4 m.
Eye of Winter|Œil de l’hiver|5,7,10|Range|PC|9,0|@P pulls lesser enemies within {n} m to its centre when cast.|Au lancement, @P attire les ennemis mineurs à {n} m vers son centre.
Deep Freeze|Gel profond|58,94,144|Damage|PA|8,0|After 0.7 s, @P deals {n} damage within 5 m of its centre. Double against enemies with Chill.|Après 0,7 s, @P inflige {n} dégâts à 5 m du centre. Doublez-les contre les ennemis sous Givre.
Northern Splinters|Éclats du nord|8,14,20|Shards|SA|1,4|@T fires {n} shards in a fan. Each deals 30 damage and applies Chill for 2 s.|@T tire {n} éclats en éventail. Chacun inflige 30 dégâts et applique Givre 2 s.
Living Snow|Neige vivante|2,4,6|Duration|SC|4,5|For {n} s after @T, trident hits apply Chill for 2 s within 3 m of the target.|Pendant {n} s après @T, le trident applique Givre 2 s à 3 m de chaque cible touchée.
# Void Reaper
Soul Thread|Fil d’âme|30,54,90|Damage|WA|1,4|Melee hits also deal {n} damage to the nearest other enemy within 8 m. Cooldown 0.35 s.|En mêlée, infligez aussi {n} dégâts à l’autre ennemi le plus proche à 8 m. Recharge 0,35 s.
Ferryman|Passeur|3,5,8|Duration|KC|4,0,9|On kill, apply Mark for {n} s to the closest enemy within 10 m of the victim.|À chaque élimination, appliquez Marque {n} s à l’ennemi le plus proche à 10 m de la victime.
Pale Harvest|Moisson pâle|3,5,8|HitPoints|SS|6,11|@T restores {n} HP per marked enemy in range, up to 5 enemies.|@T rend {n} PV par ennemi marqué à portée, jusqu’à 5 ennemis.
Veil Gate|Porte du voile|55,95,155|Damage|DA|7,6|Dodge first applies Mark for 2 s within 6 m. After 0.6 s, deal {n} damage within 4 m of the same spot.|L’Esquive applique d’abord Marque 2 s sur 6 m. Après 0,6 s, infligez {n} dégâts à 4 m du même point.
Open Wound|Plaie ouverte|4,7,11|Bleed|WA|5,10,1|Each auto-attack hit adds a Bleed Stack ({n} damage/s). Kill a marked foe to pass half your Stacks, rounded down, to the enemy closest to it within 10 m.|Chaque impact d’attaque automatique ajoute un cumul de Saignement ({n} dégâts/s). Tuez une cible marquée pour transmettre la moitié de vos cumuls, arrondie vers le bas, à son plus proche voisin à 10 m.
Razor Thread|Fil du rasoir|8,14,21|Damage|WA|4,1|The returning blade deals {n} extra damage per Bleed Stack, counting at least one.|Au retour, la lame inflige {n} dégâts de plus par cumul de Saignement, au moins un.
Execution Step|Pas d’exécution|4,6,8|Range|DC|9,2,3|Dodge pulls lesser enemies within {n} m and applies Mark to them for 3 s.|L’Esquive attire les ennemis mineurs à {n} m et leur applique Marque 3 s.
Black Ink|Encre noire|23,39,59|Damage|DA|3,6|Dodge deals {n} damage within 5 m. Marked enemies take triple damage, including Mark.|L’Esquive inflige {n} dégâts sur 5 m. Dégâts triplés contre les cibles marquées, bonus de Marque inclus.
Shroud|Linceul|2,4,6|Shield|PD|9,6|When @P starts, gain {n} Shield per enemy within 7 m of its centre, up to 5 enemies.|Au début de @P, gagnez {n} de Bouclier par ennemi à 7 m du centre, jusqu’à 5 ennemis.
Drawn Veil|Voile tendu|38,66,105|Damage|PA|6,1,8|@P deals {n} damage to marked enemies within 7 m of its centre and pulls lesser enemies with Mark towards it.|@P inflige {n} dégâts aux cibles marquées à 7 m de son centre et y attire les ennemis mineurs marqués.
Last Breath|Dernier souffle|18,30,46|Damage|SA|4,2|Before @T hits, deal {n} damage within 7 m. Consume Bleed to add {n} damage per Stack.|Avant l’impact de @T, infligez {n} dégâts sur 7 m. Consommez Saignement pour ajouter {n} dégâts par cumul.
Spectral Scythe|Faux spectrale|2,4,6|Duration|SS|9,2|For {n} s after @T, auto-attack hits apply Mark for 4 s and restore 1 HP.|Pendant {n} s après @T, chaque impact d’attaque automatique applique Marque 4 s et rend 1 PV.
# Necromancer
Boneyard Keeper|Gardien du charnier|4,7,11|Shield|MD|2,1,5|Killing an enemy, raising a Skeleton or losing one leaves a Bone. If your Shield is below its maximum, collect a Bone to gain {n} Shield.|Un Os par ennemi tué ou Squelette levé ou perdu. Si le Bouclier est incomplet, ramassez un Os pour gagner {n} de Bouclier.
Grave Watch|Guet funèbre|68,118,185|Damage|SA|6,0,3,5|Kills, summons and fallen Skeletons leave Bones. @T detonates each for {n} damage within 4 m. With no Skeletons, reduce the Cooldown of @P by 1 s per Bone, up to 2 s.|Un Os par ennemi tué et par Squelette levé ou perdu. @T les fait exploser pour {n} dégâts chacun à 4 m. Sans Squelette, recharge de @P réduite de 1 s par Os (max. 2 s).
Dead Banner|Bannière des morts|4,7,11|Shield|MD|5,10,0|Gain {n} Shield for each Skeleton raised.|Gagnez {n} de Bouclier par Squelette levé.
Death Debt|Dette des morts|8,13,20|Spirits|SA|1,10|@T fires {n} homing spirits for 35 damage each. With no Skeletons at the start, also reduce your Dodge Cooldown by 2 s.|@T lance {n} esprits guidés de 35 dégâts. Sans Squelette au départ, réduisez aussi la recharge de l’Esquive de 2 s.
Gravedigger Pact|Pacte du fossoyeur|5,9,13|Percent|WA|5,8,10|Your auto-attacks deal {n}% more damage per active Skeleton.|Votre attaque automatique inflige {n} % de dégâts en plus par Squelette actif.
Grave Seed|Graine funeste|1,2,3|Servants|WA|4,2,1|Every third auto-attack bolt that hits raises {n} Skeletons at the target for 4 s. Each bolt counts once.|Tous les 3 tirs d’attaque automatique réussis, levez {n} Squelettes sur la cible pour 4 s. Chaque trait compte une fois.
Grave Pull|Emprise funèbre|4,6,8|Range|DC|1,7|When you Dodge, each lesser enemy within {n} m of your Skeletons is pulled to the nearest one.|À l’Esquive, chaque ennemi mineur à {n} m de vos Squelettes est attiré vers le plus proche.
Muster|Ralliement des morts|3,5,8|Shield|DD|9,6|Gain {n} Shield when you Dodge. When the Dodge ends, your Skeletons regroup around you and can attack immediately.|Gagnez {n} de Bouclier au début de l’Esquive. À la fin, vos Squelettes se regroupent autour de vous et peuvent attaquer aussitôt.
Death Watch|Veillée|2,4,6|Duration|PU|4,9|@P extends the remaining lifetime of each Skeleton by {n} s, up to 18 s.|@P prolonge la durée de vie restante de chaque Squelette de {n} s, jusqu’à 18 s.
Grave Tremor|Séisme funèbre|22,38,62|Damage|PA|7,8|When @P starts, each Skeleton deals {n} damage within 3 m and readies its attack.|Au début de @P, chaque Squelette inflige {n} dégâts sur 3 m et réarme son attaque.
Wandering Souls|Âmes errantes|1,2,3|Servants|SU|11,2,0|After a sacrifice, @T raises {n} Skeletons for 4 s after 0.7 s. If you keep the army, reduce the Cooldown of @P by {n} s instead.|Après un sacrifice, @T relève {n} Squelettes au bout de 0,7 s pour 4 s. Si vous gardez l’armée, réduisez plutôt la recharge de @P de {n} s.
Final Tribute|Dernier tribut|3,5,8|Shield|SD|10,5|Gain {n} Shield per Skeleton present at the start of @T, even if it survives.|Gagnez {n} de Bouclier par Squelette présent au début de @T, même s’il survit.
""")

COMMON = lines("""
Split Shot|Tir divisé|Each attack fires {n} extra shots in a spread at 65% base damage.|Chaque attaque ajoute {n} tirs sous différents angles à 65 % des dégâts de base.
Rear Guard|Arrière-garde|Each attack also fires {n} shots behind you.|Chaque attaque tire aussi {n} projectiles derrière vous.
Mail Piercer|Perce-maille|Shots pierce {n} additional enemies.|Les projectiles traversent {n} ennemis de plus.
Ricochet|Ricochet|Shots pierce {n} more enemies. After each pierce, redirect towards another foe within 16 m.|Les projectiles traversent {n} ennemis de plus. Après chaque traversée, ils dévient vers une autre cible à 16 m.
Fireflies|Lucioles|Shots steer towards the nearest visible enemy within 18 m. Higher ranks turn faster.|Les projectiles suivent l’ennemi visible le plus proche à 18 m. Chaque rang accélère les virages.
Dragon Blood|Sang de dragon|Auto-attack hits apply Burn for {burn} s. Your Burn deals {n}% of its base damage.|Les impacts d’attaque automatique appliquent Brûlure {burn} s. Votre Brûlure inflige {n} % de ses dégâts de base.
Cold Steel|Acier froid|Auto-attack hits apply Chill for {n} s.|Les impacts d’attaque automatique appliquent Givre pendant {n} s.
Thunderstorm|Orage|On a Critical Strike, chain Lightning up to {n} times for 21 damage per hit, starting with another foe.|Sur Coup critique, la Foudre frappe jusqu’à {n} fois pour 21 dégâts par impact, en commençant par un autre ennemi.
Keen Eye|Œil vif|With auto-aim, multiply your Critical Strike Chance by {n}.|En visée automatique, multipliez votre chance de Coup critique par {n}.
Fang|Croc|A Critical Strike interrupts lesser enemies and pushes them back at {n} m/s.|Un Coup critique interrompt les ennemis mineurs et les repousse à {n} m/s.
Longshot|Longue portée|Increase both projectile speed and lifetime by {n}%.|Augmentez la vitesse et la durée de vol des projectiles de {n} % chacune.
First Strike|Première frappe|Your first auto-attack hit on each enemy deals {n}% more damage.|Votre premier impact d’attaque automatique contre chaque ennemi inflige {n} % de dégâts en plus.
Setting Sun|Soleil couchant|Weapon shots execute ordinary enemies left below {n}% HP. Elites and bosses are immune.|Vos tirs d’arme achèvent les ennemis ordinaires qui restent sous {n} % de PV. Élites et chefs sont immunisés.
Heavy Tip|Pointe lourde|Widen your shots and increase their damage by {n}%.|Élargissez vos projectiles et augmentez leurs dégâts de {n} %.
Shockwave|Onde de choc|Each auto-attack hit has a {n}% chance to deal 13 damage within 2.4 m of the target.|Chaque impact d’attaque automatique a {n} % de chances d’infliger 13 dégâts à 2,4 m de la cible.
Impulse|Impulsion|Dodge fires {n} arrows in a ring for 24 damage each.|L’Esquive tire {n} flèches en cercle pour 24 dégâts chacune.
Copper Pavise|Pavois de cuivre|At the start of a Dodge, deal {n} damage once to each enemy in your path.|Au départ de l’Esquive, infligez {n} dégâts une fois à chaque ennemi sur le trajet.
Embers|Braises|Dodge applies Burn for 4 s within {n} m of your starting point.|L’Esquive applique Brûlure 4 s à {n} m du départ.
Cold Snap|Vague de froid|When Dodge ends, deal 12 damage and apply Chill for 2 s within {n} m.|À la fin de l’Esquive, infligez 12 dégâts et appliquez Givre 2 s sur {n} m.
Reflex|Réflexe|Dodge through shots to reflect them at twice the speed for {n}× damage.|L’Esquive renvoie les tirs traversés à vitesse double et multiplie leurs dégâts par {n}.
Wolf’s Step|Pas du loup|Reduce your Dodge Cooldown by {n}%.|Réduisez la recharge de l’Esquive de {n} %.
Long Stride|Grande foulée|Dodge up to 8.4 m and gain Invulnerability for {n} s.|Esquivez sur 8,4 m au plus et gagnez Invulnérabilité pendant {n} s.
High Guard|Garde haute|Gain {n} Shield when you Dodge.|Gagnez {n} de Bouclier au départ de l’Esquive.
Momentum|Élan|Gain Haste for {n} s when you Dodge.|Gagnez Hâte pendant {n} s au départ de l’Esquive.
Second Wind|Second souffle|Dodge reduces the Cooldown of {power} by {n} s.|L’Esquive réduit la recharge de {power} de {n} s.
Reach|Portée|Increase the radius of {power} by {n}%.|Augmentez le rayon de {power} de {n} %.
Offering|Offrande|{power} restores {n} HP per distinct enemy hit, up to 5 enemies per use.|{power} rend {n} PV par ennemi distinct touché, jusqu’à 5 ennemis par utilisation.
Impatience|Impatience|Reduce the Cooldown of {power} by {n}%.|Réduisez la recharge de {power} de {n} %.
Vow of Swiftness|Vœu de célérité|Hit {n} distinct enemies with one use of {power} to reset your Dodge Cooldown.|Touchez {n} ennemis distincts en un seul lancement de {power} pour annuler la recharge de l’Esquive.
Exorcism|Exorcisme|Each enemy shot intercepted by {power} deals {n} damage within 2.3 m of the interception.|Chaque tir ennemi intercepté par {power} inflige {n} dégâts à 2,3 m de l’interception.
Shattered Sky|Ciel brisé|When {power} starts, chain Lightning up to {n} times for 42 damage per hit.|Au début de {power}, la Foudre frappe jusqu’à {n} fois pour 42 dégâts par impact.
Winter’s Bite|Morsure d’hiver|Hits from {power} apply Chill for {n} s.|Chaque impact de {power} applique Givre pendant {n} s.
Mystic Guard|Garde mystique|Gain {n} Shield when you use {power}.|Gagnez {n} de Bouclier au lancement de {power}.
Finishing Blow|Coup de grâce|{power} deals {n}× damage to enemies below 50% HP.|Contre les ennemis sous 50 % de PV, multipliez les dégâts de {power} par {n}.
Hourglass|Sablier|When {power} starts, slow enemies and their shots by 90% for {n} s.|Au début de {power}, ralentissez les ennemis et leurs tirs de 90 % pendant {n} s.
Kindling|Petit bois|Kill a burning enemy to deal {n} damage within 2.3 m of it.|Tuez un ennemi en feu pour infliger {n} dégâts à 2,3 m de lui.
Rime|Givre éclaté|Kill a chilled enemy to fire {n} arrows from it for 12 damage each.|Tuez un ennemi givré pour lancer {n} flèches depuis sa position, 12 dégâts chacune.
Tempered Steel|Acier trempé|Your weapon deals {n}× damage to enemies with both Burn and Chill.|Multipliez les dégâts de l’arme par {n} contre les cibles sous Brûlure et Givre.
Conductor|Conducteur|Each Lightning hit applies Burn for {n} s.|Chaque impact de Foudre applique Brûlure pendant {n} s.
Pyromancy|Pyromancie|Your Burn deals {n}× damage to enemies with Mark.|Multipliez les dégâts de votre Brûlure par {n} contre les cibles sous Marque.
Curse|Malédiction|Every 8th kill fires {n} homing shots from the victim for 26 damage each.|Toutes les 8 éliminations, lancez {n} projectiles guidés depuis la victime pour 26 dégâts chacun.
Fervor|Ferveur|Every {n} kills without taking a hit reset your Dodge Cooldown. The streak is shared in co-op.|Toutes les {n} éliminations sans subir de coup, annulez la recharge de l’Esquive. La série est partagée en coopération.
Reprisal|Représailles|When hit, deal {n} damage within 6 m and push lesser enemies back.|Quand vous subissez un coup, infligez {n} dégâts sur 6 m et repoussez les ennemis mineurs.
Vengeance|Vengeance|When hit, gain Haste for {n} s.|Quand vous subissez un coup, gagnez Hâte pendant {n} s.
Glass Fangs|Crocs de verre|Kill an elite to recover {n} HP and gain 3 Shield. Cooldown 4 s.|Tuez une élite pour récupérer {n} PV et gagner 3 de Bouclier. Recharge 4 s.
Crown|Couronne|Every second, deal {aura} damage and apply Burn for {burn} s within {radius} m.|Chaque seconde, infligez {aura} dégâts et appliquez Brûlure {burn} s sur {radius} m.
Resilience|Résilience|Below 35% HP, recover {n} HP each second.|Sous 35 % de PV, récupérez {n} PV par seconde.
Vigor|Vigueur|Raise your maximum HP by {gain} and restore HP equal to the new maximum.|Augmentez vos PV maximum de {gain} et récupérez autant de PV que ce nouveau maximum.
Sacred Vessel|Vase sacré|Claim a shrine to gain {n} Shield and deal 85 damage within 8 m of it.|Activez un autel pour gagner {n} de Bouclier et infliger 85 dégâts à 8 m de lui.
Magnet|Aimant|Claim shrines from {n} m farther away. Each restores 15 HP instead of 9.|Activez les autels de {n} m plus loin. Chacun rend 15 PV au lieu de 9.
Banner|Bannière|Gain {n} Shield after each main encounter.|Gagnez {n} de Bouclier à la fin de chaque rencontre principale.
Forced March|Marche forcée|Within 3.5 m of a bank or building, gain 22% Movement Speed and {n}% Attack Speed.|À moins de 3,5 m d’une berge ou d’un bâtiment, gagnez 22 % de vitesse de déplacement et {n} % de vitesse d’attaque.
Composure|Sang-froid|Gain {n}% Attack Speed while moving slower than 1 m/s.|Sous 1 m/s, gagnez {n} % de vitesse d’attaque.
Last Word|Dernier mot|Weapon attacks made at {n}% HP or less always deal Critical Strikes.|À {n} % de PV ou moins, vos attaques d’arme sont toujours des Coups critiques.
Sunbreak|Éclaircie|Recover {n} HP when you take a common card, class art or Oath. Includes this card.|Récupérez {n} PV par carte commune, art de classe ou serment choisi. Cette carte compte aussi.
Twin Spirits|Esprits jumelés|Each attack also fires {n} homing shots for 9 damage each.|Chaque attaque lance aussi {n} projectiles guidés de 9 dégâts chacun.
Eternity|Éternité|Every {n} uses of {power}, skip its Cooldown. The current cast must still finish.|Toutes les {n} utilisations de {power}, ignorez sa recharge. Attendez la fin du lancement en cours.
Storm Step|Pas d’orage|Dodge chains Lightning up to {n} times for 50 damage per hit.|À chaque Esquive, la Foudre frappe jusqu’à {n} fois pour 50 dégâts par impact.
Sun Egg|Œuf du soleil|Revive with 80% HP and 3 s of Invulnerability. Clear enemy shots and deal 150 damage within 10 m.|Revenez avec 80 % de PV et 3 s d’Invulnérabilité. Dissipez les tirs ennemis et infligez 150 dégâts sur 10 m.
Meteor|Météore|Every second, deal {n} damage within 3 m of the enemy with the highest maximum HP.|Chaque seconde, infligez {n} dégâts à 3 m de l’ennemi qui a le plus de PV maximum.
""")
TOOLS = lines("""
Deep Reserve|Réserve profonde|Raise maximum Shield from 60 to 70 for this run. Gain 10 Shield now.|Portez le maximum de Bouclier de 60 à 70 pour cette partie. Gagnez 10 de Bouclier maintenant.
Quick Reprieve|Bref répit|Your kills reduce the Cooldown of {power} by 0.5 s. Cooldown 1 s.|Vos éliminations réduisent la recharge de {power} de 0,5 s. Recharge 1 s.
""")
# A one-time gain has already happened in the inventory. Restate only
# effects whose timing or total would be misleading after acquisition.
HELD = lines("""
Vigor|This card adds {n} to maximum HP. Each rank restores HP equal to the new maximum.|Cette carte augmente vos PV maximum de {n}. Chaque rang rend autant de PV que le nouveau maximum.
Sunbreak|Recover {n} HP when you choose a common card, class art or Oath.|Récupérez {n} PV par carte commune, art de classe ou serment choisi.
Deep Reserve|Maximum Shield increased from 60 to 70. Granted 10 Shield on acquisition.|Maximum de Bouclier porté de 60 à 70. Cette carte a donné 10 de Bouclier à l’acquisition.
""")

def inventory_rules():
    ids = {x[0]: i for i, x in enumerate(COMMON)}
    ids.update({x[0]: 72+i for i, x in enumerate(TOOLS)})
    rules = ["// Generated by Tools/Rulebook.py. Effects of cards already taken.",
             "FString heldText(int id)const{","    FString result;","    switch(id){"]
    for title, en, fr in HELD:
        assert title in ids and en.count("{n}")==fr.count("{n}")
        rules.append(f'    case {ids[title]}:result=lang(TEXT("{en}"),TEXT("{fr}"));break;')
    rules.extend(['    default:return rankEffect(id);','    }',
                  '    if(id<flight::NPerks)result.ReplaceInline(TEXT("{n}"),*num(r.rankValue(id)));',
                  '    return result;','}',""])
    return "\n".join(rules)

# Stable UI bits. Tokens expand from the selected seat, with the displayed
# rank substituted in previews. These words are never used as combat flags.
WORDS = lines("""
Flame|Burn|Brûlure|{dps} base damage/s. A longer Burn replaces the previous one and takes ownership.|{dps} dégâts de base/s. Seule une Brûlure plus longue remplace la précédente et change sa source.
Frost|Chill|Givre|Slows enemies by 66% and bosses by 32%. Only the longest duration applies.|Ralentit les ennemis de 66 % et les chefs de 32 %. Seule la durée la plus longue s’applique.
Brand|Mark|Marque|A violet outline marks the target. It takes 50% more damage from everyone. Marking it again can extend the duration.|Un contour mauve signale la cible. Elle subit 50 % de dégâts en plus de tous les joueurs. Renouveler la Marque peut prolonger sa durée.
StormBolt|Lightning|Foudre|Each hit seeks the nearest enemy within 15 m, excluding the last two targets.|Chaque éclair cherche la cible la plus proche à 15 m en excluant les deux dernières cibles.
Guard|Shield|Bouclier|Absorbs damage before HP. Maximum {cap}.|Absorbe les dégâts avant les PV. Maximum de {cap}.
Precision|Critical Strike|Coup critique|Auto-attack hits deal ×2 in melee and ×2.1 with shots. Auto-aim {auto}%. Manual aim {manual}%.|Dégâts d’arme ×2 en mêlée et ×2,1 au tir. Visée automatique {auto} %. Visée manuelle {manual} %.
Roll|Dodge|Esquive|{key} moves you through bodies and grants {time} s of Invulnerability.|{key} permet de traverser les ennemis et donne Invulnérabilité pendant {time} s.
Recovery|Cooldown|Recharge|Time until an ability is ready again. Reductions in seconds remove time from the current Cooldown.|Délai avant de réutiliser une capacité. Les réductions en secondes raccourcissent la recharge en cours.
LegionSign|Skeleton|Squelette|A Necromancer can command 5 Skeletons. Extra summons fill empty slots. {power8} renews the main formation.|Un Nécromancien dirige jusqu’à 5 Squelettes. Les invocations occupent les places libres. {power8} renouvelle la formation principale.
Spell|Power|Pouvoir|{power}   •   {key}   •   {time} s Cooldown. Power damage applies only to this ability.|{power}   •   {key}   •   Recharge de {time} s. Les dégâts du pouvoir concernent cette capacité.
TechniqueSign|Technique|Technique|{technique}   •   {key}   •   {time} s Cooldown. Independent of your Power.|{technique}   •   {key}   •   Recharge de {time} s. Indépendante du pouvoir.
Life|HP|PV|Your health. Healing restores missing HP up to your maximum. At zero HP, you need a revival.|Vos points de vie. Les soins rendent les PV manquants jusqu’au maximum. À zéro PV, il faut vous ranimer.
Silenced|Silence|Silence|Weapon attacks stop. Your Power still works and deals double damage.|Les attaques d’arme cessent. Le pouvoir reste disponible et inflige le double de dégâts.
BlinkSign|Blink|Téléportation|{power3} moves the Arcanist up to {range} m towards the cursor. Terrain limits the distance.|{power3} déplace l’Arcaniste sur {range} m au plus vers le curseur. Les obstacles limitent la distance.
HasteSign|Haste|Hâte|Adds 65% Attack Speed. Only the longest remaining duration applies.|Ajoute 65 % de vitesse d’attaque. Seule la durée restante la plus longue s’applique.
ShrineSign|Shrine|Autel|The golden crystal grants 4 base shards and restores {hp} HP. One use for the party.|Le cristal doré donne 4 éclats de base et rend {hp} PV. Un seul usage pour le groupe.
BleedSign|Bleed|Saignement|Deals damage every 0.5 s. Each new Stack renews yours for 3 s. Up to 5 Stacks per foe on 16 foes per hero.|Dégâts toutes les 0,5 s. Chaque cumul renouvelle les vôtres pour 3 s. Par héros, 5 cumuls par cible et 16 cibles au maximum.
OverhealSign|Overheal|Sursoin|The part of a heal that exceeds maximum HP. At full HP, the entire heal counts.|Part du soin qui dépasse les PV maximum. Si vos PV sont au maximum, le soin entier compte.
StackSign|Stack|Cumul|One application of a repeatable effect. Its limit applies to that effect only.|Une application d’un effet cumulable. Chaque effet possède sa propre limite.
WeaponSign|Auto-attack|Attaque automatique|Your basic attack repeats in range. It can hit in melee or with shots, including Arcanist orbs and Necromancer bolts.|L’attaque de base se répète à portée, en mêlée ou par tir. Les orbes de l’Arcaniste et les traits du Nécromancien en font partie.
InvulnerabilitySign|Invulnerability|Invulnérabilité|Prevents damage. An avoided hit cannot trigger effects that require taking a hit.|Empêche les dégâts. Un coup évité ne déclenche aucun effet nécessitant de subir un coup.
BoneSign|Bone|Os|Personal resource. Up to 4 Bones last 8 s each. Picking up or detonating a Bone spends it.|Ressource personnelle. Jusqu’à 4 Os de 8 s chacun. Ramasser ou faire exploser un Os le dépense.
CrystalSign|Crystal|Cristal|Up to 4 at once. {technique6} breaks nearby Crystals before it hits. Each bursts once.|Maximum de 4. {technique6} brise les Cristaux proches avant de frapper. Chacun éclate une seule fois.
FusionSign|Fusion|Fusion|Two compatible effects on a living enemy cause a burst within 3 m. Both remain. Cooldown 1.6 s per hero.|Deux effets compatibles sur une cible vivante provoquent une onde de 3 m. Les deux restent actifs. Recharge de 1,6 s par héros.
LifestealSign|Lifesteal|Vol de vie|Recover HP when the specified hit deals damage. The amount is set by the effect.|Récupérez des PV quand le coup indiqué inflige des dégâts. L’effet précise la quantité.
ExtraSign|Secondary shot|Tir secondaire|A shot created by a skill or an impact. It cannot cause Critical Strikes or trigger weapon effects.|Tir créé par une capacité ou un impact. Il ne peut ni infliger de Coup critique ni déclencher les effets d’arme.
MinorSign|Lesser enemy|Ennemi mineur|An ordinary enemy or an elite. Bosses resist forced movement and interruptions.|Un ennemi ordinaire ou une élite. Les chefs résistent aux déplacements forcés et aux interruptions.
FocusSign|Power rank|Rang de pouvoir|Each shared Power rank adds {damage}% Power damage, 7.5% Power recovery speed and 5.5% Technique recovery speed.|Chaque rang commun du pouvoir ajoute {damage} % de dégâts au pouvoir et accélère sa recharge de 7,5 % et celle de la technique de 5,5 %.
""")

# Canonical one-word names are recognized automatically. Only list grammatical
# forms and context-specific tokens here. A fragment such as "burn" inside
# "Burnished" must never attach a damage rule to an unrelated item.
INFLECTIONS = {
    "Flame": "burning feu",
    "Frost": "chilled givré givrée givrés givrées",
    "Brand": "marked marks marqué marquée marqués marquées",
    "StormBolt": "éclair éclairs",
    "Precision": "critical critique critiques",
    "Roll": "dodging dodges esquiver esquivez",
    "Recovery": "cooldowns recharges",
    "LegionSign": "skeletons squelettes skeleton's skeleton’s",
    "Life": "heal heals healing health soin soins soigner soigne soignez",
    "Silenced": "silenced",
    "BlinkSign": "teleport teleports téléportez-vous",
    "ShrineSign": "shrines autels",
    "OverhealSign": "overhealing",
    "StackSign": "stacks stacking cumuls cumuler",
    "WeaponSign": "auto-attack auto-attacks weapon weapons arme armes",
    "InvulnerabilitySign": "invulnerable invulnérable",
    "BoneSign": "bones",
    "CrystalSign": "crystals cristaux",
    "FusionSign": "fusions",
    "MinorSign": "lesser mineur mineurs mineure mineures",
}

def spellings():
    words={}
    for symbol,en,fr,*_ in WORDS:
        for word in {en.lower(),fr.lower(),*INFLECTIONS.get(symbol,"").split()}:
            if " " not in word:
                assert word and words.setdefault(word,symbol)==symbol,(word,symbol)
    assert not INFLECTIONS.keys()-{row[0] for row in WORDS}
    return words

def word_matcher():
    # Index the exact comparisons by the first letter. For the ASCII
    # offline extractor use the same path for every English token.
    out=["static int runeToken(const FString& w){","    if(w.IsEmpty())return 0;","    switch(w[0]){"]
    tokens=spellings()
    for letter in sorted({w[0] for w in tokens}):
        if letter.isascii():
            out.append("    case '"+letter+"':")
        else:
            continue
        for w in sorted(word for word in tokens if word[0]==letter):
            out.append(f'        if(w==TEXT("{w}"))return {tokens[w]};')
        out.append("        break;")
    out.append("    default:")
    for w in sorted(w for w in tokens if not w[0].isascii()):
        out.append(f'        if(w==TEXT("{w}"))return {tokens[w]};')
    out.extend(["        break;","    }","    return 0;","}"])
    return out

PASSIVES = lines("""
Wispfire|Feu follet|Critical Strikes apply Burn for 3 s. Killing a burning enemy applies Burn for 3 s within 3 m of it.|Les Coups critiques appliquent Brûlure 3 s. Tuer une cible en feu applique Brûlure 3 s à 3 m de celle-ci.
Black Ice|Glace noire|When @P starts, apply Chill for 2 s within 5 m of you. Auto-attack hits apply Mark for 2 s to targets already affected by Chill.|Au début de @P, appliquez Givre 2 s à 5 m de vous. Les impacts d’attaque automatique appliquent Marque 2 s aux cibles déjà sous Givre.
Thorn Hedge|Haie d’épines|Dodge grants 4 Shield. When Shield absorbs damage, deal 32 damage within 4 m and push lesser enemies back.|L’Esquive donne 4 de Bouclier. Quand le Bouclier absorbe des dégâts, infligez 32 dégâts sur 4 m et repoussez les ennemis mineurs.
Twin Souls|Âmes jumelles|After @T resolves, raise 1 Skeleton for 4 s. Double all Skeletons raised, up to 5 active.|Après @T, levez 1 Squelette pour 4 s. Doublez le nombre de Squelettes levés, jusqu’à 5 actifs.
Last Rites|Derniers rites|Every 6th kill raises a Skeleton for 4 s. On expiry or sacrifice, each Skeleton deals 36 damage within 3 m.|Chaque 6e élimination lève un Squelette pour 4 s. À l’expiration ou au sacrifice, chacun inflige 36 dégâts sur 3 m.
Crimson Wake|Sillage écarlate|Dodge deals 18 damage within 4 m. Below 50% HP, deal 36 instead and gain Haste for 1 s.|L’Esquive inflige 18 dégâts sur 4 m. Sous 50 % de PV, infligez 36 dégâts à la place et gagnez Hâte 1 s.
Quick Hands|Cadence|Increase Attack Speed by 15%.|Augmentez votre vitesse d’attaque de 15 %.
Iron Hide|Peau de fer|Take 10% less damage, including damage to Shield.|Subissez 10 % de dégâts en moins, y compris sur le Bouclier.
Steady Pulse|Souffle vital|Every second, recover 0.8% of your maximum HP.|Chaque seconde, récupérez 0,8 % de vos PV maximum.
Relay Step|Pas cadencé|When @P starts, reduce your Dodge Cooldown by 1.5 s.|Au début de @P, réduisez la recharge de l’Esquive de 1,5 s.
Back in Stride|Reprise|After other Dodge effects, gain 1 s of Haste. If already active, extend it by 1 s, up to 5 s.|Après les autres effets d’Esquive, gagnez Hâte 1 s ou prolongez-la de 1 s (max. 5 s).
Hand Off|Relève|When @T starts, reduce the Cooldown of @P by 1.5 s.|Au début de @T, réduisez la recharge de @P de 1,5 s.
""")

CALLS = lines("""
Gatewarden|Gardien du seuil|@T grants 32 Shield. Recover 2 HP per shot reflected by @P and on parry (once per second).|@T donne 32 de Bouclier. Récupérez 2 PV par tir renvoyé par @P et à la parade (une fois par seconde).
Stormblade|Lame tempête|Fire 8 blades on Dodge and 1 every third swing. Each deals 42 damage. @T chains Lightning up to 5 times for 55 damage per hit.|Tirez 8 lames à l’Esquive et 1 toutes les 3 frappes. Chacune inflige 42 dégâts. Avec @T, la Foudre frappe jusqu’à 5 fois pour 55 dégâts par impact.
Oathwall|Mur de serments|@T resets Dodge and gives you and allies within 5 m an extra 12 Shield.|@T réarme l’Esquive et donne 12 de Bouclier supplémentaires à vous et aux alliés à 5 m.
Shield Bash|Coup de bouclier|@T restores 6 HP, deals 45 damage within 5 m and pushes lesser enemies back.|@T rend 6 PV, inflige 45 dégâts sur 5 m et repousse les ennemis mineurs.

Mountain|Montagne|@T grants 18 Shield and applies Chill for 3 s on hit. Heavy shots grant 5 Shield instead of 2.|@T donne 18 de Bouclier et applique Givre 3 s à l’impact. Le tir lourd donne 5 de Bouclier au lieu de 2.
Volcanic Hammer|Marteau du volcan|Each hit of @P applies Burn for 4 s. @T deals 160 damage instead of 60.|Chaque impact de @P applique Brûlure 4 s. @T inflige 160 dégâts au lieu de 60.
Lodestone|Faille magnétique|Heavy shots pull the first enemy hit towards you unless it is a boss. @T resets Dodge and grants 9 Shield.|Le tir lourd attire le premier ennemi touché, sauf les boss. @T réarme l’Esquive et donne 9 de Bouclier.
Living anvil|Enclume vivante|@T chains Lightning up to 5 times for 48 damage per hit.|Avec @T, la Foudre frappe jusqu’à 5 fois pour 48 dégâts par impact.

Hawk Eye|Œil du faucon|@T fires a tight fan of 5 arrows for 96 damage each. Your Critical Strikes deal 30% more damage.|@T tire 5 flèches groupées de 96 dégâts. Vos Coups critiques infligent 30 % de dégâts en plus.
Wild Wind|Vent sauvage|Fire 18 arrows in a ring with @T, 8 on Dodge and 2 sideways on your centre arrow’s first pierce. Each deals 32 damage.|Tirez en cercle 18 flèches avec @T et 8 à l’Esquive. La première traversée de la flèche centrale en tire 2 de côté. Chacune inflige 32 dégâts.
Crosswind|Volée croisée|@T also fires 8 arrows in a ring for 34 damage each and resets Dodge.|@T tire aussi 8 flèches de 34 dégâts en cercle et réarme l’Esquive.
Rime hunt|Chasse glacée|@T applies Chill for 2 s within 7 m of you before firing.|Avant le tir, @T applique Givre 2 s aux ennemis à 7 m de vous.

Stormweaver|Tisseuse d’éclairs|On arrival, @P chains Lightning up to 5 times for 60 damage per hit. @T gains 5 hits and deals 72 damage per hit.|À l’arrivée de @P, la Foudre frappe jusqu’à 5 fois pour 60 dégâts par impact. @T gagne 5 impacts et inflige 72 dégâts par impact.
Astral Mirror|Miroir astral|@P grants 16 Shield. @T resets Dodge, deals 48 damage and applies Chill for 2 s within 8 m.|@P donne 16 de Bouclier. @T réarme l’Esquive, inflige 48 dégâts et applique Givre 2 s sur 8 m.
Mana Current|Flux de mana|@T reduces the Cooldown of @P by 3 s and grants 12 Shield. Gain 1 Shield per orb pair.|@T réduit la recharge de @P de 3 s et donne 12 de Bouclier. Gagnez 1 de Bouclier par paire d’orbes.
Sealed tempest|Orage scellé|Pull lesser enemies to you within 6 m before @T and to each orb pair’s impact within 2.5 m.|Attirez les ennemis mineurs à 6 m vers vous avant @T et à 2,5 m vers l’impact de chaque paire d’orbes.

Hospitaller|Hospitalier|@T restores 32 HP within 12 m. Each pulse of @P restores 3 more HP to you inside the halo.|@T rend 32 PV sur 12 m. Dans le halo, chaque pulsation de @P vous rend 3 PV de plus.
Inquisitor|Inquisiteur|@T deals 140 damage within 8 m. You deal 25% more damage to burning enemies.|@T inflige 140 dégâts sur 8 m. Vous infligez 25 % de dégâts en plus aux cibles en feu.
Sun Vigil|Vigile solaire|@T applies Burn for 4 s within 6 m and grants 10 Shield to you and allies within 5 m. Hammer bursts grant you 2 Shield.|@T applique Brûlure 4 s sur 6 m et donne 10 de Bouclier à vous et aux alliés à 5 m. Chaque explosion du marteau vous en donne 2.
Pilgrim’s seal|Sceau du pèlerin|@T resets Dodge and reduces the Cooldown of @P by 3 s.|@T réarme l’Esquive et réduit la recharge de @P de 3 s.

Blood Reaver|Saigneur|@P restores 2 extra HP per distinct enemy hit, up to 8 enemies. A swing that hits 3 or more enemies restores 2 HP.|@P rend 2 PV de plus par cible distincte, jusqu’à 8 cibles. Frappez au moins 3 ennemis en un coup pour récupérer 2 PV.
Worldbreaker|Brise-monde|@T deals 180 damage within 8 m and pushes lesser enemies back. The final strike of @P deals double damage.|@T inflige 180 dégâts sur 8 m et repousse les ennemis mineurs. Le dernier coup de @P inflige le double de dégâts.
Pack Fury|Rage de la meute|@T grants Haste for 6 s. Reduce the Cooldown of @P by 1 s, or 3 s below 50% HP.|@T donne Hâte 6 s et réduit la recharge de @P de 1 s, ou de 3 s sous 50 % de PV.
Giant’s dare|Défi du géant|@T pulls lesser enemies within 7 m. Below 50% HP, it also grants 16 Shield and your opening swings pull lesser enemies.|@T attire les ennemis mineurs à 7 m. Sous 50 % des PV, il donne aussi 16 de Bouclier et la première frappe de chaque paire attire les ennemis mineurs.

Endless Winter|Hiver éternel|@T applies Chill for 4 s on hit. Dodge deals 24 damage and applies Chill for 2 s within 5 m. Trident Chill lasts 1 s longer.|@T applique Givre 4 s à l’impact. L’Esquive inflige 24 dégâts et Givre 2 s sur 5 m. Le Givre du trident dure 1 s de plus.
Brittle Ice|Glace fragile|@T deals 290 damage to chilled enemies. Each kill reduces its Cooldown by 0.3 s.|@T inflige 290 dégâts aux cibles givrées. Chaque élimination réduit sa recharge de 0,3 s.
Mirror of Rime|Miroir de givre|@T grants 3 extra Shield per chilled enemy within 8 m, up to 18, and resets Dodge.|@T donne 3 de Bouclier de plus par ennemi givré à 8 m, jusqu’à 18, et réarme l’Esquive.
Northern lights|Aurore boréale|Before damage, @T applies Chill for 2 s within 5 m and your centre shard applies Chill to its target.|Avant les dégâts, @T applique Givre 2 s sur 5 m et votre éclat central applique Givre à sa cible.

Red Widow|Veuve rouge|@T restores 4 HP per marked enemy hit, up to 20 HP. Recover 1 HP per kill.|@T rend 4 PV par cible marquée touchée, jusqu’à 20 PV. Récupérez 1 PV par élimination.
Executioner|Exécutrice|@T reaches 10 m and deals 480 damage to marked enemies including Mark. Dodge applies Mark for 4 s within 5 m.|@T porte à 10 m et inflige 480 dégâts aux cibles marquées, Marque comprise. L’Esquive applique Marque 4 s sur 5 m.
Veil Harvest|Moisson du voile|@T applies Mark for 3 s within 6 m before dealing damage. The outgoing blade applies Mark for 3 s after each hit.|Avant les dégâts, @T applique Marque 3 s sur 6 m. À l’aller, la lame applique Marque 3 s après chaque impact.
Shadow passage|Passage des ombres|@T grants Invulnerability for 0.8 s and resets Dodge.|@T donne Invulnérabilité pendant 0,8 s et réarme l’Esquive.

Lord of Bones|Seigneur des os|@P raises 5 Skeletons. @T keeps them alive and deals 75 damage around each, without healing you.|@P lève 5 Squelettes. @T les préserve et inflige 75 dégâts autour de chacun sans vous soigner.
Soul Harvester|Moissonneur|@T deals 260 damage and restores 9 HP per sacrifice. Without Skeletons, deal 160 damage around you. Centre bolt kills restore 1 HP.|@T inflige 260 dégâts et rend 9 PV par sacrifice. Sans Squelette, infligez 160 dégâts autour de vous. Une élimination par le trait central rend 1 PV.
Second Burial|Seconde sépulture|After a sacrifice, @T raises 1 Skeleton for 4 s and reduces the Cooldown of @P by 2 s. Centre bolts bounce on every kill.|Après un sacrifice, @T lève 1 Squelette pour 4 s et réduit la recharge de @P de 2 s. Le trait central rebondit à chaque élimination.
Bone reliquary|Reliquaire d’os|Each Skeleton sacrificed by @T grants 5 Shield to you and allies within 5 m of you.|Chaque Squelette sacrifié par @T donne 5 de Bouclier à vous et aux alliés à 5 m de vous.
""")
PATHS = lines("""
Hurricane|Ouragan|@P strikes 6 times instead of 4 over 1.4 s.|@P frappe 6 fois au lieu de 4 en 1,4 s.
Sun Guard|Égide solaire|Parry for 6 Shield instead of 3. Gain 3 Shield per shot reflected by @P.|Une parade donne 6 de Bouclier au lieu de 3. Gagnez 3 de Bouclier par tir renvoyé par @P.
Tidal Pull|Force des marées|Every third swing and each hit of @P pull lesser enemies towards you.|Chaque 3e frappe et chaque impact de @P attirent les ennemis mineurs vers vous.
Circle oath|Serment du cercle|When @P starts, you and allies within 5 m gain 16 Shield.|Au début de @P, vous et les alliés à 5 m gagnez 16 de Bouclier.

Glacier|Glacier|Each hit of @P applies Chill for 3 s.|Chaque impact de @P applique Givre 3 s.
Volcanic Maw|Bouche du volcan|Double the final blast of @P. Heavy shots burst on the first hit for 22 damage within 2.5 m.|Doublez les dégâts de l’explosion finale de @P. Au premier impact, le tir lourd inflige 22 dégâts sur 2,5 m.
Quake|Séisme|@P gains 55% radius. Double knockback from @P and axe swings.|Le rayon de @P augmente de 55 %. Doublez la poussée de @P et des coups de hache.
Granite core|Cœur de granit|When @P starts, gain 20 Shield and reset Dodge.|Au début de @P, gagnez 20 de Bouclier et réarmez l’Esquive.

Cinder Arrows|Flèches de braise|@P and weapon arrows after their first hit apply Burn for 4 s.|Chaque volée de @P et les flèches de l’arme après leur premier impact appliquent Brûlure 4 s.
Downpour|Déluge|@P fires 8 volleys instead of 5 over 2 s.|@P tire 8 salves au lieu de 5 en 2 s.
Poacher|Braconnière|@P restores 2 HP per distinct enemy hit, up to 12 HP per use. Centre arrows restore 1 HP per hit after the first.|@P rend 2 PV par cible distincte, jusqu’à 12 par utilisation. La flèche centrale rend 1 PV par impact après le premier.
Sky hunter|Traque céleste|Before the first volley, @P applies Mark for 5 s within 6 m of the target point.|Avant la première salve, @P applique Marque 5 s à 6 m du point visé.

Afterimage|Rémanence|@P ends with a second wave from the start to your current position. Orb pairs fire a homing shot for 16 damage towards another enemy.|À la fin de @P, une seconde onde relie le départ à votre position actuelle. Chaque paire d’orbes envoie un tir guidé de 16 dégâts vers un autre ennemi.
Void Shard|Éclat du néant|@P deals 65% more damage. Weapon orbs pierce 1 more enemy.|@P inflige 65 % de dégâts de plus. Les orbes de l’arme traversent 1 ennemi de plus.
Astral Haven|Refuge astral|@P restores 9 HP and extends Invulnerability to 1 s.|@P rend 9 PV et prolonge l’Invulnérabilité à 1 s.
Stormfront|Front d’orage|Before you move, @P chains Lightning from your starting point up to 4 times for 45 damage per hit.|Au départ de @P, la Foudre frappe jusqu’à 4 fois depuis votre position initiale pour 45 dégâts par impact.

Wandering Sun|Soleil errant|The halo of @P follows you. Hammer bursts centre on you and gain 1.5 m of radius.|Le halo de @P vous suit. Les explosions du marteau se centrent sur vous et gagnent 1,5 m de rayon.
Wellspring|Source de vie|Inside @P, each pulse now restores 6 base HP and grants 6 base Shield.|Dans le halo de @P, chaque pulsation rend désormais 6 PV de base et donne 6 de Bouclier de base.
High Noon|Midi ardent|The final pulse of @P deals 4× base damage. At full HP, hammer bursts deal double damage.|La dernière pulsation de @P inflige 4× les dégâts de base. À PV pleins, les explosions du marteau infligent le double de dégâts.
Glass crown|Couronne de verre|When @P starts, gain 10 Shield and apply Burn for 4 s within 8 m.|Au début de @P, gagnez 10 de Bouclier et appliquez Brûlure 4 s sur 8 m.

Carnage|Carnage|@P strikes 8 times instead of 6 over 2 s. Your return stroke is as wide as your opening swing.|@P frappe 8 fois au lieu de 6 en 2 s. Votre revers est aussi large que la première frappe.
Feast of Flesh|Festin de chair|@P restores 4 base HP per distinct enemy hit instead of 2, up to 8 enemies.|@P rend 4 PV de base au lieu de 2 par ennemi distinct touché, jusqu’à 8 ennemis.
Execution|Exécution|The last strike of @P deals 3× base damage. Return strokes deal 50% more damage to foes below 50% HP.|Le dernier coup de @P inflige 3× les dégâts de base. Le revers inflige 50 % de dégâts de plus aux ennemis sous 50 % des PV.
Rising fury|Fureur montante|When @P starts, gain Haste for 3 s and reduce the Cooldown of @T by 3 s.|Au début de @P, gagnez Hâte 3 s et réduisez la recharge de @T de 3 s.

Ice shelf|Banquise|Increase the radius of @P by 40%.|Augmentez le rayon de @P de 40 %.
Hail|Grêle|@P strikes 6 times instead of 4 over 3 s. Side shards pierce 1 more enemy.|@P frappe 6 fois au lieu de 4 en 3 s. Les éclats latéraux traversent 1 ennemi de plus.
Ice mirror|Miroir de gel|Gain 4 Shield per wave of @P and 2 when your centre shard stops on a chilled enemy.|Gagnez 4 de Bouclier par vague de @P et 2 si votre éclat central s’arrête sur un ennemi sous Givre.
Blizzard eye|Œil du blizzard|When @P starts, apply Chill for 2 s within 7 m of the target point and reduce the Cooldown of @T by 2 s.|Au début de @P, appliquez Givre 2 s à 7 m du point visé et réduisez la recharge de @T de 2 s.

Abyss|Abîme|The final pulse of @P deals 8 times normal damage instead of 4 times.|La dernière pulsation de @P inflige 8 fois les dégâts ordinaires au lieu de 4.
Fetters|Entraves|Each hit of @P applies Mark for 4 s. The returning blade pulls lesser enemies towards you.|Chaque impact de @P applique Marque 4 s. Au retour, la lame attire les ennemis mineurs vers vous.
Tribute|Tribut|@P restores 3 HP per distinct enemy hit, up to 6 enemies. The returning blade restores 1 HP per marked foe hit.|@P rend 3 PV par cible distincte, jusqu’à 6 cibles. Au retour, la lame rend 1 PV par cible marquée touchée.
Shroud of Souls|Linceul des âmes|When @P starts, recover 8 HP and apply Mark for 5 s within 6 m of the target point.|Au début de @P, récupérez 8 PV et appliquez Marque 5 s à 6 m du point visé.

Deathless Watch|Garde éternelle|Skeletons raised by @P last 16 s instead of 12 s.|Les Squelettes levés par @P durent 16 s au lieu de 12 s.
Razor Bones|Os tranchants|Your Skeletons deal 50% more damage with their attacks.|Vos Squelettes infligent 50 % de dégâts en plus avec leurs attaques.
Blood Tithe|Dîme de sang|Each Skeleton attack that hits restores 1 HP to you.|Chaque attaque de Squelette qui touche vous rend 1 PV.
Funeral march|Défilé funèbre|When @P starts, each lesser enemy within 8 m of your Skeletons is pulled to the nearest one. Reset @T.|Au début de @P, les ennemis mineurs à 8 m de vos Squelettes sont attirés vers le plus proche. Réarmez @T.
""")
TALENTS = lines("""
Swordplay|Garde du fil|Add 5 points of Critical Strike Chance. Your sword reaches 0.35 m farther.|Gagnez 5 points de chance de Coup critique. L’épée porte 0,35 m plus loin.
Shield Step|Pas du rempart|Raise maximum HP by 12. Dodge with Shield to reduce the Cooldown of @T by 0.6 s.|Gagnez 12 PV maximum. Esquiver avec du Bouclier réduit la recharge de @T de 0,6 s.
Iron Circle|Ronde de fer|Reduce the Cooldown of @P by 8%. Gain 5 Shield when it starts.|Réduisez la recharge de @P de 8 %. Gagnez 5 de Bouclier au lancement.
Crosscut|Taille croisée|Increase the base melee damage of your sword by 25%.|Augmentez de 25 % les dégâts de base de l’épée en mêlée.
Sword Guard|Garde d’épée|Gain 1 Shield per shot parried by a sword swing.|Gagnez 1 de Bouclier par tir paré d’un coup d’épée.
Grand Circle|Grand cercle|Increase the radius of @P by 20%.|Augmentez le rayon de @P de 20 %.
Royal Lunge|Fente royale|While dodging, your sword pushes lesser enemies back at 20 m/s.|Pendant l’Esquive, votre épée repousse les ennemis mineurs à 20 m/s.
Watchkeeper|Serment du guet|@T grants 10 extra Shield to you and allies within 5 m.|@T donne 10 de Bouclier de plus à vous et aux alliés à 5 m.
Storm Ring|Cercle orageux|When @P starts, chain Lightning up to 3 times for 32 damage per hit.|Au début de @P, la Foudre frappe jusqu’à 3 fois pour 32 dégâts par impact.
Burnished Edge|Lame ardente|Each melee Critical Strike reduces the Cooldown of @T by 0.25 s.|Chaque Coup critique en mêlée réduit la recharge de @T de 0,25 s.
Renewal|Pas de reprise|Dodge without Shield to recover 5 HP.|Esquivez sans Bouclier pour récupérer 5 PV.
Steel Orbit|Orbite d’acier|While you have Shield, each hit of @P deals 24 extra damage.|Tant que vous avez du Bouclier, chaque coup de @P inflige 24 dégâts de plus.

Dead Weight|Poids mort|Add 5 points of Critical Strike Chance. Your axe deals 15% more melee damage to enemies under knockback or pull.|Gagnez 5 points de chance de Coup critique. La hache inflige 15 % de dégâts de plus aux cibles repoussées ou attirées.
Cold Iron|Fer froid|Raise maximum HP by 12. Gain 1 Shield when an axe swing hits at least 2 enemies.|Gagnez 12 PV maximum. Gagnez 1 de Bouclier si la hache touche au moins 2 ennemis à la fois.
Live Fault|Faille vive|Reduce the Cooldown of @P by 8%. Its hits delay lesser enemies’ next action by at least 1.65 s.|Réduisez la recharge de @P de 8 %. Les ennemis mineurs touchés attendent au moins 1,65 s avant leur prochaine action.
Cleaver|Fendoir|Your axe reaches 0.7 m farther.|La hache porte 0,7 m plus loin.
Ironhide|Peau d’acier|Hitting 3 or more enemies in one swing grants 7 Shield instead of 3.|Frapper au moins 3 ennemis à la fois donne 7 de Bouclier au lieu de 3.
Rupture|Rupture|Increase the damage of @P by 20%.|Augmentez de 20 % les dégâts de @P.
Hamstring|Coupe-jarret|Axe hits delay lesser enemies’ next action by at least 1.4 s.|Les ennemis mineurs frappés par la hache attendent au moins 1,4 s avant leur prochaine action.
Anchor|Ancrage|@T grants 3 Shield per enemy hit, up to 12.|@T donne 3 de Bouclier par ennemi touché, jusqu’à 12.
Stone Call|Appel du roc|The first 5 eruptions of @P pull ordinary enemies towards each eruption instead of pushing them away.|Les 5 premières éruptions de @P attirent les ennemis ordinaires vers leur centre au lieu de les repousser.
Siegebreaker|Brise-siège|Your axe deals 35% more melee damage to elites and bosses.|La hache inflige 35 % de dégâts de mêlée en plus aux élites et aux chefs.
Counterweight|Contrepoids|With at least 10 Shield, Dodge reduces its own Cooldown by 0.5 s.|Avec au moins 10 de Bouclier, l’Esquive réduit sa propre recharge de 0,5 s.
Kiln|Fournaise|The last eruption of @P deals 40 extra damage and applies Burn for 5 s.|La dernière éruption de @P inflige 40 dégâts de plus et applique Brûlure 5 s.

High Shot|Tir haut|Add 5 points of Critical Strike Chance. Weapon arrows deal 15% more damage from beyond 6 m on impact.|Gagnez 5 points de chance de Coup critique. Vos tirs d’arme infligent 15 % de dégâts en plus à plus de 6 m à l’impact.
Forest Stride|Élan des bois|Raise maximum HP by 12. Gain Haste for 0.6 s on Dodge.|Gagnez 12 PV maximum. L’Esquive donne Hâte 0,6 s.
Open Season|Chasse ouverte|Reduce the Cooldown of @P by 8%. Each volley that hits a foe again in this cast reduces the Cooldown of @T by 0.3 s.|Réduisez la recharge de @P de 8 %. Chaque salve qui retouche une cible du même lancement réduit la recharge de @T de 0,3 s.
Silver Tip|Pointe d’argent|Your arrows pierce 6 enemies instead of 4.|Vos flèches traversent 6 ennemis au lieu de 4.
Light Step|Pas léger|Gain 3 Shield when you Dodge.|Gagnez 3 de Bouclier au départ de l’Esquive.
Deep Roots|Racines profondes|Increase the radius of @P by 25%.|Augmentez le rayon de @P de 25 %.
Needlepoint|Aiguille|After piercing an enemy, weapon arrows deal 30% more damage for the rest of their flight.|Après avoir traversé une cible, vos tirs d’arme infligent 30 % de dégâts en plus jusqu’à la fin du vol.
Withdrawal|Repli|Dodge applies Mark for 2 s within 4 m of your starting point.|L’Esquive applique Marque 2 s à 4 m du départ.
Hunter’s Signal|Signal de chasse|Each volley of @P applies Mark for 3.5 s instead of 1.45 s.|Chaque salve de @P applique Marque 3,5 s au lieu de 1,45 s.
Lynx Eye|Œil du lynx|Critical Strikes apply Mark for 3 s.|Les Coups critiques appliquent Marque 3 s.
Parting Shot|Tir de fuite|Dodge fires 3 arrows behind you for 32 damage each.|L’Esquive tire 3 flèches derrière vous pour 32 dégâts chacune.
Steel Rain|Pluie d’acier|@P deals 20 extra damage to enemies already affected by Mark.|@P inflige 20 dégâts de plus aux cibles déjà sous Marque.

First Spark|Étincelle|Add 5 points of Critical Strike Chance. Critical Strikes reduce the Cooldown of @T by 0.2 s.|Gagnez 5 points de chance de Coup critique. Chaque Coup critique réduit la recharge de @T de 0,2 s.
Veiled Step|Pas voilé|Raise maximum HP by 12. Dodge reduces the Cooldown of @P by 0.4 s.|Gagnez 12 PV maximum. L’Esquive réduit la recharge de @P de 0,4 s.
Conduit|Conduit|Reduce the Cooldown of @P by 8%. Travel at least 4 m with @P to reduce the Cooldown of @T by 1.5 s.|Réduisez la recharge de @P de 8 %. Parcourez au moins 4 m avec @P pour réduire la recharge de @T de 1,5 s.
Kindred Orb|Orbe jumeau|Fire 3 converging orbs per attack instead of 2.|Chaque attaque tire 3 orbes convergents au lieu de 2.
Star Veil|Voile stellaire|Gain 8 Shield on arrival with @P.|Gagnez 8 de Bouclier à l’arrivée de @P.
Zenith|Zénith|Increase the range of @P from 11 m to 15 m.|Portez la distance de @P de 11 m à 15 m.
Paired Orbs|Orbes jumeaux|Gain 1 Shield when 2 consecutive orbs hit the same enemy within 0.5 s.|Gagnez 1 de Bouclier quand 2 orbes consécutifs touchent le même ennemi en 0,5 s.
Pale Trail|Sillage pâle|On departure, @P deals 32 damage within 4 m and pushes lesser enemies back.|Au départ, @P inflige 32 dégâts sur 4 m et repousse les ennemis mineurs.
Wild Arc|Arc instable|Add 3 hits to the maximum chain length of @T.|Augmentez de 3 le nombre maximal d’impacts de @T.
Deep Aether|Éther profond|Hit one enemy with 2 consecutive auto-attack orbs within 0.5 s. The second deals 30% more damage.|Si 2 orbes d’attaque automatique consécutifs touchent la même cible en 0,5 s, le second inflige 30 % de dégâts en plus.
Astral Retreat|Retraite astrale|@P resets Dodge when you depart.|@P réarme l’Esquive au départ.
Resonance|Résonance|@P chains Lightning at the destination up to 4 times for 50 damage per hit.|À destination de @P, la Foudre frappe jusqu’à 4 fois pour 50 dégâts par impact.

First Light|Première lueur|Add 5 points of Critical Strike Chance. Your hammer reaches 0.4 m farther.|Gagnez 5 points de chance de Coup critique. Le marteau porte 0,4 m plus loin.
Asylum|Asile|Raise maximum HP by 12. Dodge while @P is active to gain 4 Shield.|Gagnez 12 PV maximum. Esquivez pendant @P pour gagner 4 de Bouclier.
Prayer|Prière|Reduce the Cooldown of @P by 8%. Each pulse while you are inside the halo reduces the Cooldown of @T by 0.25 s.|Réduisez la recharge de @P de 8 %. Chaque pulsation reçue dans le halo réduit la recharge de @T de 0,25 s.
Sunhammer|Marteau solaire|Increase your hammer’s base melee damage by 30%.|Augmentez de 30 % les dégâts de base du marteau en mêlée.
Sanctuary|Sanctuaire|Inside @P, gain 3 extra Shield per pulse.|Dans le halo de @P, gagnez 3 de Bouclier de plus par pulsation.
Radiance|Clarté|Increase the radius of @P by 20%.|Augmentez le rayon de @P de 20 %.
Reckoning|Jugement|Your hammer deals 30% more melee damage to burning enemies.|Le marteau inflige 30 % de dégâts de mêlée en plus aux ennemis en feu.
Shared Vow|Vœu commun|@T grants 9 Shield to each hero in range, including you.|@T donne 9 de Bouclier à chaque héros à portée, vous compris.
Sunrise|Soleil levant|The first pulse of @P applies Burn for 7 s.|La première pulsation de @P applique Brûlure 7 s.
Holy Ash|Cendres sacrées|Melee Critical Strikes apply Burn for 7 s.|Les Coups critiques en mêlée appliquent Brûlure 7 s.
Witness|Témoin|Dodge during @P to restore 4 HP to you and allies within 5 m of your starting point.|Esquivez pendant @P pour rendre 4 PV à vous et aux alliés à 5 m du départ.
Eventide|Crépuscule|The final pulse of @P deals 85 extra damage.|La dernière pulsation de @P inflige 85 dégâts de plus.

Rend|Entaille|Add 5 points of Critical Strike Chance. Below 50% HP, deal 15% more melee damage.|Gagnez 5 points de chance de Coup critique. Sous 50 % de PV, infligez 15 % de dégâts de mêlée en plus.
Last Gasp|Sursaut|Raise maximum HP by 12. Dodge below 50% HP to gain 3 Shield.|Gagnez 12 PV maximum. Esquivez sous 50 % de PV pour gagner 3 de Bouclier.
Glory|Soif de gloire|Reduce the Cooldown of @P by 8%. When it starts, gain Haste for 1 s.|Réduisez la recharge de @P de 8 %. Son lancement donne Hâte 1 s.
Twin Axes|Haches jumelles|Your axes reach 0.3 m farther. Increase base weapon damage by 15%.|Les haches portent 0,3 m plus loin. Augmentez les dégâts de base de l’arme de 15 %.
Second Blood|Second sang|Dodge restores 2 HP, or 4 HP during @T.|L’Esquive rend 2 PV, ou 4 PV pendant @T.
Banquet|Banquet|@P deals 20% more damage and reduces the Cooldown of @T by 1 s when cast.|@P inflige 20 % de dégâts en plus et réduit la recharge de @T de 1 s au lancement.
Savagery|Sauvagerie|Each melee Critical Strike reduces your Dodge Cooldown by 0.18 s.|Chaque Coup critique en mêlée réduit la recharge de l’Esquive de 0,18 s.
Wolf Hide|Peau de loup|Use @T below 60% HP to gain 12 Shield.|Utilisez @T sous 60 % de PV pour gagner 12 de Bouclier.
Blood Fangs|Crocs sanglants|@P deals 18 extra damage to enemies below 50% HP.|@P inflige 18 dégâts de plus aux ennemis sous 50 % de PV.
White Fury|Furie blanche|Deal 25% more melee damage to enemies below 50% HP.|Infligez 25 % de dégâts de mêlée en plus aux ennemis sous 50 % de PV.
Wild Heart|Cœur sauvage|@T restores 8 HP and resets Dodge when used.|Le lancement de @T rend 8 PV et réarme l’Esquive.
Moon Hunt|Chasse au clair de lune|@T deals 44 damage within 6 m and pushes lesser enemies back.|@T inflige 44 dégâts sur 6 m et repousse les ennemis mineurs.

Deep Cold|Gel persistant|Add 5 points of Critical Strike Chance. Trident hits apply Chill for 2 s instead of 1.25 s.|Gagnez 5 points de chance de Coup critique. Le trident applique Givre 2 s au lieu de 1,25 s.
Snowstep|Pas de neige|Raise maximum HP by 12. Dodge applies Chill for 1.5 s within 3 m.|Gagnez 12 PV maximum. L’Esquive applique Givre 1,5 s sur 3 m.
Short Winter|Hiver bref|Reduce the Cooldown of @P by 8%. Each wave that blocks a shot reduces the Cooldown of @T by 0.5 s.|Réduisez la recharge de @P de 8 %. Chaque vague qui bloque un tir réduit la recharge de @T de 0,5 s.
Ice Fang|Dent de glace|Trident shots deal 15% more base damage. The centre shard pierces 2 enemies instead of 1.|Les tirs du trident gagnent 15 % de dégâts de base. L’éclat central traverse 2 ennemis au lieu de 1.
Icebound|Givre protecteur|@T grants 6 Shield instead of 4 for each of the first 3 chilled enemies hit.|@T donne 6 de Bouclier au lieu de 4 pour chacune des 3 premières cibles givrées touchées.
Long Winter|Long hiver|@P deals 20% more damage. Its first wave applies Chill for 5 s.|@P inflige 20 % de dégâts en plus. Sa première vague applique Givre 5 s.
Prism|Prisme|A Critical Strike against a chilled enemy applies Chill for 2 s within 3 m of it.|Un Coup critique sur une cible givrée applique Givre 2 s sur 3 m autour d’elle.
Still Winter|Hiver tranquille|@T reduces your Dodge Cooldown by 0.4 s per chilled enemy hit, up to 1.2 s.|@T réduit la recharge de l’Esquive de 0,4 s par ennemi givré touché, jusqu’à 1,2 s.
Aftershocks|Éclats tardifs|When @T damages a chilled enemy, renew Chill for 5 s.|Quand @T blesse une cible givrée, renouvelez Givre pour 5 s.
Erosion|Érosion|Trident shots deal 25% more damage to chilled enemies.|Les tirs du trident infligent 25 % de dégâts en plus aux ennemis givrés.
Pale Dawn|Aube pâle|When @P starts, gain 10 Shield and reset Dodge.|Au début de @P, gagnez 10 de Bouclier et réarmez l’Esquive.
Razor Mist|Brume coupante|@P deals 25 extra damage to chilled enemies.|@P inflige 25 dégâts de plus aux cibles givrées.

Long Harvest|Longue moisson|Add 5 points of Critical Strike Chance. Your scythe reaches 0.4 m farther.|Gagnez 5 points de chance de Coup critique. La faux porte 0,4 m plus loin.
Grave Step|Pas funèbre|Raise maximum HP by 12. Dodge applies Mark for 2 s within 3 m.|Gagnez 12 PV maximum. L’Esquive applique Marque 2 s sur 3 m.
Dark Hour|Heure sombre|Reduce the Cooldown of @P by 8%. On cast, reduce the Cooldown of @T by 0.5 s per enemy already marked in the area, up to 2 s.|Réduisez la recharge de @P de 8 %. Au lancement, réduisez la recharge de @T de 0,5 s par ennemi déjà marqué dans la zone, jusqu’à 2 s.
Silver Scythe|Faux d’argent|The scythe deals 15% more base damage. Its melee hits apply Mark for 3.5 s instead of 2.4 s.|La faux gagne 15 % de dégâts de base. En mêlée, elle applique Marque 3,5 s au lieu de 2,4 s.
Soul Mist|Brume vitale|When Dodge starts, gain 2 Shield per marked enemy within 3 m, up to 6.|Au départ de l’Esquive, gagnez 2 de Bouclier par ennemi marqué à 3 m, jusqu’à 6.
Vortex of Souls|Vortex des âmes|@P deals 20% more damage and applies Mark for 2 s on the first pulse.|@P inflige 20 % de dégâts en plus et applique Marque 2 s à la première pulsation.
Duel|Tête-à-tête|The scythe deals 25% more melee damage to elites and bosses.|La faux inflige 25 % de dégâts de mêlée en plus aux élites et aux chefs.
Ransom|Rançon|@T grants 8 Shield instead of 5 per marked enemy hit, up to 32.|@T donne 8 de Bouclier au lieu de 5 par cible marquée touchée, jusqu’à 32.
Eclipse|Éclipse|@P adds 14 damage against marked enemies before the Mark multiplier.|@P ajoute 14 dégâts contre les ennemis marqués avant le multiplicateur de Marque.
Dark Harvest|Sombre récolte|Each melee hit against a marked enemy reduces the Cooldown of @T by 0.15 s.|Chaque coup de mêlée sur un ennemi marqué réduit la recharge de @T de 0,15 s.
Secret Passage|Passage secret|@T resets Dodge and grants Haste for 1.5 s.|@T réarme l’Esquive et donne Hâte 1,5 s.
Final Verdict|Jugement dernier|@T renews Mark for 5 s on marked enemies.|@T renouvelle Marque pour 5 s sur les cibles marquées.

Grave Ink|Encre funéraire|Add 5 points of Critical Strike Chance. Each Critical Strike reduces the Cooldown of @P by 0.3 s.|Gagnez 5 points de chance de Coup critique. Chaque Coup critique réduit la recharge de @P de 0,3 s.
Bone Ward|Garde d’os|Raise maximum HP by 12. Dodge grants 1 Shield per active Skeleton.|Gagnez 12 PV maximum. L’Esquive donne 1 de Bouclier par Squelette actif.
Grave Command|Ordre funèbre|Reduce the Cooldown of @P by 8%. Each new Skeleton it raises reduces the Cooldown of @T by 0.4 s. Excludes renewals.|Réduisez la recharge de @P de 8 %. Chaque nouveau Squelette levé par @P réduit la recharge de @T de 0,4 s. Les renouvellements sont exclus.
Ancient Rod|Sceptre ancien|Auto-attack bolts deal 15% more base damage and pierce one additional enemy.|Les tirs d’attaque automatique gagnent 15 % de dégâts de base et traversent un ennemi de plus.
Night March|Marche noire|Dodge advances each Skeleton’s next attack by 0.4 s.|L’Esquive avance la prochaine attaque de chaque Squelette de 0,4 s.
Pale Host|Ost blême|Skeleton attacks deal 20% more damage and repeat every 0.65 s instead of 0.75 s.|Les Squelettes infligent 20 % de dégâts en plus et attaquent toutes les 0,65 s au lieu de 0,75 s.
Epitaph|Épitaphe|Auto-attack bolts deal 30% more damage to the enemy currently targeted by your order.|Les tirs d’attaque automatique infligent 30 % de dégâts en plus à la cible de votre ordre en cours.
Flesh Pact|Pacte de chair|@T grants 4 Shield per active Skeleton before any sacrifice.|@T donne 4 de Bouclier par Squelette actif avant tout sacrifice.
Mass Grave|Fosse commune|After @T resolves, raise 1 Skeleton for 4 s.|Après @T, levez 1 Squelette pour 4 s.
Master’s Will|Volonté du maître|When a Skeleton hits the target of your order, reduce the Cooldown of @T by 0.15 s.|Quand un Squelette frappe la cible de votre ordre, réduisez la recharge de @T de 0,15 s.
Recall|Rappel|@P restores 2 HP per Skeleton raised.|@P rend 2 PV par Squelette levé.
Charred Bones|Os calcinés|Each Skeleton blast from @T deals 42 extra damage within the same radius.|Chaque explosion de Squelette de @T inflige 42 dégâts de plus dans le même rayon.
""")
META = lines("""
Breastplate|Cuirasse|Start each run with 10 more maximum HP and 10 more HP.|Commencez chaque partie avec 10 PV de plus et un maximum augmenté de 10 PV.
Talisman|Talisman|Start each run with 12 Shield.|Commencez chaque partie avec 12 de Bouclier.
Greaves|Grèves|Gain 7% of your base Movement Speed.|Gagnez 7 % de votre vitesse de déplacement de base.
Compass|Boussole|Reduce your Dodge Cooldown by 8%.|Réduisez la recharge de l’Esquive de 8 %.
Steel|Acier|Add 1 base damage to each shot and 2 to each melee hit.|Ajoutez 1 dégât de base par tir et 2 par coup de mêlée.

Glyph|Glyphe|Increase your base Power damage by 20%.|Augmentez de 20 % les dégâts de base de votre pouvoir.
Signet|Cachet|Each shrine grants the party 2 extra shards.|Chaque autel donne 2 éclats supplémentaires au groupe.
Grimoire|Grimoire|The first level gained in the act requires one sixth less XP for the party.|Le premier niveau gagné dans l’acte demande un sixième d’XP en moins au groupe.
Threshold|Lisière|Gain 1 s of Invulnerability when a beacon or crypt encounter starts nearby.|Gagnez 1 s d’Invulnérabilité au début d’un combat de relais ou de crypte à proximité.
Spearhead|Fer de lance|Gain Haste for 3 s when a beacon or crypt encounter starts nearby.|Gagnez Hâte 3 s au début d’un combat de relais ou de crypte à proximité.

Balm|Baume|Recover 5 extra HP when a beacon lights.|Récupérez 5 PV supplémentaires à l’activation d’un relais.
Scale|Écaille|After taking a hit, gain 0.95 s of Invulnerability instead of 0.76 s.|Après un coup reçu, gagnez 0,95 s d’Invulnérabilité au lieu de 0,76 s.
Golden Hourglass|Sablier d’or|Reduce your Power Cooldown by 10%.|Réduisez la recharge de votre pouvoir de 10 %.
Beacon|Fanal|Guarantee a second shrine at every beacon and in the crypt.|Un deuxième autel est garanti à chaque relais et dans la crypte.
Inkwell|Encrier|Each elite grants the party 3 extra XP.|Chaque élite rapporte 3 XP supplémentaires au groupe.

Golden Dagger|Dague d’or|Add 5 percentage points to your Critical Strike Chance.|Ajoutez 5 points à votre chance de Coup critique.
Arrow|Flèche|Gain 15% of your base projectile speed.|Gagnez 15 % de la vitesse de base de vos projectiles.
Daybreak|Aurore|When a major guardian falls, recover HP equal to your maximum HP.|À la mort d’un gardien majeur, récupérez autant de PV que votre maximum.
Reliquary|Reliquaire|When your Power starts, it also intercepts enemy shots within 4 m of you.|Au lancement, votre pouvoir intercepte aussi les tirs ennemis à moins de 4 m de vous.
Imperial Crown|Couronne impériale|Your first level gained uses the enhanced draw.|Le premier niveau gagné utilise le tirage amélioré.
""")

# Piece order follows gearIndex. Never renumber the legacy reliquary.
TROPHIES = lines('''
Heartwood|Cœur de sève|Dodge restores 3 HP.|L’Esquive rend 3 PV.
''')

GEAR = lines("""
Cinderwake|Sillage de braise|Every 4th auto-attack hit applies Burn for 3 s within {n} m of the target.|Chaque 4e impact d’attaque automatique applique Brûlure 3 s à {n} m de la cible.
Rimebreaker|Brise-givre|Every 4th auto-attack hit applies Chill for 2 s within {n} m of the target.|Chaque 4e impact d’attaque automatique applique Givre 2 s à {n} m de la cible.
Gravecall|Appel des tombes|After 7 auto-attack hits, recover {hp} HP and deal {area} damage within 3 m of the target. Cooldown 2 s.|Après 7 impacts d’attaque automatique, récupérez {hp} PV et infligez {area} dégâts à 3 m de la cible. Recharge 2 s.
Stormcrest|Cimier d’orage|Weapon Critical Strikes chain Lightning to up to {n} other enemies for 23 damage each. Cooldown 1.5 s.|Sur Coup critique d’arme, la Foudre frappe jusqu’à {n} autres cibles pour 23 dégâts chacune. Recharge 1,5 s.
Iron Vigil|Veille de fer|Gain {n} Shield on a weapon Critical Strike. Cooldown 2 s.|Sur Coup critique d’arme, gagnez {n} de Bouclier. Recharge 2 s.
The Far Eye|L’Œil lointain|Auto-attack hits from over 7 m away apply Mark for {n} s.|À plus de 7 m, vos impacts d’attaque automatique appliquent Marque pour {n} s.
Ashen Heart|Cœur de cendre|When hit, apply Burn for 4 s within {n} m of you.|Quand vous subissez un coup, appliquez Brûlure 4 s à {n} m de vous.
The Fourth Wall|Le quatrième mur|Gain {n} Shield every 4th kill.|Toutes les 4 éliminations, gagnez {n} de Bouclier.
Shroud of Ink|Suaire d’encre|When hit, apply Mark for 3 s within {n} m of you.|Quand vous subissez un coup, appliquez Marque 3 s à {n} m de vous.
Firewalk|Pas de feu|Dodge applies Burn for 3 s within {n} m of you.|L’Esquive applique Brûlure 3 s à {n} m de vous.
Winterstride|Foulée d’hiver|Dodge applies Chill for 2 s within {n} m of you.|L’Esquive applique Givre 2 s à {n} m de vous.
Undertow|Ressac noir|Dodge pulls lesser enemies within {n} m and applies Mark to them for 2 s.|L’Esquive attire les ennemis mineurs à {n} m et leur applique Marque 2 s.
Votive Band|Anneau votif|{technique} fires {n} homing sparks for 18 base damage each.|{technique} projette {n} étincelles guidées de 18 dégâts de base chacune.
Glacier’s Seal|Sceau du glacier|{power} applies Chill for 2 s and deals 29 damage within {n} m of you.|{power} applique Givre 2 s et inflige 29 dégâts à {n} m de vous.
Hunter’s Moon|Lune de chasse|Kill an enemy within 4 m to gain Haste for {n} s. Cooldown 4 s.|Tuez un ennemi à 4 m ou moins pour gagner Hâte {n} s. Recharge 4 s.
Sun Brand|Fer solaire|{power} applies Mark for 4 s to burning enemies within {n} m of you.|{power} applique Marque 4 s aux ennemis en feu à {n} m de vous.
Saint’s Knot|Nœud du saint|Gain {n} Shield when you use {technique}.|À l’activation de {technique}, gagnez {n} de Bouclier.
Bell of Storms|Cloche des tempêtes|{technique} chains Lightning up to {n} times for 26 damage per hit.|Avec {technique}, la Foudre frappe jusqu’à {n} fois pour 26 dégâts par impact.
Hollow Reliquary|Reliquaire creux|Bone pickups deal {blast} damage within 2 m. These kills leave no Bones. {technique} grants {ward} Shield per Bone detonated, up to {cap}.|Ramasser un Os inflige {blast} dégâts sur 2 m. Les victimes ne laissent aucun Os. {technique} donne {ward} de Bouclier par Os détoné, maximum {cap}.
Lantern hook|Crochet des veilleurs|Every 4th auto-attack hit applies Mark for 3 s within 3 m. Gain 5 Shield if the target has Chill.|Chaque 4e impact d’attaque automatique applique Marque 3 s sur 3 m. Gagnez 5 de Bouclier si la cible est sous Givre.
Debt collector|Collecteur|Weapon Critical Strikes reduce the Cooldown of {power} by 0.35 s, or 1 s against Mark. Cooldown 2 s.|Un Coup critique d’arme réduit la recharge de {power} de 0,35 s, ou de 1 s sur cible marquée. Recharge 2 s.
Mirror mail|Mailles miroir|When Shield absorbs damage, reduce your Dodge Cooldown by 0.65 s.|Si le Bouclier absorbe des dégâts, réduisez la recharge de l’Esquive de 0,65 s.
Night patrol|Ronde de nuit|Dodge while {power} is on Cooldown to gain 5 Shield.|Pendant la recharge de {power}, l’Esquive donne 5 de Bouclier.
Drawbridge|Pont-levis|During Dodge Cooldown, {power} pulls lesser enemies within 6 m and applies Mark to them for 3 s.|Pendant la recharge de l’Esquive, {power} attire les ennemis mineurs à 6 m et leur applique Marque 3 s.
Coal tooth|Croc de houille|Every 4th auto-attack hit applies Burn for 3 s. Against Mark, also reduce the Cooldown of {technique} by 0.8 s.|Chaque 4e impact d’attaque automatique applique Brûlure 3 s. Sur cible marquée, réduisez aussi la recharge de {technique} de 0,8 s.
Furnace crown|Couronne du four|Weapon Critical Strikes apply Burn for 3 s within 2 m of the target, or 5 m with Shield. Cooldown 2 s.|Un Coup critique d’arme applique Brûlure 3 s à 2 m de la cible, ou 5 m sous Bouclier. Recharge 2 s.
Heartwood Plate|Plastron de cœur|When hit without Shield, gain Haste for 0.8 s.|Quand vous subissez un coup sans Bouclier, gagnez Hâte 0,8 s.
Flint heels|Talons de silex|Dodge grants 4 Shield. With Shield, apply Burn for 3 s within 5 m instead.|L’Esquive donne 4 de Bouclier. Déjà sous Bouclier, appliquez plutôt Brûlure 3 s sur 5 m.
Solstice|Solstice|Below 50% HP, {power} restores 10 HP. Otherwise, apply Burn for 4 s within 5 m of you.|Sous 50 % de PV, {power} rend 10 PV. Sinon, appliquez Brûlure 4 s à 5 m de vous.
Firebird|Oiseau de feu|{technique} applies Burn for 3 s within 4 m. With Haste, also reduce the Cooldown of {power} by 2 s.|{technique} applique Brûlure 3 s sur 4 m. Sous Hâte, réduisez aussi la recharge de {power} de 2 s.
Sleet|Grésil|Every 4th auto-attack hit applies Chill for 2 s within 3 m. Against Burn, reduce your Dodge Cooldown by 1 s.|Chaque 4e impact d’attaque automatique applique Givre 2 s sur 3 m. Sur cible en feu, réduisez la recharge de l’Esquive de 1 s.
Cold forge|Forge froide|Weapon Critical Strikes apply Chill for 2 s within 2 m. Gain 4 Shield against Burn. Cooldown 2 s.|Un Coup critique d’arme applique Givre 2 s sur 2 m. Sur cible en feu, gagnez 4 de Bouclier. Recharge 2 s.
Breakwater|Brise-lames|When Shield absorbs damage, apply Chill for 2 s within 4 m of you.|Si le Bouclier absorbe des dégâts, appliquez Givre 2 s à 4 m de vous.
Ice crossing|Passe des glaces|Dodge reduces the Cooldown of {technique} by 1.2 s.|L’Esquive réduit la recharge de {technique} de 1,2 s.
Hailstone|Grêlon|{power} applies Chill for 2 s within 5 m of you. With Shield, also reduce the Cooldown of {technique} by 2 s.|{power} applique Givre 2 s à 5 m de vous. Sous Bouclier, réduisez aussi la recharge de {technique} de 2 s.
Silent watch|Guet silencieux|{technique} grants 7 Shield. With Shield, apply Mark for 3 s within 7 m instead.|{technique} donne 7 de Bouclier. Déjà sous Bouclier, appliquez plutôt Marque 3 s sur 7 m.
""")
GEAR_EXTRA = lines("""
After 7 auto-attack hits, raise {n} Skeletons for 4 s at the target. Cooldown 2 s.|Après 7 impacts d’attaque automatique, levez {n} Squelettes pour 4 s sur la cible. Recharge 2 s.
Bleed also grants {n} HP of Lifesteal once per tick.|Saignement donne aussi {n} PV de Vol de vie une fois par pulsation.
Only the Necromancer can use the Bone effect. The other bonuses still apply.|Seul le Nécromancien peut utiliser l’effet des Os. Les autres bonus restent actifs.
Your hammer cannot reach beyond 7 m. The other bonuses still apply.|Votre marteau ne porte pas au-delà de 7 m. Les autres bonus restent actifs.
""")
# By slot and family. The legendary action requires an active imprint.
LEGEND = lines("""
{power} applies Burn for 3 s within 3 m of its target.|{power} applique Brûlure 3 s à 3 m du point visé.
{power} applies Mark for 2 s within 4 m of its target.|{power} applique Marque 2 s à 4 m du point visé.
{power} deals 32 damage and applies Chill for 2 s within 3 m of its target.|{power} inflige 32 dégâts et applique Givre 2 s à 3 m du point visé.
{technique} applies Mark for 3 s within 3 m of the nearest foe up to 12 m away.|{technique} applique Marque 3 s à 3 m de la cible la plus proche à 12 m ou moins.
{technique} applies Chill for 2 s within 5 m.|{technique} applique Givre 2 s sur 5 m.
{technique} spends 5 Shield if available to push foes back and deal 60 damage within 5 m.|Avec {technique}, dépensez 5 de Bouclier si possible pour repousser et infliger 60 dégâts sur 5 m.
Dodge below 50% HP to gain 6 Shield.|Sous 50 % de PV, l’Esquive donne 6 de Bouclier.
Dodge spends 4 Shield if available to restore 3 HP.|L’Esquive dépense 4 de Bouclier si possible pour rendre 3 PV.
Dodge grants 3 Shield to allies within 8 m, or 2 to you in solo.|L’Esquive donne 3 de Bouclier aux alliés à 8 m, ou 2 à vous en solo.
{power} pulls lesser enemies within 5 m and applies Mark to them for 1.5 s.|{power} attire les ennemis mineurs à 5 m et leur applique Marque 1,5 s.
{power} deals 22 damage within 4 m and pushes lesser foes back.|{power} inflige 22 dégâts sur 4 m et repousse les ennemis mineurs.
{power} restores 5 HP. At full HP, reduce Dodge Cooldown by 0.6 s instead.|{power} rend 5 PV. À tous vos PV, réduisez plutôt la recharge de l’Esquive de 0,6 s.
{technique} applies Burn for 2 s within 4 m.|{technique} applique Brûlure 2 s sur 4 m.
{technique} grants 9 Shield. With Shield, reduce the Cooldown of {power} by 1 s instead.|{technique} donne 9 de Bouclier. Sous Bouclier, réduisez plutôt la recharge de {power} de 1 s.
{technique} deals 24 damage within 3 m of one active Skeleton.|{technique} inflige 24 dégâts à 3 m d’un Squelette actif.
Dodge applies Chill for 2 s within 2.5 m.|L’Esquive applique Givre 2 s sur 2,5 m.
Dodge applies Burn for 3 s to the nearest enemy within 7 m.|L’Esquive applique Brûlure 3 s à l’ennemi le plus proche à 7 m ou moins.
Below 50% HP, Dodge reduces the Cooldown of {technique} by 0.7 s. Otherwise, reduce that of {power} by 0.35 s.|Sous 50 % de PV, l’Esquive réduit la recharge de {technique} de 0,7 s. Sinon, celle de {power} de 0,35 s.
""")

# The Eclipse ring has a separate origin for the Necromancer.
RING_OTHER = lines("""
{technique} deals 24 damage within 3 m of the nearest enemy up to 10 m away.|{technique} inflige 24 dégâts sur 3 m autour de l’ennemi le plus proche à 10 m ou moins.
""")
LEGEND_SLOT = lines("""
Deal 25% more damage to foes below 30% HP.|Infligez 25 % de dégâts en plus aux cibles sous 30 % de PV.
Critical Strikes deal 25% more damage.|Les Coups critiques infligent 25 % de dégâts en plus.
Dodge grants 3 Shield.|L’Esquive donne 3 de Bouclier.
Reduce Dodge Cooldown by 25%.|Réduisez la recharge de l’Esquive de 25 %.
At 50% HP or less, multiply Attack Speed by 1.25.|À 50 % de PV ou moins, multipliez la vitesse d’attaque par 1,25.
{technique} restores 6 HP.|{technique} rend 6 PV.
""")
SET_RULES = lines("""
Deal 8% more damage.|Infligez 8 % de dégâts en plus.
Kills reduce the Cooldown of {power} by 0.15 s.|Chaque élimination réduit la recharge de {power} de 0,15 s.
Take 8% less damage.|Subissez 8 % de dégâts en moins.
Dodge grants 5 Shield.|L’Esquive donne 5 de Bouclier.
Reduce the Cooldown of {power} by 8%.|Réduisez la recharge de {power} de 8 %.
{power} deals 25% more damage.|{power} inflige 25 % de dégâts en plus.
""")
def item_ui():
    def pair(en,fr):
        assert en and fr and sorted(re.findall(r'{\w+}',en))==sorted(re.findall(r'{\w+}',fr))
        return f'lang(TEXT("{en}"),TEXT("{fr}"))'
    assert len(LEGEND_SLOT)==len(SET_RULES)==6 and len(RING_OTHER)==1
    assert (len(GEAR),len(GEAR_EXTRA),len(LEGEND))==(36,4,18)
    lines=["// Generated by Tools/Rulebook.py. Names and rules are keyed by saved model ID."]
    for name,table in (("itemTitle",[r[:2] for r in GEAR]),("itemRule",[r[2:] for r in GEAR]+GEAR_EXTRA),("starRule",LEGEND+RING_OTHER),
                       ("gradeRule",LEGEND_SLOT),("setRule",SET_RULES),
                       ("trophyTitle",[r[:2] for r in TROPHIES]),("trophyRule",[r[2:] for r in TROPHIES])):
        lines.extend([f'const TCHAR* {name}(int id)const{{','    switch(id){'])
        lines.extend(f"    case {i}:return {pair(*row)};" for i,row in enumerate(table))
        lines.extend(['    default:return TEXT("");','    }','}'])
    return "\n".join(lines)+"\n"

# Legacy arena IDs can still be loaded from earlier runs. These are
# separate from starting gear, class arts and the Act I forge.
OATHS = lines("""
Stillness|Calme|No active oath.|Aucun serment actif.
Oath of the Stag|Serment du cerf|Gain 32% Movement Speed. Dodge Cooldown is 20% longer.|Gagnez 32 % de vitesse de déplacement. La recharge de l’Esquive dure 20 % plus longtemps.
Oath of the Hunt|Serment de la chasse|Using your Power fires 8 homing arrows for 72 damage each. Your shots last 30% less time.|Votre pouvoir lance 8 flèches guidées de 72 dégâts chacune. Vos tirs durent 30 % moins longtemps.
Oath of the Scribe|Serment du scribe|Triple your base Power damage. Your shots deal 25% less damage.|Triplez les dégâts de base de votre pouvoir. Vos tirs infligent 25 % de dégâts en moins.
Oath of Stone|Serment du roc|Take 40% less damage. Lose 20% Movement Speed.|Subissez 40 % de dégâts en moins. Perdez 20 % de vitesse de déplacement.
Oath of the Usurer|Serment de l’usurier|Double XP and shards from kills. Take 30% more damage.|Doublez l’XP et les éclats des éliminations. Subissez 30 % de dégâts en plus.
Oath of the Watcher|Serment du veilleur|Every second, reflect enemy shots within 4 m at double speed for triple damage. Dodge Cooldown is 28% longer.|Chaque seconde, renvoyez les tirs ennemis à 4 m à vitesse double et dégâts triples. La recharge de l’Esquive dure 28 % plus longtemps.
Oath of the Forge|Serment de la forge|Dodge lays 4 mines for 4 s. Each deals 46 damage on contact and 55 within 3 m. Lose 30% base Power damage.|L’Esquive pose 4 mines pour 4 s. Chacune inflige 46 dégâts au contact et 55 sur 3 m. Perdez 30 % des dégâts de base du pouvoir.
Oath of the Duel|Serment du duel|Double Attack Speed while an enemy is within 6 m of you. Otherwise, halve it.|Doublez votre vitesse d’attaque si un ennemi est à moins de 6 m. Sinon, divisez-la par deux.
Oath of the Abyss|Serment du gouffre|Lose all Shield and prevent Shield gain. Every second, deal 72 damage within 9 m and pull lesser enemies towards you.|Perdez tout Bouclier et ne pouvez plus en gagner. Chaque seconde, infligez 72 dégâts sur 9 m et attirez les ennemis mineurs.
""")
RELICS = lines("""
Empty|Aucun objet|Defeat a captain to earn your first choice.|Vainquez un capitaine pour obtenir un premier choix.
Moonfang|Croc de lune|Your weapon’s Critical Strikes deal 35% more damage.|Les Coups critiques de votre arme infligent 35 % de dégâts en plus.
Comet|Comète|Dodge fires 3 homing stars for 32 damage each.|L’Esquive lance 3 étoiles guidées de 32 dégâts chacune.
King’s Hourglass|Sablier du roi|Each kill reduces your Power Cooldown by 0.08 s.|Chaque élimination réduit la recharge de votre pouvoir de 0,08 s.
Sacred Ember|Tison sacré|Auto-attack hits apply Burn for 4 s.|Vos impacts d’attaque automatique appliquent Brûlure pendant 4 s.
Stormbow|Arc de l’orage|Each attack chains Lightning up to twice for 14 damage per hit.|À chaque attaque, la Foudre frappe jusqu’à 2 fois pour 14 dégâts par impact.
Watchman’s Shield|Pavois du veilleur|Take 18% less damage.|Subissez 18 % de dégâts en moins.
Rime Mail|Cotte de givre|When hit, deal 25 damage and apply Chill for 2 s within 6 m.|Quand vous encaissez un coup, infligez 25 dégâts et appliquez Givre 2 s sur 6 m.
Windwings|Ailes du vent|Gain 18% Movement Speed. Reduce Dodge Cooldown by 20%.|Gagnez 18 % de vitesse de déplacement. Réduisez la recharge de l’Esquive de 20 %.
Royal Thorns|Ronces royales|When hit, deal 90 damage within 5 m.|Quand vous encaissez un coup, infligez 90 dégâts sur 5 m.
Crimson Chalice|Calice écarlate|Every 12 kills, recover 4 HP.|Toutes les 12 éliminations, récupérez 4 PV.
Campfire|Feu de camp|Keep both relics and recover 25 HP.|Gardez vos deux reliques et récupérez 25 PV.
""")

def check_names():
    # A duplicate within a locale can silently connect a keyword to the
    # wrong action. Check both directions, including case-only differences.
    school=(SRC/"SchoolDeck.inl").read_text(encoding="utf-8-sig")
    book=re.findall(r'\{"([^"]+)","',school)
    assert len(book)==42
    for j in (0,1):
        names={}
        def register(label,source):
            seen=names.setdefault(label.strip().casefold(),source)
            if seen!=source:raise ValueError(f"Duplicate name {label}: {seen} and {source}")
        for i,n in enumerate(book[j*21:j*21+21]):register(n,("lesson",i))
        for i,hero in enumerate(HEROES):
            for part,title in enumerate(hero[j::2]):register(title,("class",i,part))
        for field in ("ARTS","COMMON","TOOLS","CALLS","PATHS","TALENTS","PASSIVES","META","GEAR","TROPHIES","OATHS","RELICS"):
            for i,row in enumerate(globals()[field]):register(row[j],(field,i))
        for i,w in enumerate(WORDS):register(w[j+1],("glossary",i))


def render(desc,h,lang):
    if h is not None:
        for i,tag in ((2,"@P"),(4,"@T")):
            name=HEROES[h][i+lang]
            if lang and name[0] in "AEIOUYÂÀÉÈÊÎÔŒ":desc=desc.replace("de "+tag,"d’"+tag)
            desc=desc.replace(tag,name)
    assert "@" not in desc and '"' not in desc,desc
    return desc

# Choose the motif by the English rule name, never by the slot it occupies.
# These are drawing instructions, independent of the roll weights and glossary tags.
MOTIFS = {
    "Blast": (
        "Afterbolt|Aftershock|Astral Echo|Bastion Shock|Charred Bones|Crimson Rush|Deep Freeze",
        "Eclipse|Eventide|Grave Tremor|Grounding|Inquisitor|Just Stride|Last Rites|Meteor",
        "Northern lights|Razor Mist|Rupture|Shockwave|Steel Rain|Sun Verdict|Volcanic Maw",
    ),
    "BleedSign": (
        "Last Breath|Open Wound|Razor Thread",
    ),
    "BoneSign": (
        "Boneyard Keeper|Grave Watch",
    ),
    "Book": (
        "Grimoire|Imperial Crown|Inkwell",
    ),
    "Bounce": (
        "Ricochet|Second Burial|Soul Thread",
    ),
    "Brand": (
        "Black Ink|Ferryman|Final Verdict|Flare|Grave Step|Hunter’s Signal|Pyromancy",
        "Shroud of Souls|Sky hunter|Stalk|Veil Gate|Veil Harvest|Vortex of Souls|Wild Hunt",
        "Withdrawal",
    ),
    "Coins": (
        "Oath of the Usurer",
    ),
    "CrystalSign": (
        "Hail Trail|Living Prism",
    ),
    "Elements": (
        "Tempered Steel",
    ),
    "Fan": (
        "Barbed Arrows|Herald Volley|Ice Splinters|Northern Splinters|Spall|Split Shot",
    ),
    "Finish": (
        "Abyss|Blood Fangs|Brittle Ice|Execution|Executioner|Finishing Blow|High Noon",
        "Setting Sun|White Fury",
    ),
    "Flame": (
        "Cinder Arrows|Conductor|Crown|Day Pilgrim|Dragon Blood|Ember Road|Embers|Glass crown",
        "Holy Ash|Kiln|Kindling|Sun Rite|Sun Vigil|Sunrise|Volcanic Hammer|Wispfire",
    ),
    "Frost": (
        "Aftershocks|Astral Mirror|Avalanche|Black Ice|Blizzard eye|Cold Snap|Cold Steel",
        "Deep Cold|Endless Winter|Glacier|Living Snow|Long Winter|Mountain|Prism|Rime",
        "Rime Needles|Rime hunt|Snowstep|Winter’s Bite",
    ),
    "Guard": (
        "Anchor|Asylum|Banner|Bone Ward|Bone reliquary|Circle oath|Cold Iron|Dead Banner",
        "Deep Reserve|Defiance|Final Tribute|Flesh Pact|Forge Bellows|Gatewarden|Glacier Heart",
        "Granite core|Guard Point|High Guard|Ice mirror|Icebound|Incense|Iron Core|Iron Hide",
        "Ironhide|Last Gasp|Light Step|Mana Current|Mirror of Rime|Muster|Mystic Guard",
        "Oath of Stone|Paired Orbs|Pale Dawn|Ransom|Sanctuary|Scrap Iron|Shared Vow|Shield Step",
        "Shroud|Silver Skate|Soul Mist|Star Veil|Storm Rod|Sword Guard|Talisman|Thorn Hedge",
        "Walking Fortress|Watchkeeper|Wolf Hide",
    ),
    "HasteSign": (
        "Back in Stride|Composure|Crimson Wake|Forest Stride|Glory|Momentum|Oath of the Duel",
        "Pack Fury|Rising fury|Secret Passage|Spearhead|Vengeance",
    ),
    "Homing": (
        "Broken Mirror|Curse|Death Debt|Fireflies|Oath of the Hunt|Twin Spirits",
    ),
    "Hourglass": (
        "Battle Madness|Death Watch|Deathless Watch|Hamstring|Hourglass",
    ),
    "InvulnerabilitySign": (
        "Astral Haven|Long Stride|Scale|Shadow passage|Threshold",
    ),
    "LegionSign": (
        "Grave Seed|Lord of Bones|Mass Grave|Night March|Pale Host|Razor Bones|Twin Souls",
        "Wandering Souls",
    ),
    "Life": (
        "Balm|Blood Reaver|Blood Tithe|Breastplate|Daybreak|Feast of Flesh|Glass Fangs",
        "Hospitaller|Life Tithe|Offering|Pale Harvest|Poacher|Ravenous|Recall|Red Widow|Renewal",
        "Resilience|Second Blood|Second Helpings|Soul Harvester|Steady Pulse|Sunbreak|Tribute",
        "Vigor|Wellspring|Wild Heart|Witness|Wolf Hunger",
    ),
    "Orbs": (
        "Afterimage|Binary Star|Deep Aether|Kindred Orb|Twin Nova",
    ),
    "OverhealSign": (
        "Overflowing Grace",
    ),
    "Pierce": (
        "Ancient Rod|Arrow|Fault Line|Hail|Ice Fang|Lion Guard|Mail Piercer|Needlepoint",
        "Silver Tip|Void Shard",
    ),
    "Precision": (
        "Burnished Edge|First Spark|Golden Dagger|Grave Ink|Hawk Eye|Keen Eye|Last Word|Lynx Eye",
        "Savagery",
    ),
    "Pull": (
        "Creeping Briars|Crucible|Drawn Veil|Execution Step|Eye of Winter|Fetters|Funeral march",
        "Giant’s dare|Grave Pull|Gravity Well|Lodestone|Magnetic Step|Oath of the Abyss",
        "Pack Rush|Pilgrim’s Bell|Roundup|Sealed tempest|Singularity|Stone Call|Tidal Pull",
        "Undertow of Ice",
    ),
    "Push": (
        "Breakaway|Fang|Hard Stop|Howl|Iron Footfall|Moon Hunt|Pale Trail|Quake|Reprisal",
        "Royal Lunge|Shield Bash|Twin Fault|Worldbreaker",
    ),
    "Radius": (
        "Deep Roots|Fixed Guard|Grand Circle|Ice shelf|Radiance|Reach|Wandering Sun",
    ),
    "Range": (
        "Cleaver|First Light|High Shot|Long Harvest|Lookout|Swordplay|Twin Axes|Zenith",
    ),
    "Rear": (
        "Backswing|Parting Shot|Rear Guard",
    ),
    "Recovery": (
        "Absolution|Banquet|Conduit|Dark Harvest|Dark Hour|Eternity|Golden Hourglass",
        "Grave Command|Hand Off|Impatience|Iron Circle|Live Fault|Master’s Will|Open Season",
        "Pilgrim’s seal|Prayer|Quick Reprieve|Rally|Second Wind|Short Winter|Wolf’s Step",
    ),
    "Reflect": (
        "Exorcism|Mirrorsteel|Oath of the Watcher|Reflex|Reliquary|Sun Guard",
    ),
    "Revive": (
        "Sun Egg",
    ),
    "Roll": (
        "Astral Retreat|Compass|Counterweight|Covering Fire|Crosswind|Fervor|Hard Landing",
        "Oathwall|Relay Step|Still Winter|Veiled Step|Vow of Swiftness",
    ),
    "Seal": (
        "Stillness",
    ),
    "ShrineSign": (
        "Beacon|Magnet|Sacred Vessel|Signet",
    ),
    "Speed": (
        "Forced March|Greaves|Longshot|Oath of the Stag|Quick Hands",
    ),
    "Spell": (
        "Glyph|Oath of the Scribe",
    ),
    "StackSign": (
        "Blood Duel",
    ),
    "StormBolt": (
        "Arc Overload|Astral Relay|Living anvil|Resonance|Shattered Sky|Slipstream|Storm Ring",
        "Storm Step|Stormblade|Stormfront|Stormweaver|Thunder Oath|Thunderstorm|Wild Arc",
    ),
    "Sweep": (
        "Blade Road|Carnage|Copper Pavise|Hurricane|Steel Orbit",
    ),
    "Trap": (
        "Oath of the Forge|Spring Snare",
    ),
    "Volley": (
        "Basalt Chips|Downpour|Impulse|Rose Window|Thorn Ring|Whirling Axes|Wild Wind",
    ),
    "WeaponSign": (
        "Anvil|Briar Rain|Crosscut|Dead Weight|Duel|Epitaph|Erosion|First Strike",
        "Gravedigger Pact|Kindled Hammer|Reckoning|Rend|Royal Edge|Siegebreaker|Silver Scythe",
        "Spectral Scythe|Steel|Sunhammer",
    ),
    "Wide": (
        "Heavy Tip",
    ),
}


def choice_marks():
    runes={row[0] for row in WORDS}
    assigned={}
    for symbol, rows in MOTIFS.items():
        for line in rows:
            for key in line.split("|"):
                assert key not in assigned, f"Two icons for {key}"
                assigned[key]=symbol if symbol in runes else "Glyph"+symbol

    output=["// Generated by Tools/Rulebook.py from the names of the rules."]
    for i, symbol in enumerate(sorted(set(MOTIFS)-runes),1):
        output.append(f"static constexpr int Glyph{symbol}=-{i};")
    def emit(field, rows, stride, by_hero=False):
        dims=f"[][{stride}]" if by_hero else "[]"
        output.append(f"static constexpr int {field}{dims}={{")
        for i in range(0,len(rows),stride):
            values=", ".join(assigned.pop(row[0]) for row in rows[i:i+stride])
            if by_hero:
                output.append("    {"+values+"}, // "+HEROES[i//stride][0])
            else:
                output.append("    "+values+",")
        output.append("};")
        expected="flight::NPilots" if by_hero else len(rows)
        output.append(f"static_assert(UE_ARRAY_COUNT({field})=={expected});")
    emit("CommonMarks", COMMON, 10)
    emit("ReserveMarks", TOOLS, 2)
    emit("ArtMarks", ARTS, 12, True)
    emit("OriginMarks", TALENTS, 12, True)
    emit("CallingMarks", CALLS, 4, True)
    emit("PathMarks", PATHS, 4, True)
    emit("PassiveMarks", PASSIVES, 6)
    emit("MasteryMarks", META, 5)
    emit("OathMarks", OATHS, 5)
    assert not assigned, f"Unused icons for {list(assigned)}"
    return "\n".join(output)+"\n"

def compile_rules(check=False):
    check_names()
    tables={SRC/"ItemRules.inl":item_ui(), SRC/"ChoiceMarks.inl":choice_marks()}
    def read(path):
        if path not in tables:
            tables[path]=path.read_text(encoding="utf-8-sig")
        return tables[path]

    def replace(file,start,end,value):
        path=SRC/file
        content=read(path)
        a=content.index(start)+len(start)
        b=content.index(end,a)
        tables[path]=content[:a]+value+content[b:]

    def cpp_array(file,header,rows):
        replace(file,header+"={","\n};","\n"+"\n".join(rows))

    registry={}
    def pair(en,fr):
        assert en and fr and registry.setdefault(fr,en)==en, (fr,en,registry[fr])
        assert sorted(re.findall(r"{\w+}",en))==sorted(re.findall(r"{\w+}",fr)),(en,fr)
        return '"'+fr+'"'

    def text(row,h=None):
        en,fr,a,b=row
        return "{"+pair(en,fr)+","+pair(render(a,h,0),render(b,h,1))+"}"

    def grouped(rows):
        assert len(rows)%9==0
        size=len(rows)//9
        return ["    {\n"+"".join("        "+v+",\n" for v in rows[i:i+size])+"    }," for i in range(0,len(rows),size)]

    assert len(HEROES)==9 and len(NATIVE)==27 and len(ARTS)==108
    for j,header in enumerate(("const Text Pilots[]","const PowerDef Powers[]","const Skill Skills[]")):
        # Keep the numerical definitions of Powers and Skills in the simulation.
        old=read(SRC/"Flight.cpp").split(header+"={",1)[1].split("\n};",1)[0]
        suffixes=re.findall(r'\{"[^"]+","[^"]+"([^}]*)}',old)
        assert len(suffixes)==9
        rows=[]
        for h,hero in enumerate(HEROES):
            value=text([*hero[j*2:j*2+2],*initial_native(h*3+j)],h)
            rows.append("    "+value[:-1]+suffixes[h]+"},")
        cpp_array("Flight.cpp",header,rows)

    tables[SRC/"NativeRules.inl"]=native_ui()
    tables[SRC/"HeldRules.inl"]=inventory_rules()
    arts, units, links=[],[],[]
    for i,(en,fr,values,unit,tag,edges,desc,tr) in enumerate(ARTS):
        ranks=[int(x) for x in values.split(",")]
        assert len(ranks)==3 and 0<ranks[0]<ranks[1]<ranks[2]
        assert "{n}" in desc and tag[0] in "WDMPSHKG" and tag[1] in "ADMSCU"
        other=[int(x) for x in edges.split(",")]
        assert other and len(other)==len(set(other)) and all(0<=x<12 and x!=i%12 for x in other),(en,other)
        arts.append("{"+text((en,fr,desc,tr),i//12)+",{"+values+"}}")
        units.append(unit)
        links.append("{'%s','%s',%d,0x%03x}"%(tag[0],tag[1],other[0],sum(1<<j for j in other)))
    cpp_array("Lineages.inl","const ArtDef Arts[NPilots][ClassCards]",grouped(arts))
    def matrix(entries):
        return "".join("        {"+",".join(entries[i:i+12])+"},\n" for i in range(0,len(entries),12))
    replace("OfferReadouts.h","static constexpr ArtMeasure units[][ClassCards]={\n","    };",matrix(units))
    tables[SRC/"ArtLinks.inl"]=("// Generated by Tools/Rulebook.py. Indexed by hero and saved art ID.\n"
        "static constexpr ArtLink ArtLinks[NPilots][ClassCards]={\n"+matrix(links)+"};\n")
    if COMMON:
        assert len(COMMON)==60 and len(TOOLS)==2
        cpp_array("Flight.cpp","const Text Perks[]",["    "+text(row)+"," for row in COMMON])
        cpp_array("Flight.cpp","const Text CommonTools[]",["    "+text(row)+"," for row in TOOLS])
    assert len(OATHS)==10 and len(RELICS)==12
    cpp_array("Flight.cpp","constexpr Text Winds[]",["    "+text(row)+"," for row in OATHS])
    cpp_array("Chronicle.inl","const Text Gear[]",["    "+text(row)+"," for row in RELICS])
    if META:
        assert len(META)==20
        cpp_array("Flight.cpp","const Text Meta[]",["    "+text(row)+"," for row in META])
    for vals,filename,header,n in ((CALLS,"Callings.inl","const Text Calls[NPilots][4]",4),
            (PATHS,"Chronicle.inl","const Text Paths[][4]",4),(TALENTS,"Chronicle.inl","const Text Disciplines[][12]",12)):
        if vals:
            assert len(vals)==9*n, (header,len(vals))
            cpp_array(filename,header,grouped([text(row,i//n) for i,row in enumerate(vals)]))

    assert len(PASSIVES)==12
    for lang_id,code in enumerate(("en","fr")):
        rows=['        {"",""},']
        for row in PASSIVES:
            body=row[2+lang_id].replace("@P","{power}").replace("@T","{technique}")
            rows.append('        {"%s","%s"},'%(row[lang_id],body))
        replace("Arsenal.inl",f"static constexpr Text {code}[]={{\n","\n    };","\n".join(rows))
    assert len(WORDS)==28 and len(set(w[0] for w in WORDS))==28
    words=["// Generated by Tools/Rulebook.py. Keep each bit stable for selection and HUD icons.",
           "enum Rune : int {",*["    %s=1<<%d,"%(w[0],i) for i,w in enumerate(WORDS)],
           "    LastRune="+WORDS[-1][0]," };","static constexpr int RuneCount="+str(len(WORDS))+";"]
    for j,method in enumerate(("runeName","runeRule")):
        words.extend(["const TCHAR* "+method+"(int t)const{","    switch(t){"])
        for row in WORDS:
            symbol=row[0]
            en,fr=row[1+2*j:3+2*j]
            assert sorted(re.findall(r"{\w+}",en))==sorted(re.findall(r"{\w+}",fr)),row
            words.append(f'    case {symbol}:return lang(TEXT("{en}"),TEXT("{fr}"));')
        words.extend(['    default:return TEXT("");','    }','}'])
    words.extend(word_matcher())
    tables[SRC/"Words.inl"]="\n".join(words)+"\n"

    def catalog_keys(files):
        unique=set()
        game=files(SRC/"Flight.cpp")
        for name in ("Chronicle.inl","Callings.inl","Lineages.inl"):
            game=game.replace('#include "'+name+'"',files(SRC/name))
        body=game[game.index("const Text Pilots"):game.index("constexpr int WindCount")]
        unique.update(re.findall(r'"([^"\n]+)"',re.sub(r'(?m)^\s*#include\s+"[^"]+"','',body)))
        return unique
    old=catalog_keys(lambda p:p.read_text(encoding="utf-8-sig"))
    new=catalog_keys(read)
    # Only retire obsolete catalogue entries. A shared menu literal may
    # still need the exact same French key.
    extra=set()
    for filename in ("FlightUI.cpp","Atlas.inl","BannerUI.inl","PreferencesUI.inl","ChosenMenus.inl","RoomMenus.inl"):
        extra.update(re.findall(r'SKY_TEXT\("([^"]+)"\)',read(SRC/filename)))
    extra.update(re.findall(r'TEXT\("([^"]+)"\)',read(SRC/"SkyMode.cpp")))
    data=dict(x.split("\t") for x in read(LOCALE).splitlines())
    for removed in old-new-extra:
        data.pop(removed,None)
    data.update(registry)
    tables[LOCALE]="".join(k+"\t"+v+"\n" for k,v in data.items())
    delta=[]
    for p,val in tables.items():
        if not p.exists() or p.read_text(encoding="utf-8-sig")!=val:
            delta.append(p.name)
            if not check:
                oldbytes=p.read_bytes() if p.exists() else b""
                enc="utf-8-sig" if oldbytes.startswith(b"\xef\xbb\xbf") else "utf-8"
                p.write_text(val,encoding=enc,newline="\r\n" if b"\r\n" in oldbytes else "\n")
    if check and delta:raise SystemExit("Stale combat tables: "+", ".join(delta))
    print(f"{len(registry)} bilingual keys, 108 art rules, {len(delta)} files changed")

if __name__=="__main__":
    parser=argparse.ArgumentParser()
    parser.add_argument("--check",action="store_true")
    compile_rules(parser.parse_args().check)
