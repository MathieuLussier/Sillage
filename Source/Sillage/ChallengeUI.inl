const TCHAR* difficultyName(int mode)const{
    const TCHAR* names[]={TEXT("Normal"),lang(TEXT("Veteran"),TEXT("Vétéran")),
        lang(TEXT("Nightmare"),TEXT("Cauchemar")),TEXT("Inferno")};
    return names[FMath::Clamp(mode,0,3)];
}
void difficultyLink(float x,float y,float width,bool room){
    auto& c=u.lobby;
    int current=room?c.challenge:u.challenge;
    FString text=FString(lang(TEXT("Difficulty    /    "),TEXT("Difficulté    /    ")))+difficultyName(current);
    if(room&&(!c.host||c.resume)){
        tablet(x,y,width,49,opacity(ink,.96f),brass);
        label(text,x+width*.5f,y+25,23,jade,.5f,width-30);
    }else if(link(x,y,width,TEXT("H    ")+text)||(!c.editing&&u.key==EKeys::H)){
        u.showDifficulty=true;u.savedFocus=u.focus;u.focus=current;u.entered=u.time;
    }
}
void difficultyMenu(){
    auto& c=u.lobby;
    const bool solo=u.page==Page::Pilots,room=u.page==Page::Lobby;
    if(room&&(c.playing||!c.host||c.resume)){u.showDifficulty=false;return;}
    const bool campaign=solo?u.campaign:c.campaign;
    backdrop();
    top(lang(TEXT("Difficulty"),TEXT("Difficulté")),false);
    label(FString(modeName(campaign))+TEXT("    /    ")+(solo?TEXT("Solo"):lang(TEXT("Whole party"),TEXT("Groupe entier"))),1500,71,26,jade,1,720);
    label(lang(TEXT("Choose the challenge for this run"),TEXT("Choisis la difficulté de cette partie")),1500,157,27,pearl,1,950);
    const TCHAR* details[]={
        lang(TEXT("The original enemy strength and pace."),TEXT("Force et rythme d’origine des ennemis.")),
        lang(TEXT("More elites, faster pursuit and shorter breaks."),TEXT("Plus d’élites, poursuites plus rapides et répits plus courts.")),
        lang(TEXT("Mixed escorts and an extra attack for bosses."),TEXT("Escortes mixtes et attaque supplémentaire des boss.")),
        lang(TEXT("Volatile elites, boss barrages and rings of fire."),TEXT("Élites instables, barrages des boss et cercles de feu."))};
    const Color hues[]={jade,hex(0x70B8FF),hex(0xC094FF),ember};
    int selectedChallenge=-1;
    if(dx||dy)focus((u.focus+4+dx+dy)%4);
    for(int i=0;i<4;++i){
        float x=85+i*360.f,cx=x+174;
        const auto& law=flight::Trials[i];
        const auto tint=hues[i];
        bool hot=selected(i,x,247,348,415);
        tablet(x,247,348,415,hot?azure:opacity(ink,.97f),hot?tint:brass);
        if(hot)box(x+14,251,320,3,tint);
        label(num(i+1),x+30,281,21,tint,.5f);
        for(int pips=0;pips<=i;++pips)diamond(cx+(pips-i*.5f)*24,293,8,tint);
        title(difficultyName(i),cx,351,39,tint,.5f,310);
        flourish(cx,393,136,brass);
        auto stat=[&](float y,const TCHAR* key,int value,Color color){
            label(key,x+30,y,22,pearl,0,177);
            label(num(value)+TEXT(" %"),x+317,y,22,color,1,94);
        };
        stat(432,lang(TEXT("Enemy HP"),TEXT("PV ennemis")),law.life,pearl);
        stat(473,lang(TEXT("Damage"),TEXT("Dégâts subis")),law.damage,pearl);
        stat(514,lang(TEXT("Wave size"),TEXT("Effectif")),law.density,pearl);
        stat(555,lang(TEXT("Shards"),TEXT("Éclats")),100+law.loot,tint);
        int best=u.records[campaign?1:0][i];
        label(FString(lang(TEXT("Personal best   •   "),TEXT("Record   •   ")))+(best?num(best):TEXT("—"))+(campaign?TEXT(" / 10"):lang(TEXT(" waves"),TEXT(" vagues"))),cx,618,21,amber,.5f,302);
        if(age>0&&((hot&&accept)||hit(x,247,348,415)||digit(u.key)==i+1)){
            selectedChallenge=i;
        }
    }
    label(details[FMath::Clamp(int(u.focus),0,3)],800,713,27,pearl,.5f,1400);
    label(room?lang(TEXT("Changing difficulty cancels Ready for everyone."),TEXT("Changer la difficulté annule le statut prêt de tout le groupe.")):
        lang(TEXT("Higher difficulties improve loot and unlock stronger gear. XP stays the same."),TEXT("Les difficultés supérieures améliorent le butin et débloquent des pièces plus puissantes. XP inchangée.")),800,764,23,jade,.5f,1450);
    label(lang(TEXT("1 – 4   Select     /     Enter   Apply"),TEXT("1 – 4   Choisir     /     Entrée   Appliquer")),1500,835,22,amber,1);
    if(selectedChallenge>=0){u.focus=u.savedFocus;request(Action::Difficulty,selectedChallenge);}
    else if(back()){u.showDifficulty=false;u.focus=u.savedFocus;}
}
