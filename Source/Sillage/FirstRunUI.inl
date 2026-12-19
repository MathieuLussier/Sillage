// Quick read from the hero picker. Mechanical values stay in the live power sheet.
const TCHAR* heroRhythm(int hero)const{
    const TCHAR* styles[]={
        lang(TEXT("Deflect shots with your blade"),TEXT("Déviez les tirs avec votre lame")),
        lang(TEXT("Gather a pack for one heavy blow"),TEXT("Regroupez les ennemis avant de frapper")),
        lang(TEXT("Line up targets at range"),TEXT("Alignez vos cibles à distance")),
        lang(TEXT("Cross the pack and escape"),TEXT("Traversez la horde puis décrochez")),
        lang(TEXT("Hold your ground and heal allies"),TEXT("Tenez votre position et soignez le groupe")),
        lang(TEXT("Trade health for attack speed"),TEXT("Moins de vie, plus de vitesse d’attaque")),
        lang(TEXT("Chill the pack before shattering it"),TEXT("Glacez la horde avant de la briser")),
        lang(TEXT("Mark your targets before striking"),TEXT("Marquez vos cibles avant de frapper")),
        lang(TEXT("Lead your servants into the fray"),TEXT("Guidez vos serviteurs au contact"))
    };
    static_assert(UE_ARRAY_COUNT(styles)==flight::NPilots);
    return styles[hero];
}
void heroPrimer(int hero){
    // Difficulty describes the number of decisions to learn, never a power rating.
    constexpr int effort[]={1,2,1,3,1,2,2,3,3};
    const TCHAR* attacks[]={
        lang(TEXT("Sweeping sword"),TEXT("Lame en arc")),lang(TEXT("Crushing axe"),TEXT("Hache lourde")),
        lang(TEXT("Piercing arrows"),TEXT("Flèches perforantes")),lang(TEXT("Homing orbs"),TEXT("Orbes guidés")),
        lang(TEXT("Blazing hammer"),TEXT("Marteau enflammé")),lang(TEXT("Twin axes"),TEXT("Haches jumelles")),
        lang(TEXT("Ice shards"),TEXT("Éclats de glace")),lang(TEXT("Marking scythe"),TEXT("Faux de marquage")),
        lang(TEXT("Homing bolts"),TEXT("Traits guidés"))
    };
    static_assert(UE_ARRAY_COUNT(effort)==flight::NPilots&&UE_ARRAY_COUNT(attacks)==flight::NPilots);
    const int tier=effort[hero];
    const float x=764;
    tablet(x,494,744,202,opacity(ink,.94f),brass);
    fade(x+6,499,730,49,opacity(jade,.11f),opacity(jade,0));
    label(heroRhythm(hero),x+24,523,25,pearl,0,476);
    const auto* ease=tier==1?lang(TEXT("Easy to learn"),TEXT("Accessible")):tier==2?
        lang(TEXT("Intermediate"),TEXT("Intermédiaire")):lang(TEXT("Advanced"),TEXT("Avancé"));
    label(ease,x+638,523,19,amber,1,127);
    for(int j=0;j<3;++j)diamond(x+660+j*19,523,6,j<tier?amber:steel);
    const FString keys[]={lang(TEXT("Automatic"),TEXT("Automatique")),bind(Power),shiftKey()};
    const FString names[]={attacks[hero],fr(flight::Powers[hero].name),fr(flight::Skills[hero].name)};
    for(int j=0;j<3;++j){
        const float cx=x+124+248*j;
        if(j)box(cx-124,559,1,101,steel);
        label(keys[j],cx,585,22,jade,.5f,212);
        label(names[j],cx,629,24,pearl,.5f,212);
        diamond(cx,660,4,j==0?fog:j==1?amber:jade);
    }
}
