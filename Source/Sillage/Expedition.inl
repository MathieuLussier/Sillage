// A seeded route can be rebuilt from the host's run without consuming combat RNG.
static uint32_t scramble(uint32_t x){
    x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;return x^(x>>16);
}
int design(uint16_t item){return item&15;}
// Bits 0..3 are the house/design, 4..5 retain the four ordinary grades.
// Bit 15 denotes a legendary drop. Reject non-canonical encodings on input.
int grade(uint16_t item){return item&0x8000?4:(item>>4)&3;}
int roll(uint16_t item){return (item&0x7fff)>>6;}
static uint16_t packGear(int house,int n){
    const int quality=(n-3)/4;
    return uint16_t(house|(quality==4?0x8000:quality<<4)|(n<<6));
}
static int findQuality(uint32_t entropy,int tier,int source){
    // Upper tails in basis points. Each Curse independently improves each
    // tail, without guaranteeing either a weapon or a specific set.
    static constexpr int tails[4][4]={
        {5000,2000, 500, 50}, {6700,3500,1000,200},
        {8100,5100,1900,300}, {9200,7000,3100,600}
    };
    static constexpr int slope[]={60,110,80,25};
    const int ticket=int(entropy%10000);
    for(int i=3;i>=0;--i)
        if(ticket<tails[source][i]+slope[i]*lower(12,higher(tier,0)))return i+1;
    return 0;
}
#include "Fates.inl"
uint16_t treasure(uint32_t seed,int number,int seat,int tier,int challenge){
    const auto x=scramble(seed+uint32_t(number)*0x9e3779b9u+uint32_t(seat)*997u);
    const int rank=findQuality(scramble(x^0x97e11b1bu),tier,lower(3,higher(0,challenge)));
    return packGear(1+int(x%8),3+rank*4+int(x>>30));
}
#include "Arsenal.inl"
#include "Foundry.inl"
bool valid(Loadout gear){
    for(int i=0;i<Slots;++i)if(gear.pieces[i]&&!validPiece(gear.pieces[i],i))return false;
    auto ok=[](uint16_t item,int min){
        return !item||(design(item)>=min&&design(item)<min+4&&roll(item)>=3&&roll(item)<=22&&item==packGear(design(item),roll(item)));
    };
    return ok(gear.blade,1)&&ok(gear.cloak,5);
}
Loadout Collection::worn()const{
    Loadout result;
    for(int i=0;i<Slots;++i)if(rack.worn[i]&&rack.worn[i]<=designsFor(i))
        result.pieces[i]=rack.piece(gearIndex(i,rack.worn[i]));
    // Blade and cloak remain readable on legacy runs. New runs use the rack alone.
    return result;
}
void Collection::equip(int i){
    if(i<0||i>=8||!items[i])return;
    int& slot=i<4?blade:cloak;
    slot=slot==i?-1:i;
}
bool Collection::collect(uint16_t item){
    int i=design(item)-1;
    if(i<0||i>=8||roll(item)<=roll(items[i]))return false;
    items[i]=item;latest=i;
    return true;
}
int destination(const Run& r,int slot){
    return int((scramble(r.seed+uint32_t(r.wave)*117u)%5+slot*2)%5);
}
int encounter(const Run& r,int slot){
    if(slot==2&&roadCount(r)==3)return 5;
    if(r.wave%5==0)return 4;
    // Different route types, including a choice of incursions and safe havens.
    int a=int(scramble(r.seed^uint32_t(r.wave*337u))%4);
    // Guaranteed entrances, always with a non-dungeon alternative. Keep the first chapter introductory.
    if(r.wave==2||r.wave==7)return slot==(r.wave==7)?3:a%3;
    if(r.wave==1)return (a+slot)%3;
    return (a+slot*(1+int(scramble(r.seed+r.wave)%3)))%4;
}
void embark(Run& r,int tier){
    r.route={};r.route.active=1;r.route.choosing=1;
    r.route.flags=1;r.route.tier=uint8_t(lower(3,higher(0,tier)));
    r.regions=0;
}
void takeRoad(Run& r,int slot){
    if(!r.route.choosing||slot<0||slot>=roadCount(r)||r.wave<1||r.wave>10)return;
    auto& v=r.vault;
    if(v.room){
        if(!v.cleared||!v.solved)return;
        r.route.choosing=0;
        if(slot==0||v.room==3)bankVault(r);
        else{
            int earned=v.earned,stake=v.stake,room=v.room;
            v={};v.room=room+1;v.stake=stake;v.earned=earned;
            r.waveTime=r.spawn=r.special=0;r.stage=0;
            arrive(r,0);
        }
        return;
    }
    auto& route=r.route;
    route.trail[r.wave-1]=slot+1;
    route.event=encounter(r,slot);
    route.choosing=0;
    r.biome=destination(r,slot);r.regions|=1u<<r.biome;r.attune=0;
    if(route.event==0)heal(r,22);
    if(route.event==1)earn(r,12);
    if(route.event==2)protect(r,32);
    if(route.event==3){
        int earned=v.earned;v={};v.earned=earned;v.room=1;arrive(r,0);
    }
}
static bool routeValid(const Run& r){
    // Bloodlust is the only duration that can be extended. Check the
    // untrusted rank before indexing the table on a restored snapshot.
    const bool extended=r.pilot==5&&r.artRank(10)>0&&r.artRank(10)<=MaxRank;
    const float duration=4.f+(extended?r.art(10):0);
    if(!(r.skill.cooldown>=0&&r.skill.cooldown<=15&&r.skill.active>=0&&r.skill.active<=duration))return false;
    for(auto& pet:r.skill.minions)if(!(pet.life>=0&&pet.life<=(r.act.active?18:16)&&pet.wait>=0&&pet.wait<=1&&len2(pet.p)<=(r.act.active?57600:441)&&len2(pet.dir)<=4))return false;
    if(!vaultValid(r))return false;
    const Journey& j=r.route;
    if(!valid(r.gear)||!r.imprint.sound(r.gear)||!(r.modLock>=0&&r.modLock<=2)||r.drops<0||r.drops>100000||j.active>1||!fatesValid(r)||
       j.completed<0||j.completed>10||j.choosing<0||j.choosing>1||j.ending<0||j.ending>5||
       j.event<0||j.event>5||(j.active?r.wave>10:j.ending||j.choosing||j.completed))return false;
    for(auto x:j.trail)if(x<0||x>3)return false;
    const Encounter& e=r.ritual;
    return e.phase>=0&&e.phase<=2&&e.need>=0&&e.need<=2&&e.occupied>=0&&e.occupied<4&&
        len2(e.a)<=441&&len2(e.b)<=441&&e.clock>=0&&e.clock<=11&&e.progress>=0&&e.progress<=2&&e.stun>=0&&e.stun<=6;
}
