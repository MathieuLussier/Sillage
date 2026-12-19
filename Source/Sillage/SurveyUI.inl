void fieldTools(){
    if(!r.act.active||r.dead||flight::guardianShot(r)>=0)return;
    auto& c=u.lobby;
    auto& trial=r.survey;
    bool shortcut=true;
    for(int j=0;j<BindCount;++j)if(s.key(j)==u.key)shortcut=false;
    if(shortcut&&u.key==EKeys::F8){u.trialPanel=!u.trialPanel;u.termsOpen=u.actChart=false;u.sound=1;}
    if(shortcut&&u.key==EKeys::F1){u.termsOpen=!u.termsOpen;u.trialPanel=u.actChart=false;u.sound=1;}
    if(u.termsOpen){
        if(over(349,133,902,642))u.pickHover=true;
        tablet(349,133,902,642,opacity(ink,.986f),brass);
        label(lang(TEXT("Combat glossary"),TEXT("Lexique de combat")),383,172,30,gilding);
        label(lang(TEXT("F1    Close"),TEXT("F1    Fermer")),1218,172,22,jade,1,170);
        if(hit(1042,143,192,56)){u.termsOpen=false;return;}
        for(int t=1,j=0;t<=LastRune;t*=2,++j){
            const float top=201+j*34;
            if(over(376,top,273,33))u.fieldTerm=t;
            if(u.fieldTerm==t)tablet(376,top,273,33,azure,brass);
            runeIcon(t,398,top+17,.76f);
            label(runeName(t),424,top+17,21,t==u.fieldTerm?pearl:fog,0,216);
        }
        const int term=u.fieldTerm;
        box(678,216,1,508,steel);
        runeIcon(term,742,288,1.58f);
        label(runeName(term),792,288,32,runeTone(term),0,408);
        paragraph(runeText(term,r),721,351,25,466,pearl);
        if(term==Precision||term==Spell||term==HasteSign||term==Guard){
            const auto stats=flight::powerStats(r);
            FString value;
            if(term==Precision)value=r.perks[53]?FString(lang(TEXT("Guaranteed below "),TEXT("Garanti à partir de ")))+num(r.rankValue(53))+lang(TEXT("% HP or less."),TEXT(" % de PV ou moins.")):
                lang(TEXT("A 100% chance guarantees a critical hit on eligible attacks."),TEXT("À 100 %, chaque attaque éligible inflige un coup critique."));
            if(term==Spell)value=FString(lang(TEXT("Base damage per hit   "),TEXT("Dégâts de base par coup   ")))+measure(stats.damage)+lang(TEXT(". Press P in the pause menu for the full sequence."),TEXT(". Tapez P dans le menu de pause pour le détail."));
            if(term==HasteSign)value=measure(flight::attackRate(r))+lang(TEXT(" attacks per second right now."),TEXT(" attaques par seconde en ce moment."));
            if(term==Guard)value=FString(lang(TEXT("Current shield   "),TEXT("Bouclier actuel   ")))+measure(r.shield);
            paragraph(value,721,535,23,446,jade);
        }
        if(term==Flame||term==Frost||term==Brand){
            label(lang(TEXT("Combines on the same enemy"),TEXT("Sur le même ennemi")),721,487,22,gilding);
            const TCHAR* recipe=term==Flame?lang(TEXT("Add Chill for a burst of steam. It deals 48 damage and pushes regular foes back."),
                TEXT("Ajoutez du givre pour libérer de la vapeur. Elle inflige 48 dégâts et repousse les ennemis ordinaires.")):
                term==Frost?lang(TEXT("Add Mark to deal 26 damage, interrupt regular foes and chill the group for 3 s."),
                TEXT("Ajoutez une marque pour infliger 26 dégâts, interrompre les ennemis ordinaires et givrer le groupe 3 s.")):
                lang(TEXT("Add Burn for 20 damage and 2 shield per target, up to 6 shield."),
                TEXT("Ajoutez une brûlure pour infliger 20 dégâts et gagner 2 de bouclier par cible, jusqu’à 6."));
            paragraph(recipe,721,522,21,460,pearl);
        }
        box(721,637,462,1,steel);
        label(lang(TEXT("Right click"),TEXT("Clic droit")),721,671,20,fog);
        label(fr(flight::Powers[r.pilot].name),1180,671,22,jade,1,305);
        label(lang(TEXT("Shift"),TEXT("Maj")),721,711,20,fog);
        label(fr(flight::Skills[r.pilot].name),1180,711,22,gilding,1,305);
        return;
    }
    if(trial.enabled&&!u.trialPanel){
        tablet(19,168,245,36,opacity(ink,.91f),amber);
        label(lang(TEXT("F8    Playtest active"),TEXT("F8    Réglages de test")),36,186,20,gilding,0,214);
    }
    if(u.actChart){
        // Max-size health and shield end at x=470, the objective starts at
        // x=1182. Keep the lower edge above Ossuary, status and pouch hints.
        tablet(482,32,684,698,opacity(ink,.985f),brass);
        label(lang(TEXT("The Gloamfen"),TEXT("Les Marais du Crépuscule")),505,63,28,gilding,0,468);
        label(lang(TEXT("M    Close"),TEXT("M    Fermer")),1143,63,20,jade,1,136);
        if(hit(994,37,158,51)){u.actChart=false;return;}
        const int goal=flight::nearestObjective(r.act,r.p);
        marchChart(499,94,goal,true);
        label(lang(TEXT("You"),TEXT("Vous")),562,693,20,pearl,0,100);
        diamond(544,693,6,pearl);
        label(lang(TEXT("Party"),TEXT("Groupe")),699,693,20,hex(0x85d4ff),0,112);diamond(681,693,6,hex(0x85d4ff));
        label(lang(TEXT("Route"),TEXT("Route")),846,693,20,amber,0,114);diamond(828,693,6,amber);
        label(lang(TEXT("Detours"),TEXT("Détours")),996,693,20,jade,0,129);diamond(978,693,6,jade);
        if(over(482,32,684,698))u.pickHover=true;
        return;
    }
    if(!u.trialPanel){
        if(u.pickOpen||!u.hasCursor)return;
        if(!u.hasCursor||u.pickHover)return;
        int chosen=-1;float best=1.e6f;
        for(int i=0;i<r.nEnemies;++i){
            const auto& e=r.enemies[i];const float x=e.p.x-u.cursorWorld.x,y=e.p.y-u.cursorWorld.y;
            const float d=x*x+y*y;
            if(d<best&&d<(e.r+.85f)*(e.r+.85f)&&e.hp>0){best=d;chosen=i;}
        }
        if(chosen<0){
            for(int j=0;j<r.nZones;++j){
                const auto& shrine=r.zones[j];
                if(shrine.kind!=flight::Shrine)continue;
                const float gapX=shrine.a.x-u.cursorWorld.x,gapY=shrine.a.y-u.cursorWorld.y;
                if(gapX*gapX+gapY*gapY>FMath::Square(shrine.r+.68f))continue;
                tipName=runeName(ShrineSign);tipBits=ShrineSign;tipX=mx;tipY=my;tipRun=&r;
                tipLine=measure(shrine.time)+lang(TEXT(" s left"),TEXT(" s restantes"));break;
            }
            return;
        }
        const auto& e=r.enemies[chosen];FString tags;
        auto tag=[&](const TCHAR* effect,float value){
            if(value>0)tags+=FString(TEXT("   •   "))+effect+TEXT(" ")+num(FMath::CeilToInt(value))+TEXT("s");
        };
        tag(lang(TEXT("Chill"),TEXT("Givre")),e.chill);
        tag(lang(TEXT("Burn"),TEXT("Brûlure")),e.burn);
        tag(lang(TEXT("Mark"),TEXT("Marque")),e.mark);
        if(e.ward)tags+=lang(TEXT("   •   Guard"),TEXT("   •   Garde"));
        for(const auto& mark:r.signature.wounds)if(mark.uid==e.uid&&mark.time&&mark.stacks)
            tags+=FString(lang(TEXT("   •   Wounds ×"),TEXT("   •   Plaies ×")))+num(mark.stacks);
        const float span=FMath::Clamp(float(width(tags,19))+176,174.f,630.f);
        const float x=FMath::Clamp(mx-span*.5f,28.f,1572.f-span),y=FMath::Clamp(my-85.f,115.f,716.f);
        tablet(x,y,span,42,opacity(ink,.94f),steel);
        gauge(x+11,y+33,span-22,3,e.hp,e.maxHp,ember);
        label(num(FMath::CeilToInt(e.hp))+TEXT(" / ")+num(FMath::CeilToInt(e.maxHp))+tags,x+13,y+17,19,pearl,0,span-26);
        return;
    }
    const bool owner=!c.playing||c.host;
    constexpr float x=48,y=214,w=460;
    if(over(x,y,w,447))u.pickHover=true;
    tablet(x,y,w,447,opacity(ink,.986f),brass);
    label(lang(TEXT("Playtest   /   F8"),TEXT("Essais   /   F8")),x+24,y+34,26,gilding);
    auto button=[&](int action,float left,float top,float size,const TCHAR* text,bool allow){
        const bool hot=allow&&over(left,top,size,38);
        tablet(left,top,size,38,hot?azure:ink,hot?jade:allow?brass:steel);
        label(text,left+size*.5f,top+18,21,allow?pearl:fog,.5f,size-10);
        if(allow&&hit(left,top,size,38)){c.tuneAction=action;++c.tuneSerial;u.sound=1;}
    };
    button(1,x+258,y+15,180,trial.enabled?lang(TEXT("End test"),TEXT("Arrêter le test")):lang(TEXT("Enable"),TEXT("Activer")),owner);
    const TCHAR* names[]={lang(TEXT("Enemy HP"),TEXT("PV ennemis")),lang(TEXT("Boss HP"),TEXT("PV des boss")),
        lang(TEXT("Incoming damage"),TEXT("Dégâts reçus")),lang(TEXT("Assault frequency"),TEXT("Fréquence des assauts")),lang(TEXT("Patrol size"),TEXT("Taille des patrouilles"))};
    for(int j=0;j<5;++j){
        float top=y+82+j*53;
        label(names[j],x+23,top+18,21,pearl,0,226);
        button(3+j*2,x+256,top,44,TEXT("−"),trial.enabled!=0);
        label(num(trial.factor[j])+TEXT("%"),x+347,top+18,22,trial.factor[j]==100?pearl:jade,.5f,91);
        button(4+j*2,x+394,top,44,TEXT("+"),trial.enabled!=0);
    }
    button(2,x+22,y+359,184,lang(TEXT("Reset all"),TEXT("Réinitialiser")),trial.enabled!=0);
    label(trial.enabled?lang(TEXT("Shared   •   Live"),TEXT("Partagé   •   En direct")):lang(TEXT("Host activation"),TEXT("Activation par l’hôte")),x+437,y+378,20,jade,1,220);
    label(lang(TEXT("Applies to everyone. Changes logged by host."),TEXT("Pour tout le groupe. Journal chez l’hôte.")),x+23,y+420,18,fog,0,416);
}
