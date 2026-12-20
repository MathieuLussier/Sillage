// The same record supplies action diversity, primary role and soft links.
// These edges never affect eligibility, acquisition count or rarity.
struct ArtLink {char action,role;uint8_t main;uint16_t links;};
#include "ArtLinks.inl"
int partnerArt(int hero,int art){return ArtLinks[hero][art].main;}
bool linkedArts(int hero,int a,int b){
    return a!=b&&((ArtLinks[hero][a].links&(1<<b))||(ArtLinks[hero][b].links&(1<<a)));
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
    return ArtLinks[hero][a].action;
}
CardRole cardRole(int hero,int id){
    using enum CardRole;
    static constexpr char common[]="AAAACACAUCMAAAAAAACDMMDAUUSUMDACDACAAAAAAMDASASDUUDMAASAUADA";
    static_assert(sizeof(common)==NPerks+1);
    const char c=classArt(id)?ArtLinks[hero][id-NPerks].role:id==DeepReserve?'D':id==QuickReprieve?'U':common[id];
    switch(c){
    case 'D':return Defense;case 'M':return Mobility;case 'C':return Control;
    case 'S':return Support;case 'U':return Utility;default:return Attack;
    }
}
