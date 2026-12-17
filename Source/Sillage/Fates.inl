// The three highest bytes of the old campaign flag hold difficulty, personal
// purchases and shared chapter receipts. Zero receipts means pre-1.9 rules.
static int ascendedRarity(int base,int tier,int chance,int challenge=0){
    if(challenge>0&&challenge<=3){
        const int bonus=Trials[challenge].loot;
        if(chance<8+9*tier+bonus/6)return 3;
        if(chance<28+bonus/3)base=higher(base,2);
        else if(chance<62+bonus/4)base=higher(base,1);
    }
    if(!tier)return base;
    if(chance<8+9*tier)return 3;
    return higher(base,tier==1?1:2);
}
// New runs on the base tier build up to epic and legendary rolls. The
// ordinal belongs to the run, so reconnecting cannot reroll a reward.
static int journeyGrade(int rank,int number,int chance,int tier,int challenge){
    if(tier||number>4)return rank;
    const int bonus=challenge>0&&challenge<=3?Trials[challenge].loot/5:0;
    const int threshold=number==1?15:number==2?32:number==3?48:62;
    if(chance>=threshold+bonus)return 0;
    return lower(rank,number<=2?1:2);
}
int legacyTrophies(const Run& r){
    const int cleared=r.route.active?r.route.completed:r.wave-int(r.rest<=0);
    int milestones=r.route.active?(cleared>=10?1+r.route.tier:0):cleared<10?0:1+(cleared-10)/5;
    return ((1<<lower(3,milestones))-1)<<5;
}
int unlocked(const Collection& book){
    if(book.endings&0xc00u)return 3;
    if(book.endings&0x200u)return 2;
    return book.endings&0x3eu?1:0;
}
void recordVictory(Collection& book,const Run& r){
    auto& j=r.route;
    if(!j.active||j.completed!=10||j.ending<1||j.ending>5||j.tier>3)return;
    book.endings|=(1u<<j.ending)|(1u<<(8+j.tier));
}
int vouchers(const Journey& j){
    int n=2;
    for(int bits=j.sigils;bits;bits&=bits-1)--n;
    return n;
}
bool hiddenRoad(const Journey& j,int chapter){
    if(!j.flags)return false;
    switch(chapter){
    case 4:return j.trail[0]==1&&j.trail[2]==1;
    case 8:return j.trail[2]==2&&j.trail[5]==2;
    case 10:return j.trail[3]==3||j.trail[7]==3;
    default:return false;
    }
}
int roadCount(const Run& r){
    return !r.vault.room&&hiddenRoad(r.route,r.wave)?3:2;
}
int conclusion(const Journey& j){
    if(!j.flags){
        int light=0;
        for(int x:j.trail)light+=x==1;
        return light==5?3:light>5?1:2;
    }
    if(j.trail[9]==3)return j.trail[3]==3?4:5;
    if(j.trail[9]==2)return 2;
    return j.trail[2]==1?1:3;
}
bool markedFoe(const Run& r,const Enemy& foe){
    const auto& j=r.route;
    if(!j.flags||foe.uid<=0||(!j.tier&&j.event!=5))return false;
    return foe.type>=15?j.event==5||j.tier==3:foe.uid%(j.event==5?4:j.tier==3?5:8)==0;
}
static bool fatesValid(const Run& r){
    auto& j=r.route;
    if(!j.flags){
        if(j.tier||j.sigils||j.event>4||j.ending>3||r.gift==Caravan)return false;
        for(int x:j.trail)if(x>2)return false;
        return true;
    }
    if(!j.active||j.tier>3||!(j.flags&1)||j.flags>15||j.sigils>63||vouchers(j)<0)return false;
    if(j.trail[0]!=1&&(j.flags>1||j.sigils))return false;
    for(int i=0;i<10;++i)if(j.trail[i]==3&&!hiddenRoad(j,i+1))return false;
    for(int i=0;i<3;++i){
        const int bought=(j.sigils>>(2*i))&3;
        if(bought==3||(bought&&!(j.flags&(2<<i))))return false;
    }
    if(r.gift==Caravan){
        if((r.wave!=3&&r.wave!=6&&r.wave!=9)||!(j.flags&(1<<int(r.wave/3)))||
           j.choosing||r.waveTime!=0||r.choice[0]!=0||r.choice[1]!=1||r.choice[2]!=2)return false;
    }
    return !j.ending||(j.completed==10&&j.ending==conclusion(j));
}
