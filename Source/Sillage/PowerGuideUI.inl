// One teaching card per input. Values for the hero in play come from the same
// powerStats call as combat. In the lobby the preview uses the co-op loadout.
struct PowerLesson {
    FString aim, effect, fact;
};
struct Lesson {
    PowerLesson primary,shift;
    FString weaponRule;
};
FString measure(float value) const {
    FString result=decimal(value,2);
    while(result.EndsWith(TEXT("0")))result.LeftChopInline(1);
    if(result.EndsWith(TEXT("."))||result.EndsWith(TEXT(",")))result.LeftChopInline(1);
    return result;
}
#include "NativeRules.inl"
Lesson explain(const flight::Run& a,const flight::PowerStats& v)const{
    const int k=a.pilot;
    const auto tech=flight::techniqueStats(a);
    const auto self=lang(TEXT("Centred on you"),TEXT("Autour de vous"));
    const auto ground=lang(TEXT("At the cursor"),TEXT("Au sol, sous le curseur"));
    const auto bearing=lang(TEXT("Towards the cursor"),TEXT("En direction du curseur"));
    const auto mobile=lang(TEXT("Follows your movement"),TEXT("Suit vos déplacements"));
    const auto powerAim=k==1?bearing:k==2||k==6||k==7?ground:k==3?
        lang(TEXT("Aim at your destination"),TEXT("Visez votre point d’arrivée")):
        k==4&&a.path!=1?lang(TEXT("Stays where you cast it"),TEXT("Reste au point de lancement")):
        k==8?lang(TEXT("Summoned at your side"),TEXT("Invocation à vos côtés")):mobile;
    const auto skillAim=k==2&&a.spec!=2?bearing:k==3?
        lang(TEXT("Nearest enemy within 15 m"),TEXT("Cible la plus proche à 15 m ou moins")):
        k==8?lang(TEXT("At each Skeleton or at your feet"),TEXT("Sur chaque Squelette ou à vos pieds")):self;
    FString impact;
    if(k==8){
        impact=measure(v.damage)+lang(TEXT(" damage per Skeleton hit"),TEXT(" dégâts par frappe de Squelette"));
        if(a.blessed>0)impact+=TEXT("   •   ")+fr(flight::Skills[4].name)+TEXT("   ")+measure(a.blessed)+TEXT(" s");
    }else{
        impact=num(v.beats)+TEXT(" × ")+measure(v.damage);
        if(v.finish!=v.damage)impact=num(v.beats-1)+TEXT(" × ")+measure(v.damage)+TEXT("  +  ")+measure(v.finish);
        impact+=lang(TEXT(" damage   •   Radius "),TEXT(" dégâts   •   Rayon "))+measure(v.radius)+TEXT(" m");
    }
    const TCHAR* notes[]={
        lang(TEXT("Only enemy projectiles are blocked."),TEXT("Seuls les projectiles ennemis sont bloqués.")),
        lang(TEXT("Pull interrupts charges. Bosses resist it."),TEXT("L’attraction interrompt les charges. Les chefs y résistent.")),
        lang(TEXT("Several arrows can hit one target."),TEXT("Plusieurs flèches peuvent toucher une même cible.")),
        lang(TEXT("A lone enemy takes one hit."),TEXT("Une cible isolée ne subit qu’un impact.")),
        lang(TEXT("Cannot revive fallen allies."),TEXT("Ne ranime pas les alliés à terre.")),
        lang(TEXT("Haste refreshes without stacking."),TEXT("Hâte se renouvelle sans se cumuler.")),
        lang(TEXT("Chill persists after the hit."),TEXT("Givre persiste après l’impact.")),
        lang(TEXT("Mark persists after the hit."),TEXT("Marque persiste après l’impact.")),
        lang(TEXT("Overlapping explosions stack."),TEXT("Les explosions se cumulent."))
    };
    FString fact=notes[k];
    if(k==5&&a.spec==3)fact=lang(TEXT("Haste lasts 6 s. Healing lasts 4 s."),TEXT("Hâte dure 6 s. Le soin dure 4 s."));
    if(a.pending==9&&(k==6||k==7))fact=lang(TEXT("Your oath prevents Shield gains."),TEXT("Votre serment empêche tout gain de Bouclier."));
    return {{powerAim,nativeRule(a,1,v,tech),impact},{skillAim,nativeRule(a,2,v,tech),fact},nativeRule(a,0,v,tech)};
}
void minionCount(const flight::Run& run){
    brief(666,472,388,lang(TEXT("Skeletons"),TEXT("Squelettes")),num(flight::legion(run).size));
}
void extraBenefits(int k,const flight::PowerStats& v){
    if(v.heal>0)brief(666,527,388,k==8?lang(TEXT("Heal per strike"),TEXT("Soin par coup")):
        lang(TEXT("Heal per target"),TEXT("Soin par cible")),measure(v.heal));
    if(v.shield>0)brief(1118,527,388,lang(TEXT("Shield per gust"),TEXT("Bouclier par rafale")),measure(v.shield));
}
void powerCard(float x,const flight::Run& run,const PowerLesson& lesson,bool shift,float cooldown){
    const int k=run.pilot;
    const Color accent=shift?jade:amber;
    const Color head=hex(shift?0x163337:0x382B20);
    tablet(x,240,697,387,opacity(deep,.96f),opacity(accent,.82f));
    fade(x+13,247,670,106,opacity(head,.98f),opacity(deep,.2f));
    ring(x+64,301,38,opacity(accent,.7f),32,0,1.6f);
    if(shift){
        ring(x+64,301,27,accent,4,0,2);
        star(x+64,301,20,accent);
    }else weapon(x+64,301,25,k,accent);
    label((shift?shiftKey():bind(Power)).ToUpper(),x+127,277,23,accent,0,231);
    label(FString(lang(TEXT("Cooldown   "),TEXT("Recharge   ")))+measure(cooldown)+TEXT(" s"),
          x+664,277,23,accent,1,282);
    title(fr(shift?flight::Skills[k].name:flight::Powers[k].name),x+126,322,36,pearl,0,532);
    box(x+30,356,637,1,opacity(accent,.4f));
    diamond(x+37,389,5,accent);
    label(lesson.aim,x+56,389,24,accent,0,611);
    int rows=cardParagraph(lesson.effect,x+33,432,24,630,107,pearl,0,true,4,k);
    u.guideLines=FMath::Max(rows,u.guideLines);
    box(x+30,554,637,1,opacity(accent,.35f));
    label(lesson.fact,x+349,589,23,accent,.5f,636);
}
void powerOverview(const flight::Run& run,const flight::PowerStats& v,const Lesson& lesson){

    u.guideLines=0;
    powerCard(88,run,lesson.primary,false,v.delay);
    powerCard(815,run,lesson.shift,true,flight::techniqueDelay(run));
    tablet(88,649,1424,130,opacity(ink,.93f),brass);
    auto symbols=[&](const FString& text){return terms(text,run.pilot);};
    const int bits=symbols(lesson.primary.effect)|symbols(lesson.shift.effect)|symbols(lesson.primary.fact)|
        symbols(lesson.shift.fact)|symbols(lesson.weaponRule)|Recovery;
    const int term=focusRune(100000+run.pilot,bits,hit(88,649,435,130));
    if(term){
        runeIcon(term,153,709,1.2f,run.pilot);
        label(runeName(term),182,698,24,runeTone(term),0,315);
        label(shortcut(TEXT("F"),TEXT("RB"),lang(TEXT("Next term"),TEXT("Terme suivant"))),182,737,19,fog,0,315);
        box(517,674,1,80,opacity(brass,.64f));
        cardParagraph(runeText(term,run),555,695,23,913,77,pearl,0,false);
        return;
    }
    weapon(149,714,33,run.pilot,amber);
    label(lang(TEXT("Auto-attack"),TEXT("Attaque automatique")),205,692,25,pearl,0,282);
    label(measure(flight::attackRate(run))+TEXT(" / s   •   ")+shortcut(TEXT("F"),TEXT("RB"),lang(TEXT("Terms"),TEXT("Lexique"))),205,736,21,jade,0,288);
    box(517,674,1,80,opacity(brass,.64f));
    const int rows=cardParagraph(lesson.weaponRule,550,681,22,928,83,pearl,0,true,3,run.pilot);
    u.guideLines=FMath::Max(rows+1,u.guideLines);
}
static constexpr int BookFont=21, BookWidth=632, BookRoom=69, BookLines=3;
void artBook(const flight::Run& run){
    u.guideLines=0;
    const int rankKey=digit(u.key);
    // The pilot and guide pages already map the D-pad onto dx.
    const int stepRank=u.key==EKeys::Gamepad_DPad_Right?1:u.key==EKeys::Gamepad_DPad_Left?-1:dx;
    if(rankKey>=1&&rankKey<=flight::MaxRank)u.guideRank=rankKey;
    else if(stepRank)u.guideRank=(u.guideRank+stepRank+flight::MaxRank+1)%(flight::MaxRank+1);
    if(link(1190,812,310,shortcut(TEXT("N"),TEXT("A"),lang(TEXT("Next page    "),TEXT("Page suivante    ")))+num(u.artPage+1)+TEXT(" / 3"))||u.key==EKeys::N||u.key==EKeys::Gamepad_FaceButton_Bottom){u.artPage=(u.artPage+1)%3;u.sound=1;}
    int pageBits=0;
    for(int jCard=0;jCard<4;++jCard){
        const int i=4*u.artPage+jCard;
        const auto& art=flight::Arts[run.pilot][i];
        const int rank=run.artRank(i);
        const int quality=flight::powerRarity(flight::Normal,flight::NPerks+i);
        const auto tone=rarityColor(quality);
        const float x=88+727*(i%2),y=240+279*(jCard/2);
        tablet(x,y,697,260,opacity(ink,.96f),opacity(tone,.68f));
        fade(x+12,y+10,673,77,opacity(tone,.14f),deep);
        choiceSeal(x+60,y+49,31,ArtMarks[run.pilot][i],run.pilot,tone);
        label(fr(art.card.name),x+111,y+49,29,pearl,0,389);
        label(FString(rarity(quality)).ToUpper(),x+662,y+49,20,tone,1,146);
        int selected=u.guideRank?u.guideRank:FMath::Max(1,rank);
        for(int j=1;j<=3;++j){
            const float xx=x+31+215*(j-1);
            const bool hot=over(xx,y+190,205,47);
            if(hot){selected=j;if(click)u.guideRank=j;}
            const auto color=hot||u.guideRank==j||(!u.guideRank&&rank==j)?tone:fog;
            const bool highlighted=hot||u.guideRank==j||(!u.guideRank&&rank==j);
            tablet(xx,y+190,205,47,opacity(tone,highlighted?.16f:.025f),opacity(color,highlighted?.94f:.30f));
            if(highlighted)box(xx+22,y+233,161,2,tone);
            label(j==1?TEXT("I"):j==2?TEXT("II"):TEXT("III"),xx+32,y+214,21,color,.5f);
            if(j<=rank)diamond(xx+65,y+214,4,tone);
            label(num(art.amount[j-1]),xx+130,y+214,25,color,.5f,110);
        }
        FString info=artDescription(run.pilot,i,selected);
        label(artScale(run.pilot,i,selected,false),x+111,y+80,19,jade,0,545);
        int rows=cardParagraph(info,x+33,y+110,BookFont,BookWidth,BookRoom,pearl,0,true,BookLines,run.pilot);
        u.guideLines=FMath::Max(rows,u.guideLines);
        pageBits|=terms(info,run.pilot);
    }
    const int term=focusRune(100100+run.pilot*3+u.artPage,pageBits,hit(305,798,859,70));
    if(term){
        label(FString(u.padHints?TEXT("RB    •    "):TEXT("F    •    "))+runeName(term),735,815,20,runeTone(term),.5f,851);
        label(runeText(term,run),735,845,21,pearl,.5f,854);
    }else if(u.padHints)label(lang(TEXT("D-pad   Rank    •    Diamonds show owned ranks    •    RB   Terms"),
        TEXT("Croix   Rang    •    Losanges des rangs acquis    •    RB   Lexique")),735,837,21,fog,.5f,861);
    else label(lang(TEXT("1 / 2 / 3   Preview rank    •    Diamonds show owned ranks    •    F   Terms"),
        TEXT("1 / 2 / 3   Rang    •    Losanges des rangs acquis    •    F   Lexique")),735,837,21,fog,.5f,861);
}
void powerPage(const flight::Run& run){
    if(link(655,123,303,shortcut(TEXT("C"),TEXT("X"),u.showArts?lang(TEXT("Powers"),TEXT("Pouvoirs")):
        lang(TEXT("Class arts"),TEXT("Arts de classe"))))||u.key==EKeys::C||u.key==EKeys::Gamepad_FaceButton_Left){
        u.showArts=!u.showArts;u.guideRank=0;u.sound=1;
    }
    if(u.showArts){artBook(run);return;}
    const auto stats=flight::powerStats(run);
    const auto lesson=explain(run,stats);
    if(link(1052,812,458,shortcut(TEXT("D"),TEXT("Y"),u.powerNumbers?lang(TEXT("Actions"),TEXT("Actions")):
        lang(TEXT("Numbers and evolution"),TEXT("Chiffres et évolution"))))||u.key==EKeys::D||u.key==EKeys::Gamepad_FaceButton_Top){
        u.powerNumbers=!u.powerNumbers;u.sound=1;
    }
    if(u.powerNumbers)powerBreakdown(run,stats,lesson);
    else powerOverview(run,stats,lesson);
    if(run.spec>0&&run.spec<=4){
        auto& role=flight::Calls[run.pilot][run.spec-1];
        label(fr(role.name),664,816,22,jade,.5f,701);
        label(fr(role.desc),664,847,21,pearl,.5f,713);
        if(over(310,806,700,62))inspectArea(310,806,700,62,fr(role.name),terms(fr(role.desc)),fr(role.desc),&run);
        return;
    }
    label(u.powerNumbers?lang(TEXT("Base damage before weapon and target modifiers."),TEXT("Dégâts de base avant bonus d’arme et effets sur la cible.")):
        lang(TEXT("Each action has its own Cooldown."),TEXT("Chaque action a sa propre recharge.")),656,837,22,fog,.5f,700);
}
const flight::Run& previewRun(int k,bool party){
    const bool saved=party&&u.lobby.resume;
    const auto kit=saved?u.lobby.savedKit:flight::training(p,k);
    const int talents=kit.talents;
    if(!u.preview||u.preview->pilot!=k||u.preview->talents!=talents||flight::training(*u.preview).forge!=kit.forge||age==0){
        u.preview=MakeShared<flight::Run>();
        flight::startTrained(*u.preview,kit,1,k);
        // Act I uses its own early power growth curve. A vanilla Run would
        // preview the historic arena damage and focus bonus.
        flight::beginAct(*u.preview);
    }
    u.preview->charm=saved?u.lobby.savedCharm:u.charm;
    u.preview->gear=saved?u.lobby.savedGear:u.collection.rack.kit(k);
    // Legendary gestures and inscription effects depend on the exact
    // copy. Refresh both pieces even if the selected hero stays the same.
    u.preview->imprint=saved?u.lobby.savedImprint:u.collection.rack.imprint(k);
    return *u.preview;
}
void powerPreview(int k,bool party){
    powerPage(previewRun(k,party));
    if((party||u.page==Page::Sheet)&&!u.lobby.pending&&!u.lobby.playing&&
        (link(988,123,512,shortcut(TEXT("G"),TEXT("RT"),lang(TEXT("Demo on training dummy"),TEXT("Démo sur mannequin"))))||
         u.key==EKeys::G||u.key==EKeys::Gamepad_RightTrigger)){
        u.inspectPowers=false;
        if(!party)homeCamp();
        auto& camp=u.lobby;
        camp.camp=true;camp.table=false;camp.ready=false;
        camp.destination=haven::Dummy;u.demoMode=4;
    }
}
void inspectButton(float x,float y,float w,bool compact=false){
    const auto* caption=compact?lang(TEXT("P   Powers"),TEXT("P   Pouvoirs")):
        lang(TEXT("P    Power details"),TEXT("P    Fiche des pouvoirs"));
    if(link(x,y,w,caption)||u.key==EKeys::P||(u.lobby.help&&u.key==EKeys::Gamepad_FaceButton_Top)){
        u.preview.Reset();u.inspectPowers=true;u.inspectStats=false;u.statDetails=false;u.powerNumbers=false;u.showArts=false;
        u.sound=2;
    }
}
void inspectPage(){
    const bool online=u.page==Page::Play;
    const bool live=online||(u.page==Page::Guide&&u.back==Page::Pause);
    const bool group=u.page==Page::Company||u.page==Page::Lobby;
    const int k=live?r.pilot:group?(u.lobby.resume?u.lobby.savedPilot:u.lobby.pilot):u.page==Page::Guide?u.guideHero:u.focus;
    backdrop();
    top(live&&u.inspectStats?lang(TEXT("Statistics"),TEXT("Statistiques")):lang(TEXT("Power details"),TEXT("Fiche des pouvoirs")),false);
    label(fr(flight::Pilots[k].name),1504,70,25,jade,1,920);
    if(live){
        if(online)label(lang(TEXT("Combat continues online"),TEXT("Le combat continue en ligne")),1504,155,26,amber,1,501);
        if(link(338,123,283,shortcut(TEXT("Tab"),TEXT("LB"),u.inspectStats?lang(TEXT("Powers"),TEXT("Pouvoirs")):
            lang(TEXT("Statistics"),TEXT("Statistiques"))))||u.key==EKeys::Tab||u.key==EKeys::Gamepad_LeftShoulder){
            u.inspectStats=!u.inspectStats;u.showArts=false;u.powerNumbers=u.statDetails=false;u.sound=1;
        }
        if(u.inspectStats)statistics();else powerPage(r);
    }else powerPreview(k,group);
    if(back()||u.key==EKeys::P||u.key==EKeys::Gamepad_FaceButton_Right){u.inspectStats=false;u.inspectPowers=false;u.sound=2;}
}
