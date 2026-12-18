// Every row follows the twelve stable lineage identifiers. Links affect
// weights, not eligibility. There is no permanent build selection.
int partnerArt(int hero,int art){
    static constexpr int pairs[NPilots][ClassCards]={
        {3,6,10,5,5,4,1,1,11,0,2,8},
        {2,7,4,8,2,6,5,1,0,8,1,3},
        {6,8,1,4,5,4,0,10,2,1,7,3},
        {3,7,6,4,3,6,5,1,9,8,11,1},
        {5,8,11,7,5,0,3,0,1,8,5,2},
        {3,4,0,6,1,10,3,6,5,6,11,10},
        {8,5,7,1,11,4,7,2,0,4,1,4},
        {1,2,6,7,10,4,2,3,9,8,4,2},
        {1,0,5,10,8,2,1,9,4,7,11,10}
    };
    return pairs[hero][art];
}
CardRole cardRole(int hero,int id){
    using enum CardRole;
    // A D M C S U. Access, rarity and primary function are independent.
    static constexpr char roles[NPilots][ClassCards+1]={
        "DADAADCAAUAC",
        "AACAAACDCADA",
        "ACCACAMAAAMC",
        "AAACAACACADA",
        "DACMASCSCAUA",
        "DASAASCASAAC",
        "AADCACADCAAC",
        "ACSCAACADAAS",
        "DADCAACCUAUD"
    };
    static constexpr char common[]="AAAACACAUCMAAAAAAACDMMDAUUSUMDACDACAAAAAAMDASASDUUDMAASAUADA";
    static_assert(sizeof(common)==NPerks+1);
    const char c=classArt(id)?roles[hero][id-NPerks]:id==DeepReserve?'D':id==QuickReprieve?'U':common[id];
    switch(c){
    case 'D':return Defense;case 'M':return Mobility;case 'C':return Control;
    case 'S':return Support;case 'U':return Utility;default:return Attack;
    }
}
