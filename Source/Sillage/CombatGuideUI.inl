// The guide is a normal page at home and in solo, and stays inside the party
// overlay online. It never owns simulation input or changes the selected hero.
void guideControl(int index,const FString& key,const FString& name,const FString& help,float cooldown=0){
    const float y=240+index*106.f;
    Color accent=index==4?jade:amber;
    if(index)box(536,y,937,1,opacity(brass,.47f));
    tablet(533,y+25,191,56,opacity(accent,.075f),opacity(accent,.77f));
    label(key,628,y+53,25,accent,.5f,170);
    label(name,752,y+30,26,pearl,0,cooldown>0?451:697);
    if(cooldown>0)label(FString(lang(TEXT("Cooldown   "),TEXT("Recharge   ")))+measure(cooldown)+TEXT(" s"),1470,y+30,22,accent,1,247);
    int rows=paragraph(help,752,y+61,22,712,fog,0,true);
    if(over(528,y,954,106))inspectArea(528,y,954,106,name,terms(help)|terms(name),FString());
    u.guideWrap=FMath::Max(rows,u.guideWrap);
}
void guideControls(const flight::Run& hero){
    const int k=hero.pilot;
    // Describe the action without baking in hit counts, ranges or healing that
    // can change with talents or the chosen evolution. P shows the live values.
    const TCHAR* powers[]={
        lang(TEXT("Spin as you move. Your blade hits nearby foes and reflects shots."),TEXT("Tournez en avançant pour frapper les ennemis proches et renvoyer les tirs.")),
        lang(TEXT("Aim through a pack. The ground erupts in a line and interrupts charges."),TEXT("Visez le groupe. Les éruptions en ligne interrompent les charges.")),
        lang(TEXT("Target the ground. Arrow volleys mark enemies so they take more damage."),TEXT("Visez le sol. Les volées de flèches marquent les ennemis pour amplifier les dégâts.")),
        lang(TEXT("Blink toward the cursor. The trail wounds and slows enemies."),TEXT("Téléportez-vous vers le curseur pour blesser et ralentir les ennemis sur le trajet.")),
        lang(TEXT("Create a halo at your feet. Stay inside for healing while enemies burn."),TEXT("Créez un halo à vos pieds. Restez dedans pour vous soigner et brûler les ennemis.")),
        lang(TEXT("Swing your axes as you move. Each new enemy hit heals you once."),TEXT("Frappez en avançant. Chaque ennemi différent touché vous soigne une fois.")),
        lang(TEXT("Place a blizzard at the cursor to chill enemies and destroy shots."),TEXT("Placez un blizzard sous le curseur pour glacer les ennemis et détruire les tirs.")),
        lang(TEXT("Open a rift at the cursor. It draws enemies in, then explodes."),TEXT("Ouvrez une faille sous le curseur. Elle attire les ennemis, puis explose.")),
        lang(TEXT("Summon skeletons. Press Shift once they reach the pack."),TEXT("Invoquez des squelettes. Appuyez sur Maj au contact des ennemis."))
    };
    static_assert(UE_ARRAY_COUNT(powers)==flight::NPilots);
    guideControl(0,movement(),lang(TEXT("Move and auto-attack"),TEXT("Déplacement et attaque automatique")),
        k==7?lang(TEXT("Solo in the marsh. Scythe hits on marked foes heal 4 HP every 1.65s."),TEXT("Marais en solo. Une frappe de faux sur cible marquée rend 4 PV toutes les 1,65 s.")):
        k==3?lang(TEXT("Solo in the marsh. Your right click grants 3 shield per foe hit, up to 6."),TEXT("Marais en solo. Le clic droit donne 3 de bouclier par cible, 6 max.")):
        k==2?lang(TEXT("Solo in the marsh. Hitting a second target grants 3 shield every 1.35s."),TEXT("Marais en solo. Toucher une deuxième cible donne 3 de bouclier toutes les 1,35 s.")):
        lang(TEXT("Auto-aim leads the nearest moving enemy."),TEXT("La visée anticipe le mouvement de l’ennemi le plus proche.")));
    guideControl(1,bind(Aim),lang(TEXT("Manual aim"),TEXT("Visée manuelle")),
        lang(TEXT("Hold to attack toward the cursor. Release to resume automatic targeting."),TEXT("Maintenez pour attaquer vers le curseur. Relâchez pour revenir à la visée automatique.")));
    guideControl(2,bind(Dash),lang(TEXT("Dodge"),TEXT("Esquive")),
        lang(TEXT("Dodge in the direction you’re moving to pass through enemies and briefly avoid damage."),TEXT("Esquivez dans le sens de votre déplacement. Vous pouvez traverser les ennemis et éviter brièvement les dégâts.")));
    guideControl(3,bind(Power),fr(flight::Powers[k].name),powers[k],flight::powerDelay(hero));
    const auto& skill=flight::Skills[k];
    guideControl(4,shiftKey(),fr(skill.name),(hero.spec||k==8||(k==0&&hero.pending==9)||(k==6&&hero.talent(4)))?explain(hero,flight::powerStats(hero)).shift.effect:fr(skill.details),flight::techniqueDelay(hero));
}
void guideEntry(int index,const FString& name,const FString& help,int symbol,Color accent){
    const float y=240+132.f*index;
    if(index)box(540,y,928,1,opacity(brass,.47f));
    ring(571,y+65,34,opacity(accent,.49f),32,0,1.6f);
    switch(symbol){
    case 5: barredBlade(571,y+65,21,accent);break;
    case 6: crest(571,y+65,22,accent);break;
    case 7: star(571,y+65,22,accent);break;
    case 8: ring(571,y+65,20,accent,4,0,2);star(571,y+65,13,accent);break;
    case 9: arrow(565,y+65,1,accent,13);arrow(578,y+65,1,accent,13);break;
    case 10:case 11:case 12:
        runeIcon(symbol==11?Frost:Flame,557,y+65,.87f);
        runeIcon(symbol==10?Frost:Brand,585,y+65,.87f);
        break;
    default:modeIcon(571,y+65,symbol,accent);break;
    }
    label(name,640,y+32,27,accent,0,824);
    int rows=paragraph(help,640,y+68,23,828,pearl,0,true);
    if(over(528,y,954,130))inspectArea(528,y,954,130,name,terms(help)|terms(name));
    u.guideWrap=FMath::Max(rows,u.guideWrap);
}
void guideArena(){
    guideEntry(0,lang(TEXT("Open the road"),TEXT("Ouvrir la voie")),
        lang(TEXT("Follow the lanterns through the marsh. Repel the assaults, defeat the wardens and kill the captains to open the gate."),
             TEXT("Suivez les lanternes dans le marais. Repoussez les assauts, battez les sentinelles puis les capitaines pour ouvrir la herse.")),0,amber);
    guideEntry(1,lang(TEXT("Break the siege"),TEXT("Briser le siège")),
        lang(TEXT("Fight anywhere on the island. The counter tracks incoming packs. Clear the last defenders to advance. The crypt alone needs a hero inside the seal."),
             TEXT("Combattez sur toute l’île. Le compteur suit les assauts. Battez les derniers défenseurs pour avancer. Seule la crypte exige de rester dans le sceau.")),8,jade);
    guideEntry(2,lang(TEXT("Signals on the ground"),TEXT("Signaux au sol")),
        lang(TEXT("Leave red zones before impact. A timer above your hero warns of the nearest threat. Save a dodge to get through the crowd."),
             TEXT("Sortez du rouge avant l’impact. Le compte à rebours sur votre héros signale le danger proche. Gardez une esquive pour traverser la foule.")),9,ember);
    guideEntry(3,lang(TEXT("Silence    /    Why did my weapon stop?"),TEXT("Silence    /    Pourquoi mon arme s’arrête-t-elle ?")),
        lang(TEXT("A purple Silence warning blocks normal attacks, even when aiming. Your main power deals double damage. Dodge and Shift still work."),
             TEXT("L’alerte violette de silence bloque les tirs, même en visant. Les dégâts du pouvoir doublent. L’esquive et Maj restent disponibles.")),5,hex(0xd8aaff));
}
void guideTactics(int k){
    guideEntry(0,lang(TEXT("Read the shot"),TEXT("Lire le tir")),
        lang(TEXT("Dashes lock the aim. Step aside or parry the arrow with a sword. Solid beams still hit."),
             TEXT("La visée en pointillés est fixe. Décalez-vous ou parez la flèche à l’épée. Évitez les rayons pleins.")),9,ember);
    guideEntry(1,lang(TEXT("Turn the shield"),TEXT("Déborder le bouclier")),
        lang(TEXT("The blue arc guards the front. Circle behind the planted shield or break its defense with fire or frost."),
             TEXT("L’arc bleu montre le côté protégé. Passez derrière le garde immobile ou brisez sa défense par le feu ou le givre.")),6,jade);
    const TCHAR* positions[]={
        lang(TEXT("Parry an arrow and strike the front rank, or sidestep and wait for the pack to close in."),TEXT("Parez une flèche puis attaquez le premier rang, ou décalez-vous et laissez les ennemis se rapprocher.")),
        lang(TEXT("Hit three foes with one axe swing for 3 shield. Aim your ground eruptions down a file."),TEXT("De face, touchez trois ennemis d’un coup de hache pour gagner 3 de bouclier. Visez une colonne avec vos éruptions.")),
        lang(TEXT("Shoot along a file. If the pack splits, aim your volley at the wing that blocks your escape."),TEXT("Tirez dans l’axe de la colonne. Si la troupe se divise, lancez votre volée sur l’aile qui bloque la sortie.")),
        lang(TEXT("Blink through a file to slow it. Against two wings, leave the gap open so you can walk out between them."),TEXT("Sautez à travers la colonne pour la ralentir. Entre deux groupes, gardez un passage pour sortir à pied.")),
        lang(TEXT("Place your halo on the route of the next pack. If a shooter aims at you, move around the rim to keep healing."),TEXT("Posez le halo sur le trajet des ennemis. Longez son bord intérieur pour esquiver les tirs sans perdre le soin.")),
        lang(TEXT("Sweep across both wings to heal once per foe. Against a lone captain, keep a path open to retreat."),TEXT("Traversez les deux ailes en frappant pour vous soigner sur chaque ennemi. En duel, gardez une voie de repli.")),
        lang(TEXT("Drop Blizzard between you and an archer to destroy incoming arrows, or across the front rank to slow it."),TEXT("Placez le blizzard entre le tireur et vous pour détruire les flèches ou sur la première ligne pour la ralentir.")),
        lang(TEXT("Pull two groups together with a rift. Sweep your scythe across them before they spread out again."),TEXT("Réunissez les deux groupes dans une faille. Balayez-les de votre faux avant qu’ils se dispersent.")),
        lang(TEXT("First 3 skeleton targets within 6 m give 2 shield, or 4 on Burn, Chill or Mark."),TEXT("À 6 m, les 3 premières cibles donnent 2 de bouclier, 4 sous brûlure, givre ou marque."))
    };
    const TCHAR* arts[]={
        lang(TEXT("Thunder Oath shows two chevrons on a parry, one after three shielded hits. Strike to release the charge."),TEXT("Serment du tonnerre donne deux chevrons par parade ou un après trois coups sous bouclier. Frappez ensuite.")),
        lang(TEXT("Dodge with Lodestone to gather stragglers. With Twin Fault, hold the pack near the second eruption."),TEXT("Magnétite regroupe les ennemis à l’esquive. Avec Faille jumelle, retenez-les près du second impact.")),
        lang(TEXT("Mail Piercer rewards a long line. Ricochet needs a nearby target. With Lookout, stay beyond 7 m until impact."),TEXT("Perce-maille traverse la file. Ricochet vise un voisin. Avec Œil du guet, restez au-delà de 7 m à l’impact.")),
        lang(TEXT("With Astral Echo, wait for pursuers to reach you before blinking away. Your starting point erupts after 0.8 s."),TEXT("Avec Reflet astral, attendez les poursuivants avant de sauter. Le point de départ explose après 0,8 s.")),
        lang(TEXT("With Ember Road, dodge along the path of the pack. The three fires ignite after 0.6 s."),TEXT("Avec Chemin des braises, esquivez dans l’axe des poursuivants. Les trois foyers s’allument après 0,6 s.")),
        lang(TEXT("With Blood Duel, keep striking one foe. After two stacks, dodge away from that foe to spend them."),TEXT("Avec Duel sanglant, frappez la même cible. Dès deux cumuls, esquivez en reculant pour les dépenser.")),
        lang(TEXT("With Living Prism, intercept shots to create crystals. Trigger them within 10 m with your skill or wait one second."),TEXT("Prisme vivant transforme les tirs dissipés en cristaux. Déclenchez-les à 10 m ou attendez une seconde.")),
        lang(TEXT("With Open Wound, finish a marked foe beside another target. Half the wounds travel up to 10 m."),TEXT("Avec Plaie ouverte, achevez une cible marquée près d’une autre. La moitié des plaies passe à un voisin à 10 m.")),
        lang(TEXT("With both bone arts, collect bones for shield or detonate within 8 s. Full shield leaves bones in place."),TEXT("Avec les deux arts, ramassez les os ou faites-les exploser avant 8 s. À pleine garde, ils restent au sol."))
    };
    static_assert(UE_ARRAY_COUNT(positions)==flight::NPilots&&UE_ARRAY_COUNT(arts)==flight::NPilots);
    guideEntry(2,fr(flight::Pilots[k].name),positions[k],0,amber);
    guideEntry(3,lang(TEXT("If the right art appears"),TEXT("Si l’art se présente")),arts[k],7,hex(0xd8aaff));
}
void guideGrowth(){
    guideEntry(0,lang(TEXT("Level up    /    Choose your card"),TEXT("Gain de niveau    /    Choisir une carte")),
        lang(TEXT("Two class arts and one shared pick when available. Select or clear with 1–3. Enter confirms. Esc then Tab compares all three."),
             TEXT("Deux arts et un choix commun si disponibles. 1–3 pour choisir ou retirer. Entrée confirme. Échap puis Tab pour comparer.")),7,jade);
    guideEntry(1,lang(TEXT("Levels 3 and 7    /    Resonance"),TEXT("Niveaux 3 et 7    /    Résonance")),
        lang(TEXT("Choose one passive for each of the two hexagons. Effects combine automatically. Hover over a hexagon to review your choice."),
             TEXT("Choisissez un passif pour chaque hexagone. Les effets compatibles se combinent automatiquement. Survolez un hexagone pour relire son effet.")),8,amber);
    guideEntry(2,lang(TEXT("Level 5    /    Specialization"),TEXT("Niveau 5    /    Spécialisation")),
        lang(TEXT("Take one of two paths for your hero. Specializations and passives last until this run ends. You can try another path next time."),
             TEXT("Prenez une des deux voies de votre héros. La spécialisation et les passifs durent jusqu’à la fin de la partie. Vous pourrez changer à la suivante.")),4,amber);
    guideEntry(3,lang(TEXT("Level 9    /    Evolve your power"),TEXT("Niveau 9    /    Faire évoluer le pouvoir")),
        lang(TEXT("Choose one of three evolutions for your main power. Open Power Details and press D to see its effects."),
             TEXT("Choisissez une des trois évolutions de votre pouvoir principal. Ouvrez la fiche des pouvoirs et appuyez sur D pour voir ses effets.")),6,jade);
}
void guideDepths(){
    guideEntry(0,lang(TEXT("Side roads"),TEXT("Chemins de traverse")),
        lang(TEXT("Crossed blades mark mini-bosses. Search the reeds near pink flowers for supplies. A skull warns of an ambush."),
             TEXT("Lames croisées pour les mini-boss. Fouillez les roseaux près des fleurs roses. Un crâne annonce une embuscade.")),1,jade);
    guideEntry(1,lang(TEXT("The sunken crypt"),TEXT("La crypte engloutie")),
        lang(TEXT("The second brazier grants 28 shield nearby. Hold the seal for 12 s or break three locks. Clear the room and open your chest."),
             TEXT("Le second brasier donne 28 de bouclier à proximité. Tenez le sceau 12 s ou brisez trois verrous. Videz la salle et ouvrez le coffre.")),8,amber);
    guideEntry(2,lang(TEXT("Personal finds"),TEXT("Trouvailles personnelles")),
        lang(TEXT("On a detour each hero must approach their own drop. Beacons and the guardian send gear to the entire party. Defeat the guardian to keep it."),
             TEXT("En détour, rejoignez chacun votre butin. Les relais et le gardien donnent une pièce à tout le groupe. Battez le gardien pour les garder.")),3,amber);
    guideEntry(3,lang(TEXT("Class combinations"),TEXT("Combinaisons de classes")),
        lang(TEXT("Combine Burn, Chill or Mark on one enemy. Both powers stay active. Fusions recover in 1.6 s per hero, 0.8 s per target for the same pair."),
             TEXT("Mêlez feu, givre ou marque. Les pouvoirs restent actifs. Une fusion par héros toutes les 1,6 s. Même duo sur une cible toutes les 0,8 s.")),4,jade);
}
void guideFusions(){
    guideEntry(0,lang(TEXT("Two effects on the same target"),TEXT("Deux effets sur la même cible")),
        lang(TEXT("Your effects and your allies’ combine automatically within 3 m. You keep both powers. Cooldown per hero 1.6 s, per target for the same pair 0.8 s."),
             TEXT("Vos effets et ceux des alliés se combinent sur 3 m. Vos pouvoirs restent actifs. Délai de 1,6 s par héros et 0,8 s par duo sur une cible.")),7,jade);
    guideEntry(1,lang(TEXT("Steam burst    /    Burn + Chill"),TEXT("Choc thermique    /    Brûlure + Givre")),
        lang(TEXT("The blast deals 48 base damage and pushes ordinary enemies away. If all three effects are active, this pair takes priority."),
             TEXT("L’explosion inflige 48 dégâts de base et repousse les ennemis ordinaires. Si les trois effets sont présents, ce duo a la priorité.")),10,amber);
    guideEntry(2,lang(TEXT("Star prison    /    Chill + Mark"),TEXT("Prison astrale    /    Givre + Marque")),
        lang(TEXT("Deal 26 base damage and apply Chill for 3 s. Interrupt ordinary enemies mid-charge."),
             TEXT("Infligez 26 dégâts de base et appliquez Givre pendant 3 s. La prison interrompt la charge des ennemis ordinaires.")),11,hex(0x96dfff));
    guideEntry(3,lang(TEXT("Soul fire    /    Burn + Mark"),TEXT("Feu des âmes    /    Brûlure + Marque")),
        lang(TEXT("Deal 20 base damage. Enemies not already burning catch fire for 3 s. Gain 2 shield per enemy hit, up to 6."),
             TEXT("Infligez 20 dégâts de base. Les cibles encore indemnes de feu brûlent 3 s. Gagnez 2 de bouclier par ennemi touché, jusqu’à 6.")),12,hex(0xffb3ad));
}
void guideModes(){
    guideEntry(0,lang(TEXT("Act I    /    The Gloamfen"),TEXT("Acte I    /    Les Marais du Crépuscule")),
        lang(TEXT("Only kills and completed objectives or events grant XP. Enemy HP and damage rise with team level, up to level 12."),
             TEXT("XP par élimination, objectif ou événement réussi. Les PV et dégâts ennemis suivent le niveau du groupe jusqu’au niveau 12.")),0,amber);
    guideEntry(1,lang(TEXT("M    /    Field map"),TEXT("M    /    Carte du terrain")),
        lang(TEXT("Follow gold to advance. Arches mark dungeons. Claim an extra skill once each from a side quest, a mini-boss chest and a dungeon chest."),
             TEXT("Suivez l’or. Les arches signalent les donjons. Gagnez un choix par catégorie en terminant une quête annexe et en ouvrant les coffres de mini-boss et de donjon.")),1,jade);
    guideEntry(2,lang(TEXT("Save and resume"),TEXT("Sauvegarder et reprendre")),
        lang(TEXT("In solo, save from Esc. In co-op, enable Host checkpoints in Settings before you host. Resume privately with the original party."),
             TEXT("En solo, sauvegardez via Échap. En coop, activez la sauvegarde de l’hôte dans Réglages avant de créer le salon. Reprenez en privé avec le même groupe.")),2,amber);
    guideEntry(3,lang(TEXT("Equipment stays locked during a run"),TEXT("Équipement fixe pendant la partie")),
        lang(TEXT("Choose equipment in the Armory before starting. A saved run keeps your original gear, even if you change it at camp."),
             TEXT("Préparez votre équipement dans l’armurerie avant le départ. Une reprise conserve les pièces de départ même si vous en changez au camp.")),6,jade);
}
void guideParty(){
    guideEntry(0,lang(TEXT("C    /    Host or join"),TEXT("C    /    Héberger ou rejoindre")),
        lang(TEXT("New online parties are public. Press V before hosting or in the lobby to switch to private. Choose Join for the list or paste a code."),
             TEXT("Les nouveaux salons sont publics. V passe en privé avant la création ou au salon. Rejoindre ouvre la liste ou permet de coller un code.")),2,amber);
    guideEntry(1,lang(TEXT("Shared XP, individual upgrades"),TEXT("XP partagée, améliorations personnelles")),
        lang(TEXT("At level up combat pauses for up to 45s. Click or use 1–3 to select or clear, then Enter. An unconfirmed choice is automatic at zero. Exploration rewards stay optional."),
             TEXT("Au niveau suivant, pause de 45 s maximum. Clic ou 1–3 pour choisir ou retirer, Entrée confirme. Choix automatique à zéro. Les bonus d’exploration restent libres.")),4,jade);
    guideEntry(2,lang(TEXT("E    /    Revive an ally"),TEXT("E    /    Ranimer un allié")),
        lang(TEXT("Within 30 s, stand beside your ally and hold E for 2 s without dodging. They return with 40% HP. Lighting a beacon also revives fallen allies."),
             TEXT("Vous avez 30 s pour aider. Près de l’allié, maintenez E pendant 2 s sans esquiver. Il revient avec 40 % de ses PV. Allumer un relais le relève aussi.")),7,amber);
    guideEntry(3,lang(TEXT("Esc    /    Combat continues online"),TEXT("Échap    /    Le combat continue en ligne")),
        lang(TEXT("Find cover before opening the menu. In Settings, open Co-op options to enable party markers, then middle-click to mark a spot."),
             TEXT("Abritez-vous avant d’ouvrir le menu. Activez les marqueurs de groupe dans Réglages puis Options coop. Cliquez sur la molette pour indiquer une position.")),8,jade);
}
void guideLoadout(){
    guideEntry(0,lang(TEXT("I    /    Armory"),TEXT("I    /    Armurerie")),
        lang(TEXT("Drag or double-click to equip. U improves. Press X twice to dismantle. Merchant stock changes hourly. Saved runs keep their gear."),
             TEXT("Glisser ou double-clic pour équiper. U renforce, deux X démontent. Le stock change chaque heure. Les sauvegardes gardent leur équipement.")),3,amber);
    guideEntry(1,lang(TEXT("Keep your finds"),TEXT("Conserver ses trouvailles")),
        lang(TEXT("Hover over your satchel to inspect pending gear. Finish the act to keep it. Each item goes to the vault or yields 5 shards if full. A defeat or abandonment loses pending gear."),
             TEXT("Survolez la besace pour examiner le butin. Finissez l’acte pour le garder. Les objets vont au coffre ou donnent 5 éclats si plein. Défaite ou abandon perd le sac.")),6,jade);
    guideEntry(2,lang(TEXT("T    /    Hero talents"),TEXT("T    /    Talents des héros")),
        lang(TEXT("Kills earn points. Q / E or drag to browse schools. Pick one school per branch. Backspace refunds one branch. R resets the whole hero for free."),
             TEXT("Les victimes donnent des points. Q / E ou glisser pour voir les écoles. Une par branche. Retour arrière rembourse la branche. R réinitialise gratuitement le héros.")),4,amber);
    guideEntry(3,lang(TEXT("Forge and talents    /    Solo and co-op"),TEXT("Forge et talents    /    Solo et coop")),
        lang(TEXT("New runs use your own Forge and talents. Shared Forge bonuses apply once for the party. Resuming keeps your original bonuses."),
             TEXT("Chaque héros part avec sa forge et ses talents. Les bonus de groupe ne se cumulent pas. À la reprise, chacun garde ses bonus de départ.")),7,jade);
}
void guide(){
    const bool online=u.page==Page::Play,live=online||u.back==Page::Pause;
    backdrop();
    top(lang(TEXT("Combat Guide"),TEXT("Art du combat")),false);
    if(u.tips.review>=0){replayAdvice();return;}
    if(link(590,128,282,lang(TEXT("F2   Decibelle"),TEXT("F2   Décibelle")))||u.key==EKeys::F2){
        u.tips.review=0;u.chirp=true;return;
    }
    if(!live){
        int change=dx;
        if(link(906,128,65,TEXT("<")))change=-1;
        if(link(1440,128,65,TEXT(">")))change=1;
        if(change){
            u.guideHero=(u.guideHero+change+flight::NPilots)%flight::NPilots;
            u.sound=1;
        }
    }
    const int k=live?r.pilot:u.guideHero;
    const auto* info=online?lang(TEXT("Combat continues online"),TEXT("Le combat continue en ligne")):
        live?lang(TEXT("Solo    /    Paused"),TEXT("Solo    /    En pause")):
             lang(TEXT("Left and right    /    Preview a hero"),TEXT("Gauche et droite    /    Aperçu d’un héros"));
    label(info,1503,69,23,online?amber:fog,1,845);
    weapon(live?1072:1019,152,24,k,amber);
    label(fr(flight::Pilots[k].name),live?1120:1065,152,31,pearl,0,live?378:358);

    const TCHAR* topics[]={
        lang(TEXT("Controls"),TEXT("Commandes")),
        lang(TEXT("Objectives"),TEXT("Objectifs")),
        lang(TEXT("Upgrades"),TEXT("Améliorations")),
        lang(TEXT("Map and saves"),TEXT("Carte et sauvegardes")),
        lang(TEXT("Co-op"),TEXT("Coopération")),
        lang(TEXT("Gear and talents"),TEXT("Butin et talents")),
        lang(TEXT("Exploration"),TEXT("Exploration")),
        lang(TEXT("Fusions"),TEXT("Fusions")),
        lang(TEXT("Field tactics"),TEXT("Tactiques"))
    };
    constexpr int total=UE_ARRAY_COUNT(topics);
    int section=(u.guideSection+total+dy+int(u.key==EKeys::Tab))%total;
    const int number=digit(u.key);
    if(number>=1&&number<=total)section=number-1;
    for(int i=0;i<total;++i)if(hit(88,240+i*59,390,53))section=i;
    if(section!=u.guideSection){u.guideSection=section;u.sound=1;}
    for(int i=0;i<total;++i){
        const float y=240+59.f*i;
        const bool active=section==i;
        const Color accent=active?ink:amber;
        tablet(88,y,390,53,active?gilding:opacity(deep,.96f),active||over(88,y,390,53)?amber:brass);
        if(active)fade(97,y+6,371,41,opacity(amber,.8f),opacity(gilding,.5f));
        if(i==1)barredBlade(137,y+26,20,accent);
        else{
            constexpr int icons[]={0,0,4,1,2,3,1,4,0};
            modeIcon(137,y+26,icons[i],accent);
        }
        label(topics[i],185,y+26,26,active?ink:pearl,0,232);
        label(num(i+1),445,y+26,21,active?ink:fog,.5f);
    }
    tablet(505,240,1006,530,opacity(deep,.96f),brass);
    u.guideWrap=0;
    const auto& hero=live?r:previewRun(k,false);
    switch(section){
    case 0:guideControls(hero);break;
    case 1:guideArena();break;
    case 2:guideGrowth();break;
    case 3:guideModes();break;
    case 4:guideParty();break;
    case 5:guideLoadout();break;
    case 6:guideDepths();break;
    case 7:guideFusions();break;
    case 8:guideTactics(k);break;
    }
    if(!tipName.IsEmpty())tipRun=&hero;
    label(lang(TEXT("1–9    Choose a topic     /     Scroll to browse"),TEXT("1–9    Choisir une rubrique     /     Molette    Parcourir")),678,837,22,fog,.5f,681);
    inspectButton(1057,812,453);
    if(back()||u.key==EKeys::G){
        if(online){u.partyGuide=false;u.sound=2;}
        else set(u.back);
    }
}
