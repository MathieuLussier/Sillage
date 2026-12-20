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
const TCHAR* heroAttack(int hero) const{
    const TCHAR* attacks[]={
        lang(TEXT("Sweeping sword"),TEXT("Lame en arc")),lang(TEXT("Crushing axe"),TEXT("Hache lourde")),
        lang(TEXT("Piercing arrows"),TEXT("Flèches perforantes")),lang(TEXT("Homing orbs"),TEXT("Orbes guidés")),
        lang(TEXT("Blazing hammer"),TEXT("Marteau enflammé")),lang(TEXT("Twin axes"),TEXT("Haches jumelles")),
        lang(TEXT("Ice shards"),TEXT("Éclats de glace")),lang(TEXT("Marking scythe"),TEXT("Faux de marquage")),
        lang(TEXT("Homing bolts"),TEXT("Traits guidés"))
    };
    static_assert(UE_ARRAY_COUNT(attacks)==flight::NPilots);
    return attacks[hero];
}
