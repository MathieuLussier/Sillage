// Independent, conservative scoring for a fresh solo profile. Count an
// immediately usable rule, including defense, travel, shrines and kills.
// No credit for hypothetical equipment, friendly casts or hostile Marks.
// A prospective card can still win the strategic preference in OmegaRuns.
static bool passiveArmy(const Run& r){
    return r.pilot==8&&(r.art(5)||r.resonance.has(LastRites));
}
static int freeScore(const Run& r,int id){
    const int h=r.pilot;
    const bool chain=r.perks[7]||(h==0&&r.art(3))||(h==3&&r.art(4));
    const bool fire=h==4||(h==2&&r.path==1)||r.perks[5]||r.perks[45]||r.resonance.has(Firefly)||(chain&&r.perks[38]);
    const bool cold=h==6||r.perks[6];
    const bool marked=h==7||(h==2&&r.art(4))||(cold&&r.resonance.has(BlackIce));
    const bool summon=passiveArmy(r);
    const bool heal=r.resonance.has(SlowPulse)||r.perks[44]||r.perks[54]||(h==4&&r.art(5));
    if(r.gift==Attunement){
        if(id==LastRites)return 24;
        if(id==SlowPulse&&h==4)return 23;
        if(id==Tempo)return 22;
        if(id==TwinSouls&&summon)return 21;
        if(id==BlackIce&&cold)return 20;
        if(id==Firefly)return 19;
        if(id==IronHide||id==SlowPulse)return 17;
        if(id==Thornward&&(h==0||h==1||h==2||(h==4&&(r.spec==3||r.art(0)))||
            (h==3&&r.spec==3)||(h==5&&r.art(0))||summon||r.stack(DeepReserve)||r.perks[44]||
            r.perks[48]||r.perks[50]))return 12;
        return 0;
    }
    if(r.gift==Calling){
        // L5 cards that also affect the weapon, independent of using
        // the technique. Sample their alternatives instead of always
        // preferring the higher rarity.
        constexpr int available[]={3,5,3,12,6,9,9,5,6};
        return (available[h]&(1<<id))?19:0;
    }
    if(r.gift==Evolution){
        constexpr int available[]={6,6,5,3,5,5,6,6,6};
        return (available[h]&(1<<id))&&(h!=8||summon)?19:0;
    }
    if(classArt(id)){
        const int a=id-NPerks;
        switch(h){
        case 0:return a==0||a==3||a==4||a==5?20:0;
        case 1:case 6:return a==0||a==4||a==5?20:0;
        case 2:return a==0||a==4||(marked&&(a==3||a==5))?20:0;
        case 3:return a==4||a==5||(chain&&a==3)?20:0;
        case 4:return a==4||a==5||(heal&&a==0)?20:0;
        case 5:case 7:return a==0||a==1||a==4||a==5?20:0;
        case 8:return a==0||a==5||(summon&&(a==2||a==4))?20:0;
        }
    }
    if(id<15||id==55)return 16;
    if(id==DeepReserve||id==58||id==59)return 15;
    if((id==35&&fire)||(id==36&&cold)||(id==37&&fire&&cold)||
       (id==38&&chain)||(id==39&&fire&&marked))return 14;
    if(id==40||id==45||id==47||id==53)return 13;
    if(id>=42&&id<=54)return 12;
    return 0;
}
static int freeBest(const Run& r){
    int slot=0;
    for(int i=1;i<3;++i)if(freeScore(r,r.choice[i])>freeScore(r,r.choice[slot]))slot=i;
    return slot;
}
