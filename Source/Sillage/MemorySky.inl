// A hand-drawn skyline assembled from the journey. Always clipped to the header band.
void skyline(const flight::Journey& j){
    bool fallen=j.trail[2]==2,lit=j.trail[0]==1;
    Color light=j.ending==5?hex(0xfe7166):j.ending==4?hex(0x6cffe3):
        j.trail[5]==2?hex(0xf5967a):lit?hex(0xffda88):hex(0x99e1fa);
    const Color ridge=hex(0x162338),shadow=hex(0x070e1c);
    fade(806,76,704,137,opacity(light,0),opacity(light,.25f),true);
    for(int i=0;i<48;++i){
        float a=i*UE_TWO_PI/48,b=(i+1)*UE_TWO_PI/48;
        XY sun(1192,151),va(FMath::Cos(a),FMath::Sin(a)),vb(FMath::Cos(b),FMath::Sin(b));
        tri(sun,sun+va*59,sun+vb*59,opacity(light,.68f),opacity(light,.02f),opacity(light,.02f));
        tri(sun,sun+va*36,sun+vb*36,light);
        if(j.ending==5)tri(sun,sun+va*33,sun+vb*33,shadow);
    }
    ring(1192,151,43,opacity(light,.6f),44);
    star(1192,108,6,pearl);
    FRandomStream rng(165);
    for(int i=0;i<55;++i){
        float x=rng.FRandRange(821,1498),y=rng.FRandRange(91,193);
        diamond(x,y,1.2f+.58f*FMath::Sin(u.time*2+i),opacity(light,.65f));
    }
    for(int i=0;i<16;++i){
        float x=854+40*i,y=rng.FRandRange(121,179)+(i>=7&&i<11?41:0);
        tri({x-48,214},{x,y},{x+48,214},ridge);
        tri({x-48,214},{x,y},{x-11,y+48},opacity(light,.25f));
    }
    for(int i=0;i<7;++i){
        float x=1059+23*i,y=202-(fallen?10.f:31.f)-8*FMath::Min(i,6-i);
        box(x-10,y,20,214-y,shadow);
        if(!fallen||i==0||i==5){
            if(i==3){y-=18;box(x-10,y,20,19,shadow);}
            tri({x-14,y},{x,y-27},{x+14,y},shadow);
            line({x,y-27},{x+14,y},light,1);
            if(i==3){
                line({x,y-26},{x,y-44},amber,2);
                tri({x,y-44},{x+21,y-40+3*FMath::Sin(3*u.time)},{x,y-35},ember);
            }
        }
        for(int k=0;k<4;++k)if((!fallen||i==0)&&y+11+11*(k/2)<214)box(x-5+8*(k%2),y+6+11*(k/2),2,5,light);
    }
    for(int i=0;i<10;++i){
        float x=1238+i*23,y=rng.FRandRange(186,198);
        box(x-11,y,22,214-y,shadow);
        tri({x-16,y},{x-3,y-13},{x+16,y},shadow);
        if(lit){
            box(x-6,y+6,4,6,light);box(x+2,y+4,3,4,light);
            float h=FMath::Fmod(8*u.time+13*i,70.f);
            float xx=x+6*FMath::Sin(i+h*.09f);
            diamond(xx,y-h-17,3,opacity(light,1-h/70));
        }
    }
    for(int i=0;i<42;++i){
        float x=855+i*15,y=rng.FRandRange(149,161);
        if(i>12&&i<39)continue;
        for(int k=0;k<3;++k)tri({x-11-k*2.,y+29+12*k},{x,y+12*k},{x+11+k*2.,y+29+12*k},shadow);
    }
    fade(806,76,261,138,ink,opacity(ink,0));
    fade(1235,76,275,138,opacity(ink,0),ink);
}
void roadJournal(){
    const auto& j=r.route;
    const auto& c=u.lobby;
    backdrop();skyline(j);
    top(lang(TEXT("The road so far"),TEXT("Journal de marche")),false);
    if(c.playing)label(num(c.secondsLeft)+lang(TEXT(" s left to vote"),TEXT(" s pour voter")),1504,66,25,amber,1);
    tablet(87,247,697,510,deep,brass);
    tablet(809,247,701,510,deep,brass);
    title(lang(TEXT("The realm"),TEXT("Le royaume")),124,304,39,gilding);
    title(lang(TEXT("Your hero"),TEXT("Ton héros")),846,304,39,gilding);
    auto note=[&](int row,const FString& text,Color tint){
        float y=379+row*95;
        diamond(136,y,7,tint);paragraph(text,162,y,23,580,tint);
    };
    note(0,j.trail[0]==1?lang(TEXT("The village sends a trader in chapters 3, 6 and 9."),TEXT("Le village envoie un marchand aux chapitres 3, 6 et 9.")):
         j.trail[0]==2?lang(TEXT("The treasury yielded one extra find."),TEXT("Le trésor a livré une trouvaille supplémentaire.")):
         lang(TEXT("The village calls for help."),TEXT("Le village appelle à l’aide.")),pearl);
    note(1,j.trail[2]==1?lang(TEXT("From chapter 4, the garrison grants 12 shield per chapter."),TEXT("Dès le chapitre 4, la garnison donne 12 de bouclier par chapitre.")):
         j.trail[2]==2?lang(TEXT("From chapter 4, enemies have 20% more HP."),TEXT("Dès le chapitre 4, les ennemis ont 20 % de PV en plus.")):
         lang(TEXT("A beacon burns above the pass."),TEXT("Un signal brûle au-dessus du col.")),pearl);
    note(2,j.trail[5]==1?lang(TEXT("From chapter 7, the well heals up to 12 HP per chapter."),TEXT("Dès le chapitre 7, le puits rend jusqu’à 12 PV par chapitre.")):
         j.trail[5]==2?lang(TEXT("Blood pact. Deal 16% more damage. Healing is halved."),TEXT("Pacte du sang. Dégâts +16 %. Soins divisés par deux.")):
         lang(TEXT("The well awaits its keeper."),TEXT("Le puits attend son gardien.")),pearl);
    note(3,flight::hiddenRoad(j,10)?lang(TEXT("A star key opens a third path at the last gate."),TEXT("La clé astrale ouvre une troisième voie à la dernière porte.")):
         lang(TEXT("Some paths open only when two decisions align."),TEXT("Certaines voies s’ouvrent après deux décisions liées.")),jade);
    label(j.tier?FString(TEXT("Ascension "))+num(j.tier)+TEXT("   /   ")+mantle(j.tier):mantle(0),847,376,27,amber);
    const TCHAR* rules[]={
        lang(TEXT("On hidden paths, marked foes fire volleys and explode on death."),TEXT("Sur les voies secrètes, les marqués tirent en salves et explosent à leur mort.")),
        lang(TEXT("Enemies +15% HP. Marked foes explode on death."),TEXT("Ennemis +15 % PV. Les marqués explosent à leur mort.")),
        lang(TEXT("Enemies +30% HP. Healing −35%. Marked foes fire volleys and explode."),TEXT("Ennemis +30 % PV. Soins −35 %. Les marqués tirent en salves et explosent.")),
        lang(TEXT("Enemies +45% HP. Healing −35%. Damage taken +20%. Marked foes fire volleys and explode."),TEXT("Ennemis +45 % PV. Soins −35 %. Dégâts subis +20 %. Les marqués tirent et explosent."))};
    paragraph(rules[FMath::Min(int(j.tier),3)],847,428,23,609,pearl);
    box(846,536,604,1,brass);
    label(j.trail[0]==1?FString(lang(TEXT("Trader tokens left     "),TEXT("Jetons restants     ")))+num(flight::vouchers(j))+TEXT(" / 2"):
        lang(TEXT("No trader in the convoy"),TEXT("Aucun marchand dans le convoi")),847,581,25,jade);
    const TCHAR* buffs[]={lang(TEXT("Damage +12%"),TEXT("Dégâts +12 %")),lang(TEXT("18 shield per chapter"),TEXT("18 de bouclier par chapitre")),
        lang(TEXT("Right-click cooldown −22%"),TEXT("Recharge du clic droit −22 %")),lang(TEXT("Damage taken −15%"),TEXT("Dégâts subis −15 %")),
        lang(TEXT("Damage to bosses +40%"),TEXT("Dégâts aux boss +40 %")),lang(TEXT("Dodge cooldown −32%"),TEXT("Recharge d’esquive −32 %"))};
    int row=0;
    for(int i=0;i<6;++i)if(j.sigils&(1<<i)){
        float y=642+55*row++;star(861,y,10,amber);label(buffs[i],891,y,25,pearl);
    }
    if(esc||u.key==EKeys::J||link(88,806,408,lang(TEXT("J    Back to map"),TEXT("J    Retour à la carte"))))u.journalOpen=false;
}
