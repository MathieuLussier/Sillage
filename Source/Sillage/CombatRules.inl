// Pressure rises continuously in Survival only. Campaign rooms use their own curve.
inline float pressure(const Run& r){
    if(r.route.active||r.wave<=5)return 0;
    float depth=float(r.wave-5);
    return depth/(depth+10.f);
}
// Checked against the same bank and building margins as movement.
// Merely approaching the map centre is not sufficient on winding paths.
inline bool forcedMarchZone(const Run& r){
    return r.act.active?!onTrail(r.act,r.p,3.5f):r.p.x*r.p.x+r.p.y*r.p.y>256.f;
}
inline float hpThreshold(float maximum,int percent){return (maximum*percent)/100.f;}
// The hand and the host advance identical ranks. Only the host emits
// healing and Shield events or updates the party scoreboard.
struct ImmediateGain {float hp=0,shield=0;};
inline ImmediateGain advanceCard(Run& r,int id){
    if(id<0||id>=CardCount||r.stack(id)>=cardCap(id))return {};
    if(id>=ArtEnd){
        r.rules.reserved[1]|=uint8_t(1u<<(id-ArtEnd));
        return {0,id==DeepReserve?10.f:0.f};
    }
    if(classArt(id)){++r.artRank(id-NPerks);return {};}
    ++r.perks[id];
    if(id!=47)return {};
    r.maxHp+=r.rankValue(id)-rankValue(id,r.perks[id]-1);
    return {r.maxHp,0};
}
inline float recovery(const Run& r,float n){
    if(r.hp<=0)return 0;
    if(r.route.tier>=2)n*=.65f;
    if(r.route.flags&&r.route.trail[5]==2)n*=.5f;
    return n;
}
inline float overhealShield(const Run& r,float recovered){
    if(r.pilot!=4||!r.art(0)||r.pending==9||r.hp+recovered<=r.maxHp)return 0;
    return (r.hp+recovered-r.maxHp)*(.01f*r.art(0));
}
inline int focusRanks(const Run& r){
    int n=r.perks[56];
    for(int i=25;i<=34;++i)n+=r.perks[i];
    return n;
}
inline float techniqueDelay(const Run& r){return Skills[r.pilot].cooldown/(1+.055f*focusRanks(r));}
// Trait values share a cap when several equipped items qualify at once.
// The activation is an actual weapon hit. All qualifying gains share a lock.
inline constexpr float AffixLock=1.5f;
inline constexpr int AffixBonusCap=65;
inline constexpr float affixCap(int effect){
    constexpr float value[]={8.f,4.f,.5f,1.f,1.f};
    return effect>=5&&effect<=9?value[effect-5]:float(AffixBonusCap);
}
inline constexpr float affixAmount(int effect,int rollValue){
    const float amount=rollValue*(effect<5?1.f:effect==5?.2f:effect==6?.1f:effect==7?.01f:.02f);
    return amount<affixCap(effect)?amount:affixCap(effect);
}
inline constexpr float MarkMultiplier=1.5f;
inline bool completesOrbPair(const Run& r,const Enemy& e){
    return r.pilot==3&&r.line.guard>0&&r.line.target==e.uid;
}
inline int arrowPierce(const Run& r){return r.pilot==2?(r.talent(3)?6:4):0;}
inline int projectilePierce(const Run& r){
    return arrowPierce(r)+r.rankValue(2)+r.rankValue(3);
}
inline const Run::Wound* bleedOn(const Run& r,int uid){
    for(const auto& w:r.signature.wounds)if(w.time&&w.uid==uid)return &w;
    return nullptr;
}
inline constexpr float SwordFinishReach=1.2f;
inline constexpr int SwordFinishDamage=14;
inline int swordGuard(const Run& r){return r.path==2?6:3;}
inline int heavyGuard(const Run& r){return r.spec==1?5:2;}
inline float tridentChill(const Run& r){return (r.talent(0)?2.f:1.25f)+(r.spec==1?1.f:0.f);}
inline float hammerRadius(const Run& r){return (r.art(4)?3.f:1.65f)+(r.path==1?1.5f:0.f);}
inline float hammerBurst(const Run& r){
    return (r.art(4)?float(r.art(4)):12.f)*(r.path==3&&r.hp>=r.maxHp?2.f:1.f);
}
inline int shardPierce(const Run& r){return r.talent(3)?2:1;}
inline float meleeForce(const Run& r,float base){
    return r.pilot==5&&r.talent(0)&&r.hp<.5f*r.maxHp?base*1.15f:base;
}
inline float meleeDamage(const Run& r,float force,bool crit){
    return (force+2*r.meta[4])*(crit?2.f:1.f);
}
inline int reaperGuard(const Run& r){return r.talent(7)?8:5;}
// Exact producer sets for Act I. A possible receipt from a team member
// or an enemy never turns into a permanent source on this hero.
enum Element : int { GivesBurn=1, GivesChill=2, GivesMark=4, GivesLightning=8 };
inline int nativeElements(const Run& r){
    switch(r.pilot){
    case 0:return (r.spec==2||r.art(3)||r.talent(8))?GivesLightning:0;
    case 1:return ((r.spec==2||r.talent(11))?GivesBurn:0)|
                  ((r.path==1||r.spec==1)?GivesChill:0)|(r.spec==4?GivesLightning:0);
    case 2:return GivesMark|(r.path==1?GivesBurn:0)|(r.spec==4?GivesChill:0);
    case 3:return GivesLightning|(r.spec==2?GivesChill:0);
    case 4:return GivesBurn;
    case 6:return GivesChill;
    case 7:return GivesMark;
    default:return 0;
    }
}
inline bool conductor(const Run& r){
    return (nativeElements(r)&GivesLightning)||r.weapon==Stormbow||r.perks[7]||r.perks[30]||r.perks[57]||
        design(r.gear.pieces[5])==3||design(r.gear.pieces[1])==1;
}
inline bool burningShots(const Run& r){
    return r.perks[5]||r.weapon==Emberbrand||r.pilot==4;
}
inline int elements(const Run& r){
    const auto u=r.perks;
    const auto& gear=r.gear.pieces;
    const int weapon=design(gear[0]),helm=design(gear[1]),plate=design(gear[2]),
              boots=design(gear[3]),ring=design(gear[4]),amulet=design(gear[5]);
    // Every school that supplies a permanent element already belongs to
    // a class with the same native source. No extra inference by card name.
    int sources=nativeElements(r)&7;
    if(burningShots(r)||u[17]||u[45]||(u[38]&&conductor(r))||r.charm==8||
       r.resonance.has(Firefly)||weapon==1||weapon==5||helm==5||plate==1||
       boots==1||(boots==5&&r.pending!=9)||ring==5||amulet==5)sources|=GivesBurn;
    if((!r.act.active&&r.biome==3)||r.armour==Frostmail||u[6]||u[18]||u[31]||
       r.resonance.has(BlackIce)||weapon==2||weapon==6||helm==6||
       (plate==6&&r.pending!=9)||boots==2||ring==2||ring==6)sources|=GivesChill;
    if(weapon==4||(helm==3&&r.pilot!=4)||plate==3||boots==3||ring==4||
       (amulet==6&&r.pending!=9)||(amulet==1&&(sources&GivesBurn))||
       r.resonance.has(BlackIce))sources|=GivesMark;
    // Legendary gestures are inactive on old unslotted imprints.
    if(r.imprint.schema){
        constexpr int trigger[Slots][3]={{GivesBurn,GivesMark,GivesChill},
            {GivesMark,GivesChill,0},{0,0,0},{GivesMark,0,0},
            {GivesBurn,0,0},{GivesChill,GivesBurn,0}};
        for(int slot=0;slot<Slots;++slot)if(legendary(r.gear,slot)&&design(gear[slot])>0)
            sources|=trigger[slot][(design(gear[slot])-1)%3];
        if(amulet==1&&(sources&GivesBurn))sources|=GivesMark;
    }
    return sources;
}
inline int needs(int i){return i==35?1:i==36?2:i==37?3:i==39?5:0;}
// Mark and Chill on the target are shared. Pyromancy multiplies the
// caster's own Burn ticks, and Conductor listens to the caster's bolts.
inline bool hasCardSource(const Run& hero,int id,int own,int allies){
    if(id==38)return conductor(hero);
    if(id==39)allies&=4;
    return !(needs(id)&~(own|allies));
}
inline bool hasCardSource(const Run& hero,int id,int allies){
    return hasCardSource(hero,id,elements(hero),allies);
}
// Shared by the fixed-step simulation, transport, world and HUD. No save layout changes.
constexpr int fxRank(int k){
    return k==Supplement?0:k==ShardGain?1:k==BoneBurst?5:k==PowerCast||k==Major?4:
        k==PowerWave||k==Dash||k==Hurt||k==PetEnd||k==EmberPulse||k>=SteamBurst?3:
        k==Chain||k==PetStrike||k==Detonate?2:k==Impact||k==Critical||k==Spark?0:1;
}
inline void queueFx(Fx* list,int& used,const Fx& f){
    // The network and render queues span multiple simulation ticks. Combine
    // the same owner's tiny ticks only WITHIN that unsent window, never
    // across already-numbered snapshots. Keep room for gestures and warnings.
    if(f.kind==Supplement&&f.family!=ShieldGain&&f.b.y>0){
        for(int j=used-1;j>=0;--j){
            Fx& prev=list[j];
            if(prev.kind==Supplement&&prev.family==f.family&&prev.owner==f.owner&&prev.b.y==f.b.y){
                prev.value+=f.value;prev.p=f.p;return;
            }
        }
        if(used>=MaxFx-32)return;
    }
    if(used<MaxFx){list[used++]=f;return;}
    const int rank=f.kind==Supplement&&f.family==ShieldGain?2:fxRank(f.kind);
    if(!rank)return;
    int lowest=rank,at=-1;
    for(int j=0;j<used&&lowest;++j){
        int other=fxRank(list[j].kind);
        if(other<lowest){lowest=other;at=j;}
    }
    if(at>=0)list[at]=f;
}
inline int cue(int k){return k==BoneBurst||k==Detonate?Pulse:k==PetStrike?Chain:k>=PowerWave?-1:k;}
struct Legion {int size;float blast,hp,empty,radius;bool keep;};
// The held formation may have a different lifetime from a new cast.
// Extra summons occupy only free places. Recasting renews the main group.
struct LegionStatus {int active=0,bones=0;float expires=0;};
inline LegionStatus legionStatus(const Run& r){
    LegionStatus status;
    for(const auto& pet:r.skill.minions)if(pet.life>0){
        if(!status.active||pet.life<status.expires)status.expires=pet.life;
        ++status.active;
    }
    for(const auto& node:r.line.nodes)status.bones+=node.life>0;
    return status;
}
inline int skeletonBaseLife(const Run& r){return r.path==1?16:12;}
inline float extendSkeleton(const Run& r,float life){
    const float extended=life+r.art(8),limit=r.act.active?18.f:16.f;
    return extended<limit?extended:limit;
}
inline int skeletonLife(const Run& r){return int(extendSkeleton(r,float(skeletonBaseLife(r))));}
inline int broodSize(const Run& r,int count){
    const int n=count*(r.resonance.has(TwinSouls)?2:1);
    return n<5?n:5;
}
inline Legion legion(const Run& r){
    return {broodSize(r,r.charm==6?(r.spec==1?3:2):r.spec==1?5:3),r.spec==1?75.f:r.spec==2?260.f:155.f,r.spec==1?0.f:r.spec==2?9.f:5.f,
        r.spec==2?160.f:80.f,4.f*(1+.01f*r.rankValue(25)),r.spec==1};
}
// Values at activation. Ordinary target modifiers (Mark, armour, elite
// bonuses) apply afterwards. Both the actor and the guide read this form.
struct TechniqueStats {
    float radius=0,damage=0,conditional=0,shield=0,heal=0;
    int count=0;
};
inline TechniqueStats techniqueStats(const Run& r){
    TechniqueStats v;
    v.radius=shiftRadius(r);
    switch(r.pilot){
    case 0:v.shield=r.spec==1?32.f:18.f;break;
    case 1:v.damage=r.spec==2?160.f:60.f;break;
    case 2:v.count=r.spec==1?5:r.spec==2?18:9;v.damage=r.spec==1?96.f:32.f;break;
    case 3:v.count=(r.spec==1?12:7)+(r.talent(8)?3:0);v.damage=r.spec==1?72.f:52.f;break;
    case 4:v.heal=r.spec==1?32.f:20.f;break;
    case 5:v.heal=3;break;
    case 6:v.damage=45;v.conditional=r.spec==2?290.f:135.f;v.shield=r.talent(4)?6.f:4.f;break;
    case 7:v.damage=66;v.conditional=r.spec==2?320.f:198.f;v.shield=float(reaperGuard(r));break;
    case 8:{
        const auto rule=legion(r);
        v.radius=rule.radius;v.damage=rule.blast;v.conditional=rule.empty;v.heal=rule.hp;v.count=rule.size;
        break;
    }
    }
    if(r.pending==9)v.shield=0;
    return v;
}
inline float skeletonInterval(const Run& r){return r.pilot==8&&r.talent(5)?.65f:.75f;}
inline float auraRadius(const Run& r){return r.pilot==4?4.f:r.perks[45]?3.5f:0.f;}
inline bool timedDamage(const Zone& z){return z.kind==Blast||z.kind==Mine||z.kind==Beam;}
inline float dangerRadius(const Zone& z){return z.r+(timedDamage(z)?.24f:0.f);}
inline float drainDelay(const Zone& z){return .75f-(z.total-z.time);}
inline float burnRate(const Run& r,bool marked){return 10.5f*(r.perks[39]&&marked?r.rankValue(39):1)*(r.perks[5]?.01f*r.rankValue(5):1.f);}
inline float burnTime(const Run& r){return r.pilot==4&&r.perks[5]?6.f:3.f;}
