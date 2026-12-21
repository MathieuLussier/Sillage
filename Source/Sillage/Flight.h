#pragma once
#include <algorithm>
#include <cstdint>
#include <cmath>
#include <span>
#include <initializer_list>

// C++20, no engine dependencies. Metres and seconds. Do not hold array references across steps.
namespace flight {
constexpr int NPilots=9, NTypes=25, NPerks=60, NMeta=20, NGoals=25, NEvents=15;
constexpr int SilenceEvent=10;
constexpr float EventDuration=12.f;
constexpr int MaxEnemies=180, MaxShots=640, MaxZones=80, MaxFx=192;
constexpr float Arena=20.f, Dt=1.f/60.f;
struct V { float x=0,y=0; };
#include "Act.h"
struct Text { const char* name; const char* desc; }; // UTF8
extern const Text Pilots[NPilots], Perks[NPerks], Meta[NMeta], Goals[NGoals], Events[NEvents];
extern const char* const Regions[5], *const Types[NTypes], *const Elites[8], *const Unlock[NPilots];

struct PowerDef { const char* name; const char* description; float cooldown; int ticks; float radius; };
extern const PowerDef Powers[NPilots];
struct PowerState {
    V focus{};
    float cooldown=0, yaw=0;
    uint16_t ticks=0, hits=0; // remaining simulation steps, distinct victims of this cast
};
static_assert(sizeof(PowerState)==20);

// Packed heirlooms carry the design (1..8), grade (0..3) and a bounded roll.
constexpr int Slots=6, Houses=3, Reliquary=Slots*Houses, PieceCount=36;
// Indices 0..18 remain the same in older records. House 4 started with the amulet.
constexpr int gearIndex(int slot,int house){return house<4?slot*3+house-1:house==4?(slot==5?18:19+slot):24+(house-5)*6+slot;}
constexpr int gearSlotOf(int id){return id<18?id/3:id==18?5:id<24?id-19:id%6;}
constexpr int gearHouseOf(int id){return id<18?1+id%3:id<24?4:1+id/6;}
constexpr int family(int house){return house<4?house:house==4?3:house-4;}
constexpr int designsFor(int){return 6;}
struct Loadout { uint16_t blade=0, cloak=0, pieces[Slots]{}; };
int grade(uint16_t item);
int roll(uint16_t item);
// Version 1. High byte is the condition / effect pair + 1. Low byte is its roll.
struct Inscription { uint16_t lines[6]{}; };
struct Imprint {
    Inscription slots[Slots]{};
    uint32_t schema=0;
    bool sound(const Loadout& gear)const;
};
struct RelicCopy {
    uint32_t serial=0;
    Inscription traits;
    uint8_t flags=0,seal=0,chosen=0,pad=0;
};
struct Wardrobe {
    uint32_t schema=0,next=1,revision=0;
    RelicCopy items[166]{};
    uint32_t outfits[NPilots][3][Slots]{};
    uint8_t active[NPilots]{},padding[3]{};
};
int modLimit(int quality);
int modTier(int value);
int modMin(int tier);
int modMax(int tier);
bool allowsMod(int slot,int code);
Inscription rollMods(int slot,int quality,uint32_t seed);
struct Arsenal {
    uint16_t vault[Slots*Houses]{};
    uint8_t worn[Slots]{};
    uint8_t buildings=0, last=0;
    struct Copy {uint16_t piece=0; uint8_t index=0;};
    Copy reserve[24]{};
    // v21 wrote a little-endian page count (1..3). Its high word was zero.
    uint16_t pages=1, reliquary=0;
    Copy overflow[136]{};
    uint16_t additions[17]{},sold=0;
    uint32_t rotation=0;
    Wardrobe wardrobe;
    void prepare();
    int locate(uint32_t serial)const;
    int equipped(int hero,int slot)const;
    bool protectedCopy(int cell)const;
    bool assign(int hero,int cell,int slot);
    Loadout kit(int hero)const;
    Imprint imprint(int hero)const;
    void identify(int cell,uint32_t seed);
    int craftPrice(int cell,int action,int target=-1)const;
    bool craft(int cell,int action,int target,int& coins,uint32_t revision);
    bool consistent()const;
    bool canInscribe(int cell,int code)const;
    void reclaim();
    uint16_t& piece(int id){return id>Reliquary?additions[id-19]:id==Reliquary?reliquary:vault[id];}
    uint16_t piece(int id)const{return id>Reliquary?additions[id-19]:id==Reliquary?reliquary:vault[id];}
    int capacity()const{return pages*16;}
    int pagePrice()const{return pages>=10?0:40*pages;}
    Copy& cellAt(int i){return i<24?reserve[i]:overflow[i-24];}
    Copy cellAt(int i)const{return i<24?reserve[i]:overflow[i-24];}
    int emptyCell()const;
    Copy at(int i)const;
    bool arrange();
    bool move(int from,int to);
    int deposit(int index,uint16_t item,uint32_t seed=0);
    static Copy stock(uint32_t hour,int pos);
    static int cost(Copy item){return 14+8*grade(item.piece)+roll(item.piece)*2;}
    bool shop(uint32_t hour,int pos,int& coins);
    bool work(int i,bool salvageItem,int& coins);
    int store(int index,uint16_t piece);
    bool manage(int cell,int operation,int& coins);
    int salvage(int index)const;
    int price(int index)const;
    bool usable(int index)const;
    bool receive(int index,uint16_t piece);
    bool change(int index,int action,int& coins);
    bool sound()const;
};
enum SmithAction { Wear, Temper, Salvage, Trade };
int setCount(const Loadout& g,int house);
bool legendary(const Loadout& g,int slot);
uint16_t spoils(uint32_t seed,int number,int seat,int& index,int tier=0,int challenge=0);
uint16_t actPiece(uint32_t seed,int number,int seat,int& index,int tier,int source,bool legacy=false,bool vintage=false);
int merchantFee(int slot);
void unlock(Arsenal& a,int bosses,int wave);
struct Collection {
    uint16_t items[8]{};
    int blade=-1,cloak=-1,latest=-1;
    uint32_t endings=0;
    Arsenal rack;
    Loadout worn()const;
    bool collect(uint16_t item);
    void equip(int index);
};
int design(uint16_t item);
bool valid(Loadout items);
uint16_t treasure(uint32_t seed,int number,int seat,int tier=0,int challenge=0);
struct Journey {
    // Save v9 stored active as a little-endian 0/1. Its upper bytes were always zero.
    uint8_t active=0,tier=0,sigils=0,flags=0;
    int completed=0,choosing=0,ending=0;
    int trail[10]{};
    int event=0;
};
static_assert(sizeof(Journey)==60);
struct Encounter {
    int uid=0,phase=0;
    float clock=0,progress=0,stun=0;
    V a{},b{};
    int need=0,occupied=0;
};
struct Score { float damage=0,heals=0,best=0; int kills=0,bosses=0,rescues=0; };
struct Rescue { float time=0,progress=0; int helper=-1; };
struct Profile {
    int coins=0, runs=0, kills=0, bosses=0, casts=0, bestKills=0, bestWave=0, bestSeconds=0;
    uint32_t pilots=481, goals=0, regions=0, seenEnemies=0, secrets=0; // bit masks
    uint64_t found=0; // powers
    int meta[NMeta]={}; // each 0/1
    int mastery[NPilots]={}, talents[NPilots]={}, slain[NTypes]={};
};
struct Input { V move{}, aim{}; bool manual=false, dash=false, cast=false; V target{}; bool hasTarget=false,revive=false,skill=false; };
struct Enemy {
    V p{}, dir{1,0}, vel{};
    float r=0.5f, hp=0, maxHp=0, flash=0, chill=0, burn=0, warn=0, clock=0, age=0, rush=0, mark=0;
    // The upper half of the former v22 type is zero for all 25 base types.
    // Valid types (0..24) and phases (0..1) never set these high
    // bits in old saves. Keep all original offsets, including ward.
    int type:10=0;
    unsigned nextReaction:6=0, breed:8=0, ward:8=0;
    int elite=-1;
    // Existing v21 phases are 0/1. The high byte stays with this enemy
    // when the host compacts the array. Opening strikes are personal.
    int16_t phase:2=0;
    uint16_t lastReaction:6=0;
    uint16_t opened:4=0, secondary:1=0, arcRole:2=0, spare:1=0;
    // Low four bits are the original per-seat hit flags. The upper
    // bits bound overlapping reactions on this enemy across all seats.
    uint16_t powerHit:4=0,reactionTime:8=0,reactionType:4=0;
    int uid=0, action=0; // elite -1 or 0..7
};
// The low three bits retain the original projectile appearance. Generated
// shots, the return trip and a once-per-shot split survive saves and seat changes.
enum ShotFlag : int {
    ShotForm=7, Seeking=1, MineShot=3, BladeShot=4, Secondary=8, CoreShot=16,
    Returning=32, SpentFork=64, Tempered=128, ColdShot=256, HotShot=512
};
inline bool lichRage(const Enemy& king){return king.type==20&&king.hp>0&&king.hp<=.25f*king.maxHp;}
struct Shot {
    V p{}, vel{};
    float r=0, dmg=0, life=0;
    bool hostile=false, crit=false;
    uint16_t owner:2=0, track:14=0; // Two former padding bytes, used only in coop.
    int source=0, pierce=0, last=-1, style=0;
};
enum ZoneKind { Blast, Beam, Shrine, Mine, Drain, Sanctuary, Vortex }; // beam capsule a->b, others circle at a
inline bool weaponShot(const Shot& s){
    return !s.hostile&&s.source<0&&!(s.style&Secondary)&&(s.style&ShotForm)!=MineShot;
}
struct Zone {
    V a{}, b{};
    float r=0, time=0, total=0;
    int kind=0;
    // Traps and wardens reuse monster IDs. Keep the caster flag until impact
    // in the same 32-bit word as the signed source. A legacy -1 sets both
    // fields, so hurt also requires a nonnegative source.
    int source:16=0;
    unsigned byMonster:1=0, arcRole:2=0, firstGesture:3=0, signer:10=0;
}; // Blast, Beam, Mine damage at t=0, Drain hurts constantly; Shrine bonus objective; Sanctuary heals, Vortex pulls
static_assert(sizeof(Zone)==36);
enum Effect { Fire, Impact, Kill, Critical, Hurt, Dash, PowerCast, Spark, Heal, Level, Major, Alarm, Storm, Secret, Chain, Pulse, PowerWave, BoneBurst, PetStrike, PetEnd, EmberPulse, Detonate, FrostBreak, SteamBurst, StarPrison, SoulFire, ShardGain, Supplement };
// Death occupies the same payload as earlier effects. 22 bits for the
// serial and two for the element, exact in binary32. Never alias a long
// run's actor by wrapping. Missing identity safely falls back to the impulse.
inline float deathMark(int uid,int element){
    return float((uid>0&&uid<=4194303?uid*4:0)+element);
}
// Preserve the 32-byte event and every offset in the saved Run. Old saves only
// have the low byte set and no live FX are replayed on restoration.
// Impact/Critical/Supplement use b=(attacking seat, enemy UID), c=impulse.
// Hurt uses b=(actual HP lost, absorbed), c=direction toward the aggressor.
// Fire uses attack for WeaponBeat. Major uses attack for the fen skin (0 base, 1 or 2 variant).
// The second orb reuses attack on its damage number, including two hits
// received in one render frame. No extra event, sound or stored timer.
inline constexpr unsigned OrbPairContact=1;
// A Supplement is HUD-only. It never starts an extra sound or recoil.
enum HitFamily { PhysicalHit, FlameHit, FrostHit, MinionHit, WoundHit, ArcHit,
                 BlastHit, PowerHit, FusionHit, ShieldGain, ShieldEcho };
struct Fx {
    int kind:8=0;
    unsigned owner:3=4,recipient:3=4,family:4=0,attack:3=0,foe:5=0,broken:1=0,guarded:1=0,chapterMark:4=0;
    V p{}, b{}, c{};
    float value=0;
    constexpr Fx()=default;
    constexpr Fx(int k,V pos={},V to={},V impulse={},float amount=0)
        :kind(k),p(pos),b(to),c(impulse),value(amount){}
};
static_assert(sizeof(Fx)==32);
inline bool impactNumber(const Fx& f){
    return f.kind==Impact||f.kind==Critical||(f.kind==Supplement&&f.family!=ShieldGain);
}
inline bool validNumber(const Fx& f){
    if(f.owner>4||f.recipient>4||f.family>ShieldEcho||f.attack>6||f.foe>NTypes)return false;
    if(f.chapterMark&&(f.kind!=Hurt||f.chapterMark>12||
        (f.foe!=5&&f.foe!=12&&f.foe!=17&&f.foe!=19&&f.foe!=21)))return false;
    if(impactNumber(f)){
        return f.family<ShieldGain&&f.owner<4&&f.b.x==float(f.owner)&&f.value>=0&&
               f.b.y>=0&&f.b.y<=16777216.f&&f.b.y==float(int(f.b.y));
    }
    if(f.kind==Supplement)return f.family==ShieldGain&&f.recipient<4&&f.value>0;
    if(f.kind==Hurt)return f.recipient<4&&f.b.x>=0&&f.b.y>=0&&f.b.x+f.b.y<=f.value+.01f;
    if(f.kind==Heal)return f.recipient<4&&f.value>=0;
    return true;
}
enum Gift { Normal, Evolution, Legendary, Calling, Caravan, Attunement };
enum Relic { None, Fang, Comet, Hourglass, Emberbrand, Stormbow, Aegis, Frostmail, Wings, Briars, Chalice, Mend };
struct Companion { V p{},dir{1,0};float life=0,wait=0; };
struct Technique { float cooldown=0,active=0; uint32_t uses=0; Companion minions[5]; };
struct Skill { const char* name; const char* details; float cooldown,duration; };
extern const Skill Skills[NPilots];
// Fixed-size authoritative objectives. A crypt is one campaign chapter with up to three rooms.
struct Vault {
    int room=0,stake=0,opened=0,cleared=0,solved=0,occupied=0,required=1;
    float hold=0,gate=0,search=0,trap=0,quiet=0;
    int broken=0,awakened=0,earned=0,combo=0;
    float entrance=0,fury=0,flare=0;
    V flashAt{};
};
#define SILLAGE_RANKS 1
inline constexpr int PickSeconds=45, RoadSeconds=20, MaxRank=3;
struct Challenge { int life,damage,density,loot; };
inline constexpr Challenge Trials[]={{100,100,100,0},{130,125,120,20},{170,155,145,45},{220,190,175,80}};
struct RunRules {
    int challenge=0,spent=0,carry=0;
    float bank=0;
    uint8_t recent[6]{}; // id + 1, declined cards in the last two hands, per hero
    uint8_t reserved[2]{};
};
static_assert(sizeof(RunRules)==24);
int rankValue(int perk,int rank);
#define SILLAGE_PATHS 1
constexpr int ClassCards=12, ArtEnd=NPerks+ClassCards, DeepReserve=ArtEnd, QuickReprieve=ArtEnd+1, CardCount=ArtEnd+2, TrophyCount=8;
constexpr bool classArt(int id){return id>=NPerks&&id<ArtEnd;}
constexpr int cardCap(int id){return id>=ArtEnd?1:MaxRank;}
extern const Text CommonTools[2];
enum class CardRole { Attack, Defense, Mobility, Control, Support, Utility };
CardRole cardRole(int hero,int id);
int partnerArt(int hero,int art);
bool linkedArts(int hero,int first,int second);
int linkedOwned(const struct Run& hero,int art);
int artAction(int hero,int art);
inline bool rareCard(int id){return (id>=55&&id<NPerks)||(id>=NPerks+2&&id<NPerks+4)||(id>=NPerks+10&&id<ArtEnd)||id==QuickReprieve;}
struct ArtDef {Text card;int amount[MaxRank];};
extern const ArtDef Arts[NPilots][ClassCards];
struct TracePoint {V p{};float life=0;};
struct Lineage {
    uint8_t ranks[4]{},rare[6]{},known=0,cursor=0;
    int target=0;
    float guard=0,tempo=0;
    TracePoint nodes[4]{};
    float ember=0;
    int streak=0;
};
static_assert(sizeof(Lineage)==80);
#include "Resonance.inl"
// Per-expedition discoveries. Host visits are merged before each snapshot.
// 8 m squares cover [-208,112) x [-224,224); the old road also fits.
struct Survey {
    uint32_t bits[70]{};
    static int cell(V p){
        if(!(p.x>=-208&&p.x<112&&p.y>=-224&&p.y<224))return -1;
        return int((p.x+208.0)/8)*56+int((p.y+224.0)/8);
    }
    bool knows(V p)const{
        int k=cell(p);return k>=0&&(bits[k/32]&(1u<<(k%32)));
    }
    void reveal(V p){
        for(int x=-2;x<=2;++x)for(int y=-2;y<=2;++y)if(x*x+y*y<=5){
            const int k=cell({p.x+8*x,p.y+8*y});
            if(k>=0)bits[k/32]|=1u<<(k%32);
        }
    }
    // Regular life, boss life, damage, reinforcement rate, patrol size.
    uint16_t factor[5]={100,100,100,100,100};
    uint8_t enabled=0,actor=0;
    uint32_t revision=0;
    float scale(int key)const{return factor[key]*.01f;}
    bool sound()const{
        for(auto f:factor)if(f<50||f>250||f%10)return false;
        return enabled<=1&&actor<=3;
    }
};
// School code 3 was reserved. It now denotes an Origins branch with a
// learned hero seal. Existing masks, saved presets and Training stay intact.
constexpr int schoolCode(int mask,int branch){return (mask>>(21+branch*2))&3;}
constexpr bool sealedBranch(int mask,int branch){return schoolCode(mask,branch)==3;}
constexpr int school(int mask,int branch){return sealedBranch(mask,branch)?0:schoolCode(mask,branch);}
constexpr int schoolBits(int lane,int book){return book<<(21+2*lane);}
constexpr int branchBits(int lane){return 0x49249<<lane;}
constexpr int catalyst(int lane,int book){return lane*2+book-1;}
namespace SchoolRule {
enum Id : uint8_t {
    Plating, Ash, Hunt, Tide, Toll, Scales, Mercy, Grasp, Snowdrift, FleetFoot,
    Backdraft, Hunger, Stoke, Recoil, Scourge, Reveille, ShieldPulse,
    Pursuit, LastStand, Static, Pendulum, Count
};
constexpr bool area(int id){
    switch(id){
    case Ash:case Hunt:case Tide:case Scales:case Grasp:case Snowdrift:case Stoke:
    case Recoil:case Scourge:case Reveille:case ShieldPulse:case Pursuit:case Static:return true;
    default:return false;
    }
}
}

constexpr int lessonSize(int event,int depth){
    return ((depth>=2&&depth!=4)?5:depth==0?2:3)-(event==0?1:0)+(event>=4?1:0);
}
constexpr float lessonMagnitude(int id,int event,int depth){
    using namespace SchoolRule;
    const float scale=id==Toll||id==Backdraft?.25f:id==FleetFoot?.12f:
        id==Hunger?.2f:id==Reveille?.1f:id==Pendulum?.15f:1.f;
    return float(lessonSize(event,depth))*scale;
}
int lesson(int hero,int event,int depth);
const Text& lessonText(int index,bool english);
// Personal ground currency is independent of encounter zones and XP.
// On a team the host stores it in heroes[seat], never in the active avatar.
inline constexpr float ShardReach=3.2f;
struct ShardPouch {
    struct Pile { V p; int amount=0; };
    static constexpr int Capacity=128;
    int size=0,collected=0;
    Pile piles[Capacity]{};
    void drop(V p,int amount);
    bool sound()const;
};
// Act::taken is the irreversible first pickup receipt. A discarded piece
// retains its source site and the owner's original roll, even across saves.
struct PersonalLoot {
    static constexpr int Sites=((1<<SiteCount)-1)&~((1<<4)|1);
    static constexpr uint32_t RevisionMask=0x03ffffffu; // high bit distinguishes explicit retries
    V ground[SiteCount-1]{};
    int dropped=0;
    uint32_t revision=0;
    int held(const Act& a)const{return a.taken&~dropped;}
    uint32_t order(int site,bool retrieve)const{
        return (revision<<5)|uint32_t(site)|(retrieve?16u:0u);
    }
};
inline constexpr float LootReach=2.5f;
struct Training {
    uint32_t forge=0;
    uint32_t talents:27=0,rank:5=0;
    int forgeCount()const;
    int learned()const;
};
#include "Campaign.h"
struct Run {
    uint32_t seed=1, rng=1;
    int pilot=0, biome=0, wave=1, event=-1; // wave starts at 1; event -1 if none
    int seconds=0, tick=0, kills=0, bosses=0, casts=0, coins=0, level=1, lastHit=-1; // lastHit 0..24 or -1 environment
    float waveTime=0, rest=0, eventTime=0, hp=100, maxHp=100, shield=0, xp=0, need=10;
    V p{}, dir{1,0};
    PowerState power{};
    float dashCD=0, dashMax=1, dashTime=0, invuln=0, flash=0;
    bool reward=false, dead=false, premium=false;
    int choice[3]={}, perks[NPerks]={}; // perk stacks
    int nEnemies=0, nShots=0, nZones=0;
    Enemy enemies[MaxEnemies]; Shot shots[MaxShots]; Zone zones[MaxZones];
    int nFx=0; Fx fx[MaxFx]; // valid for one step
    // Internal timers and stats
    V velocity{}, dashDir{};
    int serial=0;
    uint16_t stage=0, waiting=0; // unspawned enemies share the old 32-bit event index
    int pending=0, queued=0, streak=0, maxStreak=0, eliteKills=0, shrines=0, bestPower=0, parries=0;
    float spawn=0, fire=0, slow=0, frenzy=0, special=0, pulse=0, ward=0, delay=0, grace=0, heat=0, incoming=0, dealt=0;
    uint32_t secrets=0, seen=0, regions=1;
    int meta[NMeta]={};
    // Additional state follows the entire v4 prefix.
    int talents=0, path=0, weapon=0, armour=0, gift=Normal;
    int slain[NTypes]={}, criticals=0;
    float healing=0, powerDamage=0, blocked=0, bestHit=0, attune=0;
    Technique skill;
    Loadout gear;
    Journey route;
    Encounter ritual;
    int drops=0;
    int spec=0;
    Vault vault;
    int charm=0;
    float blessed=0;
    RunRules rules;
    Lineage line;
    Act act;
    Resonance resonance;
    // Appended so an alpha.6 run can be imported as a byte-exact prefix.
    struct Wound { int uid=0; uint16_t time=0, stacks=0; };
    struct Signature {
        uint8_t ranks[8]{};
        int strikes=0;
        float lock=0, surge=0, echo=0;
        V anchor{},origin{};
        Wound wounds[16]{};
    } signature;
    Survey survey;
    ShardPouch shards;
    Imprint imprint;
    float modLock=0;
    PersonalLoot loot;
    Campaign campaign;
    uint8_t& artRank(int i){return i<4?line.ranks[i]:signature.ranks[i-4];}
    int artRank(int i)const{return i<4?line.ranks[i]:signature.ranks[i-4];}
    int stack(int id)const{
        if(id<0||id>=CardCount)return 0;
        if(id>=ArtEnd)return (rules.reserved[1]>>(id-ArtEnd))&1;
        return id<NPerks?perks[id]:artRank(id-NPerks);
    }
    float shieldCap()const{return stack(DeepReserve)?70.f:60.f;}
    bool hollow()const{return pilot==8&&design(gear.pieces[5])==4;}
    int art(int i)const{return artRank(i)?Arts[pilot][i].amount[artRank(i)-1]:0;}
    int rankValue(int id)const{return flight::rankValue(id,perks[id]);}
    const Challenge& challenge()const{return Trials[rules.challenge>=0&&rules.challenge<4?rules.challenge:0];}
    bool seal(int lane) const {return sealedBranch(talents,lane);}
    bool talent(int id) const { return !school(talents,id%3)&&(talents & (1<<id))!=0; }
};
// Rarity is intrinsic to a power. Ranks are acquired independently.
inline int powerRarity(int gift,int id){
    if(gift==Attunement)return id==TwinSouls||id==HandOff?2:
        id==Tempo||id==IronHide||id==SlowPulse?0:1;
    if(gift==Calling||gift==Evolution)return id==3?2:id==0?0:1;
    if(rareCard(id))return 2;
    if(classArt(id))return (id-NPerks)%2;
    return id==DeepReserve||id==3||id==8||id==11||id==20||id==22||id==24||id==27||id==34||
        id==37||id==41||id==43||id==47||id==52?1:0;
}
bool bankAct(const Run& run,Collection& book,Profile& profile,int& receipt);
void migrateRanks(Run& r);
void restoreRun7(Run& r,const void* bytes);
void restoreRun8(Run& r,const void* bytes);
V vaultGate(const Run& r);
V vaultChest(const Run& r);
V vaultPad(int pad);
V vaultTrap(const Run& r,int lane);
int vaultKey(const Run& r);
bool vaultMatch(const Run& r,int pad);
V pillar(int index);
V walkRoom(const Run& r,V from,V point,float margin);
bool crossesWall(const Act& act,V from,V to,float margin);
bool canRetrieve(const Run& owner,const Act& map,int site);
bool moveLoot(Run& owner,const Act& map,uint32_t order);
// An aimed shot uses the replicated facing and warning. No local target lookup.
inline bool rankArcher(const Enemy& e){
    return !e.arcRole&&!e.breed&&e.elite<0&&(e.type==2||e.type==9||(!e.type&&e.phase&&e.r>.75f));
}
inline int drawnBows(const Act& a,const Enemy& e){
    return windingFen(a)&&e.warn>0&&!e.rush&&rankArcher(e)?(e.type==9?3:1):0;
}
struct ArrowPath { V end,axis;float distance; };
ArrowPath arrowPath(const Act& a,const Enemy& e,int ray);
V chargeEnd(const Run& r,int enemy);
float changeDuration(const Campaign& campaign);
inline constexpr float BodyReach=.34f,ArrowReach=.37f,TrapCord=.54f,TrapFall=2.2f;
// The centre of the second funeral march is announced immediately,
// but only rises after the two outer impacts. Match the authored cast,
// including when a guest receives it partway through the warning.
inline constexpr float FuneralSides=1.22f,FuneralMiddle=2.02f;
inline constexpr float FuneralDelay=FuneralMiddle-FuneralSides;
inline constexpr bool delayedMiddle(int glyph,float total){
    return glyph==25&&total>FuneralMiddle-.001f&&total<FuneralMiddle+.001f;
}
inline int shotRole(const Shot& s){return s.hostile?int((uint32_t(s.style)>>12)&3u):0;}
inline int chapterGlyph(const Campaign& c,int type,int role=0){
    if((role==1||role==3)&&c.place()>=0)return 37+c.place();
    if(role==2&&c.place()>=0)return 49+c.place();
    if(type==20&&c.ruler()>=0)return 25+c.ruler();
    return type>=0&&type<NTypes?type:10;
}
float guardianShot(const Run& r);
V constrainRoom(const Run& r,V point,float margin=0);
void arrive(Run& h,int seat);
bool guardianFloor(const Run& r);
extern const Text Calls[NPilots][4];
int destination(const Run& r,int slot);
int encounter(const Run& r,int slot);
void embark(Run& r,int tier=0);
int roadCount(const Run& r);
int unlocked(const Collection& book);
int legacyTrophies(const Run& r);
void recordVictory(Collection& book,const Run& r);
int vouchers(const Journey& j);
bool markedFoe(const Run& r,const Enemy& foe);
int conclusion(const Journey& j);
bool hiddenRoad(const Journey& j,int chapter);
void takeRoad(Run& r,int slot);
// Only the selected hero's approved nodes and the 20 purchases travel over the wire.
// Each row belongs to the saved hero kit. A school bonus is earned at
// three distinct purchases in that row, without extra gear state.
inline int forged(const int* meta,int row){
    int n=0;for(int j=0;j<5;++j)n+=meta[row*5+j];return n;
}
Training training(const Profile& p,int pilot);
Training training(const Run& run);
bool validTraining(Training kit);
bool canTrain(const Profile& p,int pilot);
void startTrained(Run& run,Training kit,uint32_t seed,int pilot);
struct Team {
    Score scores[4]{};
    Rescue rescues[4]{};
    void rescue(int mask);
    Run world,heroes[4];
    Input controls[4];
    int connected=0,current=0,count=1;
    void begin(uint32_t seed,const int* classes,const Training* kits=nullptr);
    void tick(int mask);
    uint8_t attacker[MaxEnemies]{},igniter[MaxEnemies]{};
    uint32_t turn=0,attacks[4]{},spells[4]{};
    uint16_t shotSerial=0;
    int votes[4]{},answered=0,automatic=0;
    void deal(bool firstLevel=false);
    void dealPersonal(int seat);
    void enterAct(int study=0);
    void enterCampaign(CampaignId id,int roster,const Preparation* plans,int study=RandomCrossing);
    void settleVictory(int mask);
    bool confirmHalt(int seat,int chapter,const Preparation& plan,bool ready);
    bool depart(int mask,int available=playableActs());
    bool moveLoot(int seat,uint32_t order);
    int options(int seat) const;
    bool vote(int seat,uint32_t round,int slot);
    bool pick(int seat,uint32_t round,int slot,bool confirm);
    void resolve();
    void view(int seat,Run& dest) const;
    void select(int seat);
};
struct Field { V point; float radius; };
struct PowerStats {
    int beats, ticks;
    float delay, radius, damage, finish, heal, shield;
};
extern const Text Paths[NPilots][4], Gear[Mend+1], Disciplines[NPilots][12], Creatures[NTypes], Sites[5];
inline constexpr int Ranks[]={80,200,400,700,1200,1800,2400,3000,4200,6000};
int points(const Profile& p,int pilot);
// Session time is never written into a run. Keep the same deadline through
// redraws and previews. World ticks, including damage and ongoing casts, stop.
inline bool timedHand(const Run& h){
    return h.act.active&&h.reward&&!h.dead&&!h.route.ending&&discovery(h.act)==Discovery::None;
}
inline int waitingSeats(const Team& t,int mask){
    int pending=0;
    if(t.world.act.active&&!t.world.route.ending&&guardianShot(t.world)<0)
        for(int i=0;i<4;++i)if(mask&t.connected&(1<<i)){
            const auto& h=t.heroes[i];
            // The hand belongs to one seat. All seats share the combat pause,
            // even when only a subset earned an exploration reward.
            if(h.act.active&&h.reward&&!h.dead)pending|=1<<i;
        }
    return pending;
}
struct ChoiceClock {
    double end=0;
    int ready=0;
    // Only the live host stages confirmations. Never serialize a wall clock
    // or apply a rank before the last player accepts the group choice.
    bool submit(Team& t,int seat,uint32_t token,int slot,bool confirm,double now){
        if(!t.world.act.active)return t.pick(seat,token,slot,confirm);
        if(seat<0||seat>=4||!(t.connected&(1<<seat)))return false;
        const int bit=1<<seat;
        const bool paused=(waitingSeats(t,t.connected)&bit)!=0;
        if(!paused||!end||now>=end)return false;
        if(slot>=3){
            if(!t.pick(seat,token,slot,confirm))return false;
            ready&=~bit;
            return true;
        }
        if((confirm&&slot<0)||!t.pick(seat,token,slot,false))return false;
        if(confirm)ready|=bit;else ready&=~bit;
        return true;
    }
    bool hold(Team& t,int mask,double now){
        const int pending=waitingSeats(t,mask);
        ready&=pending;
        if(!pending){end=0;return false;}
        if(!end){end=now+PickSeconds;t.automatic=0;}
        for(auto& in:t.controls)in={};
        const bool expired=now>=end;
        if(expired||ready==pending){
            for(int i=0;i<4;++i)if(pending&(1<<i)){
                const auto& h=t.heroes[i];
                // Apply exactly the hand shown. Any queued hand gets a new
                // clock before the host can advance the next world tick.
                const uint32_t token=handToken(h);
                const int slot=t.votes[i]>=0?t.votes[i]:int((h.seed+token+i)%t.options(i));
                if(t.pick(i,token,slot,true)&&!(ready&(1<<i)))t.automatic|=1<<i;
            }
            ready=0;end=0;
        }
        return true;
    }
};
inline constexpr int TraitCount=21, RefundTraits=TraitCount, MaxTraining=10;
inline constexpr bool finalTrait(int n){return (n>=6&&n<12)||n>=15;}
inline constexpr int traitCost(int n){return finalTrait(n)?2:1;}
inline constexpr int seedArt(int n){return (n-12+4)%ClassCards;}
inline constexpr int prerequisite(int n){return n<3?-1:n<6|| (n>=12&&n<15)?n%3:(n>=15?12:3)+n%3;}
inline constexpr int rival(int n){return n<3?-1:n<6?n+9:n<9?n+3:n<12?n-3:n<15?n-9:n<18?n+3:n-3;}
inline constexpr int SealFirst=106;
inline constexpr bool completeOrigin(int tree,int lane){
    constexpr int leaves=(1<<6)|(1<<9)|(1<<15)|(1<<18);
    return !school(tree,lane)&&(tree&(leaves<<lane));
}
inline constexpr int traitSpent(int tree){
    int sum=0;
    for(int b=0;b<3;++b)if(sealedBranch(tree,b))++sum;
    for(int i=0;i<TraitCount;++i)if(tree&(1<<i))sum+=traitCost(i);
    return sum;
}
inline constexpr bool legalTree(int tree){
    if(tree<0||tree>=(1<<27))return false;
    for(int b=0;b<3;++b)if((sealedBranch(tree,b)&&!completeOrigin(tree,b))||(school(tree,b)&&!(tree&(1<<b))))return false;
    for(int i=3;i<TraitCount;++i)if((tree&(1<<i))&&(!(tree&(1<<prerequisite(i)))||(tree&(1<<rival(i)))))return false;
    return true;
}
inline const Text& traitText(int hero,int node){
    return node<12?Disciplines[hero][node]:Arts[hero][seedArt(node)].card;
}
bool train(Profile& p,int pilot,int node);
const Field* fields(int biome);
bool nearSite(const Run& r);
PowerStats powerStats(const Run& r);
struct CriticalSources {
    float base,talent,dagger,helmet,manualBonus,autoFactor;
    bool certain;
};
CriticalSources criticalSources(const Run& r);
inline bool dodgeCritical(const Run& r){return r.pilot==0&&r.dashTime>0;}
float critChance(const Run& r,bool manual);
float resistance(const Run& r);
float enemyLife(int type,int wave);
struct AttackProfile {
    V arc;                       // reach and half angle in radians
    float damage,shot,speed,life,period;
    int count;
    // This release is sampled before swing advances the cycle. Extra
    // arrows, rear shots and the temporary echo keep their own base.
    float centreBonus=0;
    float frontShot(int index,int total)const{return shot+(index==total/2?centreBonus:0.f);}
};
AttackProfile attackProfile(const Run& hero);
float attackRate(const Run& r);
float attackInterval(const Run& r,int phase);
float missileSpeed(const Run& r);
float shotDamage(const Run& r,float base,bool primary,bool critical);
float volleyScale(const Run& r,int index,int total,bool solo,int phase);
float dodgeDelay(const Run& r);
float stride(const Run& r);
int waveSize(const Run& run);
float powerDelay(const Run& run);
inline float blinkRange(const Run& r){return r.pilot==3&&r.talent(5)?15.f:11.f;}
float shiftRadius(const Run&);
float powerRadius(const Run& run);
V powerTarget(const Run& run,V cursor);
bool overdrive(const Run& run);
enum class CardGate : uint8_t {
    Open, Class, FullHealth, Burn, Chill, Lightning, MissingEffect, ShortChill, Later, Closed
};
CardGate startingGate(const Run& hero,int id);
inline bool soloCandidate(const Run& hero,int id){return startingGate(hero,id)==CardGate::Open;}
const Text& offering(const Run& run,int slot);
struct OathReceipt {
    int card=-1,rank=0,coins=0;
    float hp=0,shield=0;
};
OathReceipt previewOath(const Run& hero,int slot,Run& scratch);
const Text& stanceAt(int id);
const Text& stance(const Run& run); // pending = active stance (0 none)
int cost(int index);
bool buy(Profile& profile,int index);
void start(Run& run,const Profile& profile,uint32_t seed,int pilot);
// Concrete results of one school trigger, excluding the hit or cast itself.
// Time deltas are in hundredths of a second, matching the displayed amounts.
struct SchoolSample {
    int damage=0,shield=0,heal=0,dodge=0,power=0,skill=0,haste=0;
    int marked=0,chilled=0,burning=0,pulled=0,pushed=0,raised=0;
    bool operator==(const SchoolSample&)const=default;
};
SchoolSample sampleSchool(Run& scratch,int hero,int last,int book);

struct Practice {int damage=0,shield=0,heal=0,marks=0,chill=0,fire=0;};
Practice study(Run& run,int hero,int last,int book=0);
// For Act I the run stays at its initial position. Reproject the
// positions of its companions, area effects and shots for the camp.
// One showcase per reset on a disposable camp Run. Drive the real input
// edges at simulation rate so a slow frame cannot skip a demonstration.
inline void demonstrate(Run& test,int mode,Input& in){
    if(!mode)return;
    const int t=60*test.seconds+test.tick;
    if(mode==2||mode==3||(mode==4&&t>=108))test.fire=.1f;
    in.cast=t==(mode==4?135:24)&&(mode==2||mode==4);
    in.skill=t==(mode==4?330:24)&&(mode==3||mode==4);
}
void spar(Run& run,V origin,V dummy,Input input);
bool adjustTrial(Run& run,int actor,int action);
void step(Run& run,Input input); // 60Hz, no-op when reward or dead
bool canRedraw(const Run& run,int allies=0,const Run* scene=nullptr);
bool redraw(Run& run,int keep,int allies=0,const Run* scene=nullptr);
void choose(Run& run,int slot); // 0..2
void finish(Profile& profile,const Run& run); // exactly once after death/abandon; coins + goals + pilots
bool valid(const Profile& profile);
bool valid(const Run& run);
Input autopilot(const Run& run,int seat=0);
#include "CombatRules.inl"
#include "WeaponRhythm.inl"
} // namespace flight
