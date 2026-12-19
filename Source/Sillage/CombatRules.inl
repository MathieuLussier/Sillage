// Pressure rises continuously in Survival only. Campaign rooms use their own curve.
inline float pressure(const Run& r){
    if(r.route.active||r.wave<=5)return 0;
    float depth=float(r.wave-5);
    return depth/(depth+10.f);
}
inline int focusRanks(const Run& r){
    int n=r.perks[56];
    for(int i=25;i<=34;++i)n+=r.perks[i];
    return n;
}
inline float techniqueDelay(const Run& r){return Skills[r.pilot].cooldown/(1+.055f*focusRanks(r));}
inline int reaperGuard(const Run& r){return r.talent(7)?8:5;}
inline bool conductor(const Run& r){
    return r.pilot==3||(r.pilot==2&&r.art(9))||(r.pilot==1&&r.spec==4)||(r.pilot==0&&(r.spec==2||r.art(3)||r.talent(8)))||r.weapon==Stormbow||r.perks[7]||r.perks[30]||r.perks[57]||
        design(r.gear.pieces[5])==3||design(r.gear.pieces[1])==1;
}
inline bool burningShots(const Run& r){
    return r.perks[5]||r.weapon==Emberbrand||r.pilot==4||(r.pilot==3&&r.art(5));
}
inline int elements(const Run& r){
    auto u=r.perks;
    bool charged=u[38]&&conductor(r);
    bool flame=(r.pilot==1&&r.spec==2)||(r.pilot==5&&r.spec==1)||(r.pilot==2&&r.path==1)||r.pilot==4||r.weapon==Emberbrand||u[5]||u[17]||u[45]||charged;
    bool cold=(!r.act.active&&r.biome==3)||r.pilot==3||(r.pilot==1&&r.path==1)||(r.pilot==5&&r.spec==2)||r.pilot==6||r.armour==Frostmail||(r.pilot==1&&r.spec==1)||u[6]||u[18]||u[31];
    bool mark=r.pilot==2||r.pilot==1||r.pilot==7||u[9]||u[31]||charged||(cold&&r.pilot==5);
    const int k=r.pilot;
    flame|=(k==0&&r.spec==4)||((k==3||k==7)&&r.path==4);
    cold|=(k==2&&r.spec==4)||(k==4&&r.path==4);
    mark|=((k==3||k==5)&&r.spec==4)||((k==6||k==8)&&r.path==4);
    flame|=r.charm==8||(k==0&&r.talent(9))||(k==1&&r.talent(11))||(k==5&&r.talent(6))||(k==8&&r.talent(11));
    cold|=(k==1&&r.talent(6))||(k==2&&(r.talent(7)||r.talent(8)))||(k==7&&(r.talent(5)||r.talent(9)));
    mark|=(k==0&&r.talent(6))||(k==3&&(r.talent(0)||r.talent(7)))||(k==4&&r.talent(8))||
        (k==5&&r.talent(11))||(k==6&&(r.talent(5)||r.talent(6)||r.talent(8)))||(k==8&&(r.talent(0)||r.talent(9)));
    cold|=(r.pilot==2&&r.art(2));
    if(r.art(3)){
        flame|=k==1||k==5;
        cold|=k==2||k==7||k==8;
        mark|=k==0||k==4||k==6;
    }
    mark|=(r.pilot==0&&r.art(2))||(r.pilot==3&&r.art(3))||(r.pilot==4&&r.art(2))||(r.pilot==8&&r.art(2));
    const auto& gear=r.gear.pieces;
    flame|=design(gear[0])==5||design(gear[1])==5||design(gear[3])==5||design(gear[4])==5||design(gear[5])==5;
    cold|=design(gear[0])==6||design(gear[1])==6||design(gear[2])==6||design(gear[4])==6;
    mark|=design(gear[0])==4||design(gear[4])==4||design(gear[5])==6;
    if(r.talents>>21)for(int lane=0;lane<3;++lane){
        const int book=school(r.talents,lane);if(!book)continue;
        for(int d=0;d<7;++d)if(r.talents&(1<<(d*3+lane))){
            int id=lesson(k,catalyst(lane,book),d);
            flame|=id==1||id==5||id==16;
            cold|=id==3||id==8||id==19;
            mark|=id==2||id==6||id==7||id==17||id==19;
        }
    }
    flame|=r.resonance.has(Firefly)||design(gear[0])==1||design(gear[2])==1||design(gear[3])==1;
    cold|=r.resonance.has(BlackIce)||design(gear[0])==2||design(gear[3])==2||design(gear[4])==2;
    mark|=r.resonance.has(BlackIce)||design(gear[1])==3||design(gear[2])==3||design(gear[3])==3||(flame&&design(gear[5])==1);
    flame|=(k==0&&r.art(8))||(k==1&&(r.art(5)||r.art(11)))||(k==2&&r.art(8))||
           (k==3&&r.art(5))||(k==5&&r.art(7))||(k==6&&(r.art(6)||r.art(9)))||(k==8&&r.art(9));
    cold|=(k==0&&r.art(11))||((k==1||k==2||k==5)&&r.art(6))||(k==4&&r.art(8))||(k==8&&r.art(7));
    mark|=(k==0&&(r.art(5)||r.art(11)))||(k==3&&(r.art(6)||r.art(8)))||(k==4&&r.art(6))||
          (k==5&&((wideFen(r.act)&&r.art(1))||r.art(5)||r.art(7)||r.art(10)||r.art(11)))||(k==6&&(r.art(5)||r.art(8)))||(k==8&&(r.art(5)||r.art(6)));
    mark|=cold&&k==5;
    return flame+2*cold+4*mark;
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
inline int broodSize(const Run& r,int count){
    const int n=count*(r.resonance.has(TwinSouls)?2:1);
    return n<5?n:5;
}
inline Legion legion(const Run& r){
    return {broodSize(r,r.charm==6?(r.spec==1?3:2):r.spec==1?5:3),r.spec==1?75.f:r.spec==2?260.f:155.f,r.spec==1?0.f:r.spec==2?9.f:5.f,
        r.spec==2?160.f:80.f,4.f*(1+.01f*r.rankValue(25)),r.spec==1};
}
inline float auraRadius(const Run& r){return r.pilot==4?4.f:r.perks[45]?3.5f:0.f;}
inline bool timedDamage(const Zone& z){return z.kind==Blast||z.kind==Mine||z.kind==Beam;}
inline float dangerRadius(const Zone& z){return z.r+(timedDamage(z)?.24f:0.f);}
inline float drainDelay(const Zone& z){return .75f-(z.total-z.time);}
inline float burnRate(const Run& r,bool marked){return 10.5f*(r.perks[39]&&marked?r.rankValue(39):1)*(r.perks[5]?.01f*r.rankValue(5):1.f);}
inline float burnTime(const Run& r){return r.pilot==4&&r.perks[5]?6.f:3.f;}
