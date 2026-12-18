// Sigils echo the silhouettes in the chambers and on the trophy shelf.
void medallion(float x,float y,float size,int sides,Color tone){
    ring(x,y,size,opacity(tone,.36f),64,0,2);
    ring(x,y,size*.91f,tone,sides,-UE_PI*.5f,2);
    ring(x,y,size*.68f,tone,sides,UE_PI*.5f,2);
    for(int i=0;i<sides;++i){
        float a=i*2.f*UE_PI/sides-UE_PI*.5f;
        diamond(x+size*.91f*FMath::Cos(a),y+size*.91f*FMath::Sin(a),size*.094f,tone);
    }
    diamond(x,y,size*.25f,tone);
    diamond(x,y,size*.14f,deep);
}
// This preview has one guardian. Later acts can expose the other trophies
// without changing any saved equipment identifiers.
void trophyPage(){
    const bool owned=(u.trophies&1)!=0;
    const bool worn=u.charm==1;
    const Color tone=owned?jade:amber;
    tablet(92,246,1412,504,opacity(ink,.93f),brass);
    label(FString(modeName(true))+TEXT("     /     ")+actTitle(),152,307,25,tone,0,530);
    ring(392,510,142,opacity(tone,.21f),64,0,1.6f);
    medallion(392,510,112,3,tone);
    flourish(392,682,256,brass);
    title(lang(TEXT("Heartwood"),TEXT("Cœur de sève")),778,358,48,pearl,0,632);
    label(lang(TEXT("Recover 3 HP each time you dodge."),TEXT("Chaque esquive rend 3 PV.")),778,439,29,jade,0,632);
    paragraph(lang(TEXT("Defeat the guardian to win this trophy. Equip it before your next run in solo or co-op."),
        TEXT("Battez le gardien pour gagner ce trophée. Équipez-le avant votre prochaine partie solo ou coop.")),778,509,24,610,fog);
    if(owned){
        if(link(778,629,490,worn?lang(TEXT("Enter    Remove"),TEXT("Entrée    Retirer")):lang(TEXT("Enter    Equip"),TEXT("Entrée    Équiper")))||accept)
            request(Action::Charm,0);
    }else label(lang(TEXT("Locked   •   Finish Act I"),TEXT("Verrouillé   •   Terminez l’acte I")),778,648,25,amber);
    preparationNote();
    if(back()||u.key==EKeys::I)set(u.back);
}
void vaultChoice(){
    backdrop();
    const auto& v=r.vault;
    auto& c=u.lobby;
    const bool group=c.playing,locked=group&&c.chosen>=0;
    top(lang(TEXT("The threshold"),TEXT("Le seuil")),false);
    label(FString(lang(TEXT("CHAMBER    "),TEXT("SALLE    ")))+num(v.room)+TEXT(" / 3"),1500,152,28,amber,1);
    title(FString(lang(TEXT("At stake     "),TEXT("En jeu     ")))+num(v.stake)+lang(TEXT(" loot rolls    •    "),TEXT(" tirages    •    "))+num(6*v.stake)+lang(TEXT(" shards"),TEXT(" éclats")),800,249,39,gilding,.5f,1344);
    nav(2);
    if(dx)focus(1-u.focus);
    for(int i=0;i<2;++i){
        float x=100+i*720.f;
        bool best=locked?i==c.chosen:selected(i,x,316,680,423);
        Color tone=i?ember:jade;
        tablet(x,316,680,423,best?azure:deep,best?tone:brass);
        medallion(x+340,423,72,i?3:6,tone);
        title(i?lang(TEXT("Go deeper"),TEXT("Descendre")):lang(TEXT("Extract"),TEXT("Extraire")),x+340,549,44,best?pearl:tone,.5f,600);
        paragraph(i?lang(TEXT("Fight for more loot. A wipe costs everything still at stake."),TEXT("Cherche plus de butin. Une défaite te coûte toute la mise.")):
            lang(TEXT("Secure the haul and return to the campaign."),TEXT("Mets le butin à l’abri et reprends la campagne.")),x+340,602,24,556,fog,.5f);
        int total=c.ballots[0]+c.ballots[1];
        FString votes=group?TEXT("   •   ")+num(c.ballots[i])+TEXT(" / ")+num(total)+TEXT("     ")+decimal(total?100.f*c.ballots[i]/total:50.f,total==3?1:0)+TEXT(" %"):FString();
        label(TEXT("[ ")+num(i+1)+TEXT(" ]")+votes,x+340,697,24,best?tone:fog,.5f);
        if(!locked&&age>.16f&&((best&&accept)||hit(x,316,680,423)||digit(u.key)==i+1))request(Action::Road,i);
    }
    if(group)label(FString(lang(TEXT("One ticket per vote   •   No votes means extraction     /     "),TEXT("Un billet par vote   •   Sans vote, extraction     /     ")))+num(c.secondsLeft)+TEXT(" s"),800,824,25,jade,.5f);
    else if(esc||link(88,808,320,lang(TEXT("Esc   Save and exit"),TEXT("Échap   Sauvegarder"))))request(Action::Suspend);
}
void vaultHUD(float sy,float bottom,bool silent){
    const auto& v=r.vault;
    if(v.room&&v.solved)bearing(flight::vaultGate(r),jade);
    if(v.room&&!silent&&r.event<0){
        const bool search=!v.opened&&v.search>0;
        const TCHAR* hint=search?lang(TEXT("Keep still to open the chest"),TEXT("Reste ici pour ouvrir le coffre")):
            !v.cleared?lang(TEXT("Clear the chamber    /    Avoid red circles"),TEXT("Vide la salle    /    Évite les cercles rouges")):
            v.solved?lang(TEXT("Walk to the glowing gate"),TEXT("Rejoins la porte illuminée")):
            v.required>1?lang(TEXT("Hold both tiles matching the centre together"),TEXT("Occupez les deux dalles du même signe qu’au centre")):
            lang(TEXT("Stand on a tile matching the centre"),TEXT("Occupe une dalle du même signe qu’au centre"));
        tablet(504,sy-24,592,73,opacity(ink,.91f),brass);
        label(FString(lang(TEXT("CHAMBER   "),TEXT("SALLE   ")))+num(v.room)+TEXT(" / 3     •     ")+lang(TEXT("At stake   "),TEXT("En jeu   "))+num(v.stake)+(v.opened?lang(TEXT("    +    Chest found"),TEXT("    +    Coffre trouvé")):TEXT("")),800,sy-5,20,amber,.5f,551);
        label(hint,800,sy+23,23,pearl,.5f,560);
        if(search||v.cleared)gauge(528,sy+41,544,4,search?v.search/.6f:v.solved?v.gate/.55f:v.hold,1,jade);
    }
    if(v.entrance>0){
        float a=FMath::Clamp(v.entrance*2.f,0.f,1.f);
        fade(271,548,529,135,opacity(ink,0),opacity(ink,.94f*a));
        fade(800,548,529,135,opacity(ink,.94f*a),opacity(ink,0));
        title(fr(flight::Types[20+r.biome]),800,591,53,opacity(gilding,a),.5f,811);
        label(lang(TEXT("Dodge through a pillar to shield your party"),TEXT("Traverse un pilier en esquivant pour protéger le groupe")),800,648,25,opacity(pearl,a),.5f,861);
    }
    if(v.flare>0&&v.combo>0&&v.combo<=5){
        const TCHAR* moves[]={lang(TEXT("Shatter   +72"),TEXT("Fracture   +72")),lang(TEXT("Marked prey   +35%"),TEXT("Proie marquée   +35 %")),lang(TEXT("Cinder guard   +64"),TEXT("Garde de braise   +64")),lang(TEXT("Hallowed legion   +60%"),TEXT("Légion sacrée   +60 %")),lang(TEXT("Thermal shock   +85"),TEXT("Choc thermique   +85"))};
        float a=FMath::Min(1.f,v.flare*3);
        tablet(586,bottom-215,428,41,opacity(ink,.78f*a),opacity(brass,a));
        label(moves[v.combo-1],800,bottom-195,23,opacity(gilding,a),.5f,398);
    }
}
