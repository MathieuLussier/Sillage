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
// Links are symmetric. A card can bridge several plays. Never use these
// to gate a draw, spend a resource or select a permanent specialization.
bool linkedArts(int hero,int a,int b){
    if(a==b)return false;
    if(partnerArt(hero,a)==b||partnerArt(hero,b)==a)return true;
    // Resource and positioning alternatives. These edges only influence
    // discovery, never the combat triggers or a mandatory pick.
    static constexpr uint8_t bridges[NPilots][2][2]={
        {{1,0},{1,3}},{{0,1},{0,6}},{{2,4},{2,11}},
        {{2,7},{2,1}},{{7,8},{7,10}},{{1,6},{1,7}},
        {{0,2},{3,2}},{{4,1},{4,6}},{{0,10},{1,3}}
    };
    for(auto& edge:bridges[hero])if((a==edge[0]&&b==edge[1])||(a==edge[1]&&b==edge[0]))return true;
    // Extra edges: setup and payoff, alternate trigger, positioning.
    static constexpr uint8_t more[NPilots][6][2]={
        {{0,5},{1,7},{2,4},{2,8},{9,10},{4,6}},
        {{0,5},{2,7},{4,6},{3,11},{8,11},{1,8}},
        {{4,11},{3,5},{0,4},{8,9},{1,2},{6,10}},
        {{0,8},{1,9},{2,3},{4,5},{6,10},{8,9}},
        {{0,7},{2,4},{2,10},{3,6},{4,11},{5,11}},
        {{0,1},{3,7},{6,9},{2,8},{7,10},{4,10}},
        {{0,9},{1,10},{2,11},{3,7},{4,6},{6,7}},
        {{0,11},{1,11},{2,8},{6,7},{3,6},{4,11}},
        {{0,2},{1,5},{4,5},{5,10},{3,6},{5,11}}
    };
    for(auto& edge:more[hero])if((a==edge[0]&&b==edge[1])||(a==edge[1]&&b==edge[0]))return true;
    return false;
}
int linkedOwned(const Run& r,int a){
    const int main=partnerArt(r.pilot,a);
    if(r.art(main))return main;
    for(int b=0;b<ClassCards;++b)if(r.art(b)&&linkedArts(r.pilot,a,b))return b;
    return -1;
}
// Trigger of the decision, independent of rarity, index and combat role.
// W weapon, D dodge, P power, S shift, G guard, H heal, M move, K kill.
int artAction(int hero,int a){
    static constexpr char first[NPilots][5]={"GDPG","WPDS","WPDK","PPDW","HDSM","WWSD","PSSD","WKSD","MSPS"};
    return a<4?first[hero][a]:"WWDDPPSS"[a-4];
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
