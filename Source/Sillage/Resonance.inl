// Included inside flight, before Run. These counters are private to a hero and
// consequently travel with every seat switch, save and reconnect.
enum Attuned { Unbound, Firefly, BlackIce, Thornward, TwinSouls, LastRites, RedWake,
    Tempo, IronHide, SlowPulse, RelayStep, SecondWind, HandOff, PassiveEnd };
inline constexpr float TempoFactor=1.15f;
// Index = slot * Houses + house - 1. The armory and the host share the
// magnitude of each item's signature. The unit is specific to its effect.
inline constexpr int pieceMagnitude(int index,bool awakened){
    constexpr int normal[]={2,2,1,1,3,2,4,2,4,3,3,3,6,5,1,9,8,2};
    constexpr int boosted[]={4,4,2,2,6,4,7,4,7,6,6,6,12,8,2,15,16,4};
    static_assert(sizeof(normal)==Slots*Houses*sizeof(int)&&sizeof(boosted)==sizeof(normal));
    return index<0||index>=Slots*Houses?0:awakened?boosted[index]:normal[index];
}
struct Resonance {
    uint8_t passives[2]{}, strikes=0, fallen=0, rampart=0;
    // Occupies two former padding bytes. One cooldown per caster, at 60 Hz.
    uint8_t fusion=0,lock=0;
    float weapon=0, helm=0, ring=0;
    bool has(int id)const{return id!=0&&(passives[0]==id||passives[1]==id);}
    bool valid()const{
        if(passives[0]>=PassiveEnd||passives[1]>=PassiveEnd||(passives[1]&&(!passives[0]||passives[0]==passives[1]))||
           fusion>3||lock>96||(lock&&!fusion)||strikes>=7||fallen>=6||rampart>=4)return false;
        auto ready=[](float t){return t>=0&&t<=8;};
        return ready(weapon)&&ready(helm)&&ready(ring);
    }
};
static_assert(sizeof(Resonance)==20);
const Text& passiveInfo(int id,bool english=false);
