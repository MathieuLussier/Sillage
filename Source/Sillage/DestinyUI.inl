// Campaign folios. All discovery gates read the signed-off run or the local book.
const TCHAR* epilogueName(int index) const{
    const TCHAR* names[]={
        lang(TEXT("The last watch"),TEXT("La dernière veille")),
        lang(TEXT("Crown of Dawn"),TEXT("Couronne de l’aube")),
        lang(TEXT("The Veiled Throne"),TEXT("Le trône voilé")),
        lang(TEXT("The Free Marches"),TEXT("Les marches libres")),
        lang(TEXT("A Thousand Lanterns"),TEXT("Mille lanternes")),
        lang(TEXT("The Empty Sky"),TEXT("Le ciel vide"))};
    return names[FMath::Clamp(index,0,5)];
}
const TCHAR* mantle(int i)const{
    const TCHAR* names[]={lang(TEXT("First light"),TEXT("Première lueur")),lang(TEXT("Ashen vow"),TEXT("Serment de cendre")),
        lang(TEXT("Hollow oath"),TEXT("Pacte du vide")),lang(TEXT("Black sun"),TEXT("Soleil noir"))};
    return names[FMath::Clamp(i,0,3)];
}
void offerVigil(Action next,bool eligible){
    u.tier=0;
    if(!eligible||!flight::unlocked(u.collection)){request(next);return;}
    u.vigil=next;u.focus=0;u.sound=2;u.entered=u.time;
}
void coronation(){
    backdrop();
    top(lang(TEXT("The crown remembers"),TEXT("La mémoire de la couronne")),false);
    int cap=flight::unlocked(u.collection);
    if(dx||dy)focus((u.focus+cap+1+dx+dy)%(cap+1));
    label(u.vigil==Action::Host?lang(TEXT("One difficulty for the whole party"),TEXT("Une difficulté pour tout le groupe")):
          lang(TEXT("Choose the rules for this new campaign"),TEXT("Choisis les règles de cette nouvelle campagne")),1504,69,24,jade,1,925);
    for(int i=0;i<4;++i){
        const float x=88+359*i,cx=x+172;
        const bool open=i<=cap;
        const bool hot=open&&selected(i,x,241,344,261);
        Color tint=hot?gilding:open?jade:fog;
        tablet(x,241,344,261,hot?azure:deep,hot?amber:brass);
        label(i?FString(TEXT("ASCENSION    "))+num(i):lang(TEXT("STANDARD"),TEXT("CLASSIQUE")),cx,278,22,tint,.5f);
        ring(cx,353,45,opacity(tint,.65f),48,0,2);
        ring(cx,353,54,opacity(tint,.34f),12,u.time*.16f,2);
        if(open){
            if(i==0)crest(cx,353,29,tint);
            if(i==1)relic(cx,353,29,flight::Emberbrand,tint);
            if(i==2)relic(cx,353,29,flight::Hourglass,tint);
            if(i==3){
                for(int k=0;k<12;++k){
                    float a=k*UE_TWO_PI/12+u.time*.23f;
                    XY ray(FMath::Cos(a),FMath::Sin(a)),hub(cx,353);
                    line(hub+ray*23,hub+ray*(k%2?29:38),tint,2);
                }
                ring(cx,353,18,tint,32,0,3);
                star(cx,353,10,tint);
            }
            for(int j=0;j<i;++j)star(cx+(j-(i-1)*.5f)*23,408,7,amber);
        }else diamond(cx,353,9,fog);
        title(open?mantle(i):lang(TEXT("Sealed"),TEXT("Scellée")),cx,460,31,open?pearl:fog,.5f,305);
        if(open&&age>.18f&&((hot&&accept)||hit(x,241,344,261)||digit(u.key)==i+1)){
            u.tier=i;request(u.vigil);u.vigil=Action::None;
        }
    }
    int rank=FMath::Clamp(int(u.focus),0,cap);
    const TCHAR* law[]={
        lang(TEXT("The original challenge. Win to unlock Ascension I."),TEXT("La difficulté d’origine. Une victoire ouvre l’Ascension I.")),
        lang(TEXT("Enemies +15% HP. Marked foes explode on death."),TEXT("Ennemis +15 % PV. Les marqués explosent à leur mort.")),
        lang(TEXT("Enemies +30% HP. Healing −35%. Marked foes fire volleys and explode."),TEXT("Ennemis +30 % PV. Soins −35 %. Les marqués tirent en salves et explosent.")),
        lang(TEXT("Enemies +45% HP. Healing −35%. Damage taken +20%. More marks, even on bosses."),TEXT("Ennemis +45 % PV. Soins −35 %. Dégâts subis +20 %. Plus de marqués, même les boss."))};
    const TCHAR* prize[]={
        lang(TEXT("Standard loot"),TEXT("Butin classique")),
        lang(TEXT("Rare or better   •   17% legendary"),TEXT("Rare ou mieux   •   17 % légendaire")),
        lang(TEXT("Epic or better   •   26% legendary"),TEXT("Épique ou mieux   •   26 % légendaire")),
        lang(TEXT("Epic or better   •   35% legendary"),TEXT("Épique ou mieux   •   35 % légendaire"))};
    label(law[rank],800,548,27,pearl,.5f,1402);
    label(prize[rank],800,591,24,jade,.5f,1370);
    flourish(800,640,490,brass);
    label(lang(TEXT("ENDINGS FOUND"),TEXT("FINS DÉCOUVERTES")),800,675,21,amber,.5f);
    for(int i=1;i<=5;++i){
        float x=800+(i-3)*284;
        bool found=(u.collection.endings&(1u<<i))!=0;
        star(x,715,9,found?amber:brass);
        label(found?epilogueName(i):TEXT("?"),x,750,23,found?pearl:fog,.5f,267);
    }
    if(esc||link(88,804,270,lang(TEXT("Esc   Back"),TEXT("Échap   Retour")))){u.vigil=Action::None;u.focus=0;}
    label(lang(TEXT("Click a banner or press Enter to begin"),TEXT("Clique sur une bannière ou appuie sur Entrée pour commencer")),1505,829,24,amber,1,1090);
}
void caravan(){
    backdrop();
    auto& c=u.lobby;
    const int left=flight::vouchers(r.route);
    const int stop=FMath::Clamp(r.wave/3-1,0,2);
    const bool locked=c.playing&&c.chosen>=0;
    title(lang(TEXT("The Lamplighter"),TEXT("L’allumeur de réverbères")),800,99,65,pearl,.5f,1380);
    label(lang(TEXT("The village remembers your aid. Spend your two tokens across chapters 3, 6 and 9."),TEXT("Le village se souvient de ton aide. Répartis tes deux jetons entre les chapitres 3, 6 et 9.")),800,166,25,fog,.5f,1390);
    for(int k=0;k<2;++k){
        float x=588+424*k;
        ring(x,223,18,k<left?amber:brass,12,0,2);
        diamond(x,223,10,k<left?gilding:brass);
    }
    label(FString(lang(TEXT("Personal tokens    "),TEXT("Jetons personnels    ")))+num(left)+TEXT(" / 2"),800,224,26,jade,.5f);
    const TCHAR* goods[]={
        lang(TEXT("Wolf iron"),TEXT("Fer du loup")),lang(TEXT("Hearthstone"),TEXT("Pierre du foyer")),
        lang(TEXT("Witchglass"),TEXT("Verre sorcier")),lang(TEXT("Silk of dusk"),TEXT("Soie du soir")),
        lang(TEXT("Kingsbane"),TEXT("Fléau des rois")),lang(TEXT("Zephyr"),TEXT("Zéphyr")),
        lang(TEXT("Rampart"),TEXT("Rempart")),lang(TEXT("Quickening"),TEXT("Élan")),lang(TEXT("Warm broth"),TEXT("Bouillon chaud"))};
    const TCHAR* note[]={
        lang(TEXT("Deal 12% more damage."),TEXT("Inflige 12 % de dégâts en plus.")),
        lang(TEXT("Gain 18 shield at the start of each chapter, including this one."),TEXT("Gagne 18 de bouclier au début de chaque chapitre, celui-ci compris.")),
        lang(TEXT("Right-click power recharges in 22% less time."),TEXT("Le pouvoir du clic droit se recharge en 22 % de temps en moins.")),
        lang(TEXT("Take 15% less damage."),TEXT("Subis 15 % de dégâts en moins.")),
        lang(TEXT("Deal 40% more damage to bosses and mini-bosses."),TEXT("Inflige 40 % de dégâts en plus aux boss et mini-boss.")),
        lang(TEXT("Dodge recharges in 32% less time."),TEXT("L’esquive se recharge en 32 % de temps en moins.")),
        lang(TEXT("Gain 35 shield."),TEXT("Gagne 35 de bouclier.")),
        lang(TEXT("Reset both power cooldowns and gain 8 s of frenzy."),TEXT("Réinitialise les deux pouvoirs et gagne 8 s de frénésie.")),
        lang(TEXT("Recover up to 28 HP."),TEXT("Récupère jusqu’à 28 PV."))};
    int icons[]={flight::Fang,flight::Aegis,flight::Hourglass,flight::Frostmail,flight::Emberbrand,flight::Wings,flight::Briars,flight::Comet,flight::Chalice};
    if(dx||dy)focus((u.focus+3+dx+dy)%3);
    for(int i=0;i<3;++i){
        float x=113+467*i,cx=x+220;
        int item=i==2?8:(left?stop*2+i:6+i);
        bool on=locked?i==c.chosen:selected(i,x,278,440,436);
        Color tint=on?gilding:item<6?amber:jade;
        tablet(x,278,440,436,on?azure:deep,on?gilding:brass);
        label(num(i+1),x+32,310,23,tint,.5f);
        ring(cx,383,62,opacity(tint,.45f),8,u.time*.19f,2);
        ring(cx,383,56,opacity(tint,.65f),48);
        relic(cx,383,39,icons[item],tint);
        title(goods[item],cx,490,35,pearl,.5f,400);
        paragraph(note[item],cx,534,24,380,fog,.5f);
        label(item<6?lang(TEXT("1 token   •   Until campaign end"),TEXT("1 jeton   •   Jusqu’à la fin")):
               lang(TEXT("Free   •   Instant"),TEXT("Gratuit   •   Immédiat")),cx,663,23,tint,.5f,398);
        if(!locked&&age>.16f&&((on&&accept)||hit(x,278,440,436)||digit(u.key)==i+1)){
            request(Action::Choose,i);
            if(!c.playing)u.last=Page::Play;
        }
    }
    if(c.playing)draftProgress();
    else{
        if(esc)set(Page::Pause);
        label(lang(TEXT("1   /   2   /   3      Choose          •          Esc   Pause"),TEXT("1   /   2   /   3      Choisir          •          Échap   Pause")),800,807,25,fog,.5f);
    }
}
const TCHAR* decision(int wave,int slot)const{
    switch(wave){
    case 1:return slot?lang(TEXT("Raid the treasury   •   +1 find"),TEXT("Pille le trésor   •   +1 trouvaille")):
          lang(TEXT("Save the village   •   Recruit a trader"),TEXT("Sauve le village   •   Marchand allié"));
    case 3:return slot?lang(TEXT("Abandon the fort   •   +2 finds, then foes +20% HP"),TEXT("Abandonne le fort   •   +2 trouvailles, puis ennemis +20 % PV")):
          lang(TEXT("Defend the fort   •   +12 shield each chapter after this"),TEXT("Défends le fort   •   +12 bouclier par chapitre dès le prochain"));
    case 6:return slot?lang(TEXT("Blood pact   •   +16% damage, healing halved"),TEXT("Pacte du sang   •   +16 % dégâts, soins divisés par deux")):
          lang(TEXT("Bless the well   •   Heal 12 HP per chapter from now on"),TEXT("Bénis le puits   •   +12 PV par chapitre dès le prochain"));
    case 10:return slot==2?lang(TEXT("Let the stars judge"),TEXT("Confie le verdict aux étoiles")):
        slot?lang(TEXT("Take the crown"),TEXT("Revêts la couronne")):lang(TEXT("Return the crown"),TEXT("Rends la couronne"));
    default:return TEXT("");
    }
}
FString chronicleLine(const flight::Journey& j)const{
    FString out=j.tier?TEXT("Ascension ")+num(j.tier):FString();
    auto add=[&](const TCHAR* txt){if(out.Len())out+=TEXT("      /      ");out+=txt;};
    if(j.trail[0]==1)add(lang(TEXT("Village saved"),TEXT("Village sauvé")));
    if(j.trail[0]==2)add(lang(TEXT("Treasury raided"),TEXT("Trésor pillé")));
    if(j.trail[2]==1)add(lang(TEXT("Fort held"),TEXT("Fort défendu")));
    if(j.trail[2]==2)add(lang(TEXT("Fort lost"),TEXT("Fort perdu")));
    if(j.trail[5]==1)add(lang(TEXT("Holy well"),TEXT("Puits béni")));
    if(j.trail[5]==2)add(lang(TEXT("Blood pact"),TEXT("Pacte du sang")));
    if(j.trail[3]==3||j.trail[7]==3)add(lang(TEXT("Star key"),TEXT("Clé astrale")));
    return out;
}
