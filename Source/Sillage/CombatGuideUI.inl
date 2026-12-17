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
        lang(TEXT("Keep moving. Your weapon attacks the nearest enemy on its own."),TEXT("Restez en mouvement. Votre arme cible automatiquement l’ennemi le plus proche.")));
    guideControl(1,bind(Aim),lang(TEXT("Manual aim"),TEXT("Visée manuelle")),
        lang(TEXT("Hold to attack toward the cursor. Release to resume automatic targeting."),TEXT("Maintenez pour attaquer vers le curseur. Relâchez pour revenir à la visée automatique.")));
    guideControl(2,bind(Dash),lang(TEXT("Dodge"),TEXT("Esquive")),
        lang(TEXT("Dodge in the direction you’re moving to pass through enemies and briefly avoid damage."),TEXT("Esquivez dans le sens de votre déplacement. Vous pouvez traverser les ennemis et éviter brièvement les dégâts.")));
    guideControl(3,bind(Power),fr(flight::Powers[k].name),powers[k],flight::powerDelay(hero));
    const auto& skill=flight::Skills[k];
    guideControl(4,shiftKey(),fr(skill.name),(hero.spec||k==8||(k==0&&hero.pending==9))?explain(hero,flight::powerStats(hero)).shift.effect:fr(skill.details),flight::techniqueDelay(hero));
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
    default:modeIcon(571,y+65,symbol,accent);break;
    }
    label(name,640,y+32,27,accent,0,824);
    int rows=paragraph(help,640,y+68,23,828,pearl,0,true);
    if(over(528,y,954,130))inspectArea(528,y,954,130,name,terms(help)|terms(name));
    u.guideWrap=FMath::Max(rows,u.guideWrap);
}
void guideArena(){
    guideEntry(0,lang(TEXT("Finish the wave"),TEXT("Terminer la vague")),
        lang(TEXT("Defeat every enemy. The counter includes reinforcements still on the way. A guardian joins the fight every fifth wave."),
             TEXT("Éliminez tous les ennemis. Le compteur inclut les renforts à venir. Un gardien se joint au combat toutes les cinq vagues.")),0,amber);
    guideEntry(1,lang(TEXT("Silence    /    Why did my weapon stop?"),TEXT("Silence    /    Pourquoi mon arme s’arrête-t-elle ?")),
        lang(TEXT("The purple timer blocks normal attacks, even when aiming. Your main power deals double damage. You can still dodge and use Shift."),
             TEXT("Le compte à rebours violet bloque les attaques normales, même en visant. Les dégâts du pouvoir doublent. L’esquive et Maj restent disponibles.")),5,hex(0xd8aaff));
    guideEntry(2,lang(TEXT("Runestones and shrines"),TEXT("Abris runiques et autels")),
        lang(TEXT("Runestones block shots. Step close for a bonus once every 12 s. Walk onto a golden shrine to heal and collect XP and shards."),
             TEXT("Les abris bloquent les tirs. Approchez-vous pour un bonus toutes les 12 s. Marchez sur un autel doré pour gagner des PV, de l’XP et des éclats.")),7,jade);
    guideEntry(3,lang(TEXT("Break the guardian’s ritual"),TEXT("Briser le rituel du gardien")),
        lang(TEXT("Hold a gold circle for 1.25 s to stun the guardian. With two or more living heroes, hold both circles at once. You have 10 s."),
             TEXT("En 10 s, tenez un cercle doré pendant 1,25 s pour étourdir le gardien. Si plusieurs héros sont en vie, tenez les deux cercles à la fois.")),6,amber);
}
void guideGrowth(){
    guideEntry(0,lang(TEXT("Level up    /    Pick one card"),TEXT("Gain de niveau    /    Choisir une carte")),
        lang(TEXT("Combat and kills grant XP. Press 1–3 to select or clear, Enter to confirm. Each spell has three ranks. Specialize at level 5."),
             TEXT("Combat et éliminations donnent de l’XP. 1–3 pour choisir ou retirer, Entrée pour confirmer. Trois rangs par sort. Spécialisation au niveau 5.")),7,jade);
    guideEntry(1,lang(TEXT("After wave 2    /    Evolve your power"),TEXT("Après la vague 2    /    Évolution du pouvoir")),
        lang(TEXT("Choose one of three paths for your main power. It lasts for this run. Open Power Details and press D to see its effects."),
             TEXT("Choisissez une des trois évolutions de votre pouvoir pour cette partie. Ouvrez la fiche des pouvoirs et appuyez sur D pour voir ses effets.")),4,amber);
    guideEntry(2,lang(TEXT("After wave 3    /    Relics"),TEXT("Après la vague 3    /    Reliques")),
        lang(TEXT("Equip a weapon or armor for this run, or recover 25 HP. A new relic replaces the old one in that slot. Your Armory stays intact."),
             TEXT("Choisissez une arme, une armure ou 25 PV. Une relique remplace celle du même type pour cette partie. Votre armurerie reste intacte.")),3,amber);
    guideEntry(3,lang(TEXT("Oaths    /    One at a time"),TEXT("Serments    /    Un seul à la fois")),
        lang(TEXT("Later on, some cards offer a powerful bonus with a drawback. Read both effects before choosing. A new oath replaces the previous one."),
             TEXT("Plus tard, certaines cartes proposent un bonus avec une contrepartie. Lisez les deux effets avant de choisir. Un serment remplace le précédent.")),8,jade);
}
void guideDepths(){
    guideEntry(0,lang(TEXT("Campaign    /    The descent"),TEXT("Campagne    /    La descente")),
        lang(TEXT("Look for a gold glint near a wall. Stand beside it to find a chest. Red circles warn of spikes. Clear every foe to reveal the puzzle."),
             TEXT("Un reflet doré près du mur cache un coffre. Approche-toi. Évite les cercles rouges et élimine les ennemis pour révéler les dalles.")),7,amber);
    guideEntry(1,lang(TEXT("Open the gate"),TEXT("Ouvrir la porte")),
        lang(TEXT("Match the central shape. Hold one matching tile alone or two together for 1 s. Walk to the gate to extract or risk your haul."),
             TEXT("Repère le signe central. Tiens une dalle identique 1 s, ou deux ensemble en groupe. À la porte, extrais le butin ou risque-le.")),1,jade);
    guideEntry(2,lang(TEXT("Guardian trophies"),TEXT("Trophées des gardiens")),
        lang(TEXT("Dodge through a pillar for 8 shield and a mark on the guardian. Defeat it to unlock a trophy. Equip one in the Armory before a run."),
             TEXT("Esquive à travers un pilier pour 8 de bouclier et une marque sur le gardien. Vaincs-le et équipe son trophée à l’armurerie.")),3,amber);
    guideEntry(3,lang(TEXT("Class combinations"),TEXT("Combinaisons de classes")),
        lang(TEXT("Axes shatter chilled targets. A Paladin’s Shift empowers nearby skeletons for 8 s. Try mixing fire with frost or striking marked foes."),
             TEXT("Les haches brisent le gel. Maj du paladin renforce les squelettes proches 8 s. Combine feu et gel ou frappe une cible marquée.")),4,jade);
}
void guideModes(){
    guideEntry(0,lang(TEXT("Survival    /    Endless waves"),TEXT("Survie    /    Vagues sans fin")),
        lang(TEXT("Survive as long as you can and beat your best wave. Both Survival and Campaign are available solo or with 2–4 players."),
             TEXT("Tenez le plus longtemps possible pour battre votre record de vagues. Survie et Campagne se jouent en solo ou à 2–4 joueurs.")),0,amber);
    guideEntry(1,lang(TEXT("Campaign    /    10 chapters"),TEXT("Campagne    /    10 chapitres")),
        lang(TEXT("Click a path or press its number. J shows your decisions. After victory, choose a new difficulty in solo or as host."),
             TEXT("Clic ou numéro pour choisir. J ouvre le journal. Après une victoire, choisis la difficulté en solo ou comme hôte.")),1,jade);
    guideEntry(2,lang(TEXT("Co-op routes    /    Every vote counts"),TEXT("Routes en coop    /    Chaque vote compte")),
        lang(TEXT("After everyone votes or 20 s pass, one vote is drawn at random. With two votes against one, the leading route has a 2 in 3 chance."),
             TEXT("Dès le dernier vote ou après 20 s, le jeu tire une voix au hasard. Avec deux voix contre une, la route favorite a deux chances sur trois.")),2,amber);
    guideEntry(3,lang(TEXT("Save and resume"),TEXT("Sauvegarder et reprendre")),
        lang(TEXT("In solo, save from Esc. Each mode has its own slot. For co-op, enable Host checkpoints before hosting and resume with the original party."),
             TEXT("En solo, sauvegardez via Échap. Chaque mode a son emplacement. En coop, activez la sauvegarde de l’hôte avant de créer le salon. Reprenez avec le même groupe.")),6,jade);
}
void guideParty(){
    guideEntry(0,lang(TEXT("C    /    Host or join"),TEXT("C    /    Héberger ou rejoindre")),
        lang(TEXT("Paste the host’s code for a private room. B switches between camp and lobby. Walk up and press E or click a sign. Enter to ready up."),
             TEXT("En privé, collez le code de l’hôte. B alterne entre camp et salon. Approchez et appuyez sur E ou cliquez sur une enseigne. Entrée pour valider.")),2,amber);
    guideEntry(1,lang(TEXT("Shared XP, individual upgrades"),TEXT("XP partagée, améliorations personnelles")),
        lang(TEXT("Confirm or change your card until all agree. After 45 s your current card is kept, or one is picked if empty. H sets difficulty in camp."),
             TEXT("Modifie ta carte avant la dernière confirmation. À 45 s, ta sélection est gardée ou le jeu choisit si elle est vide. H règle la difficulté au camp.")),4,jade);
    guideEntry(2,lang(TEXT("E    /    Revive an ally"),TEXT("E    /    Ranimer un allié")),
        lang(TEXT("Within 30 s, stand beside your ally and hold E for 2 s without dodging. They return with 40% HP. Survivors bring allies back between waves."),
             TEXT("Vous avez 30 s pour aider. Restez près de l’allié et maintenez E pendant 2 s sans esquiver. Il revient avec 40 % de ses PV. Sinon, terminez la vague pour le relever.")),7,amber);
    guideEntry(3,lang(TEXT("Esc    /    Combat continues online"),TEXT("Échap    /    Le combat continue en ligne")),
        lang(TEXT("Find cover before opening the menu. In Settings, open Co-op options to enable party markers, then middle-click to mark a spot."),
             TEXT("Abritez-vous avant d’ouvrir le menu. Activez les marqueurs de groupe dans Réglages puis Options coop. Cliquez sur la molette pour indiquer une position.")),8,jade);
}
void guideLoadout(){
    guideEntry(0,lang(TEXT("I    /    Armory"),TEXT("I    /    Armurerie")),
        lang(TEXT("Fill six slots. Tab opens cloaks, enchantments and the merchant. U improves an item. X twice dismantles it. Saved runs keep their gear."),
             TEXT("Équipez six pièces. Tab ouvre capes, enchantements et marchand. U renforce, deux fois X démantèle. Une reprise garde le matériel initial.")),3,amber);
    guideEntry(1,lang(TEXT("Find better gear"),TEXT("Améliorer son équipement")),
        lang(TEXT("Find gear after even waves, in dungeons and on guardians. Keep the best copy of each item. Other copies give 5 shards each."),
             TEXT("Butin aux vagues paires, dans les donjons et sur les gardiens. Vous gardez le meilleur exemplaire. Les autres donnent 5 éclats chacun.")),6,jade);
    guideEntry(2,lang(TEXT("T    /    Hero talents"),TEXT("T    /    Talents des héros")),
        lang(TEXT("Open Talents at home or in the lobby. Kills earn points. Learn a top talent before the one below it. Press R to refund that hero’s points for free."),
             TEXT("Chaque héros gagne des points par ses éliminations. Apprenez le talent du haut avant celui du bas. Appuyez sur R pour récupérer ses points.")),4,amber);
    guideEntry(3,lang(TEXT("Forge and talents    /    Solo and co-op"),TEXT("Forge et talents    /    Solo et coop")),
        lang(TEXT("New runs use your own Forge and talents. Shared Forge bonuses apply once for the party. Resuming keeps your original bonuses."),
             TEXT("Chaque héros part avec sa forge et ses talents. Les bonus de groupe ne se cumulent pas. À la reprise, chacun garde ses bonus de départ.")),7,jade);
}
void guide(){
    const bool online=u.page==Page::Play,live=online||u.back==Page::Pause;
    backdrop();
    top(lang(TEXT("Combat Guide"),TEXT("Art du combat")),false);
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
        lang(TEXT("Arena hazards"),TEXT("Dangers de l’arène")),
        lang(TEXT("Upgrades"),TEXT("Améliorations")),
        lang(TEXT("Modes and saves"),TEXT("Modes et sauvegardes")),
        lang(TEXT("Co-op"),TEXT("Coopération")),
        lang(TEXT("Gear and talents"),TEXT("Butin et talents")),
        lang(TEXT("Deep chambers"),TEXT("Profondeurs"))
    };
    constexpr int total=UE_ARRAY_COUNT(topics);
    int section=(u.guideSection+total+dy+int(u.key==EKeys::Tab))%total;
    const int number=digit(u.key);
    if(number>=1&&number<=total)section=number-1;
    for(int i=0;i<total;++i)if(hit(88,240+i*77,390,68))section=i;
    if(section!=u.guideSection){u.guideSection=section;u.sound=1;}
    for(int i=0;i<total;++i){
        const float y=240+77.f*i;
        const bool active=section==i;
        const Color accent=active?ink:amber;
        tablet(88,y,390,68,active?gilding:opacity(deep,.96f),active||over(88,y,390,68)?amber:brass);
        if(active)fade(97,y+6,371,56,opacity(amber,.8f),opacity(gilding,.5f));
        if(i==1)barredBlade(137,y+34,20,accent);
        else{
            constexpr int icons[]={0,0,4,1,2,3,1};
            modeIcon(137,y+34,icons[i],accent);
        }
        label(topics[i],185,y+34,26,active?ink:pearl,0,232);
        label(num(i+1),445,y+34,21,active?ink:fog,.5f);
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
    }
    if(!tipName.IsEmpty())tipRun=&hero;
    label(lang(TEXT("1–7    Choose a topic     /     Scroll to browse"),TEXT("1–7    Choisir une rubrique     /     Molette    Parcourir")),678,837,22,fog,.5f,681);
    inspectButton(1057,812,453);
    if(back()||u.key==EKeys::G){
        if(online){u.partyGuide=false;u.sound=2;}
        else set(u.back);
    }
}
