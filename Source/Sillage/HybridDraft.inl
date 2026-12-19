// In the expanded marsh, the general pool is a set of useful changes to
// movement, recovery, weapon handling and cooldowns. A themed card needs
// a link to the hero's own kit. Never create a theme through a party mate.
static bool travellerCard(const Run& r,int id){
    // Hammer strikes cannot use projectile range, execution or bullet shockwaves.
    if(r.pilot==4&&(id==10||id==12||id==14))return false;
    switch(id){
    case 0:case 1:case 2:case 3:case 4:case 13:case 15:
        return r.pilot==2||r.pilot==3||r.pilot==6||r.pilot==8;
    case 5:case 17:case 35:case 39:case 45:case 58:return (elements(r)&1)!=0;
    case 6:case 18:case 31:case 36:return (elements(r)&2)!=0;
    case 7:case 30:case 38:case 57:return conductor(r);
    case 37:return (elements(r)&3)==3;
    case 40:case 55:return r.pilot==8||r.pilot==7;
    case 59:return r.pilot==3;
    default:return true;
    }
}
static bool connects(const Run& r,int id){
    if(classArt(id)){
        const int a=id-NPerks;
        if(linkedOwned(r,a)>=0)return true;
        return (r.hollow()&&a<2)||(r.pilot==2&&design(r.gear.pieces[1])==3&&(a==0||a==3||a==5))||
            (r.pilot==7&&design(r.gear.pieces[0])==3&&a==4);
    }
    if(id==DeepReserve)return r.shield>=25||r.perks[22]||r.perks[32]||r.hollow()||
        (r.pilot==8&&r.art(0))||(r.pilot==4&&r.art(0));
    if(id==QuickReprieve)return r.pilot==8||r.resonance.has(TwinSouls);
    if(id==11)return r.pilot==2||r.pilot==1;
    if(id==38||needs(id))return true;
    if(id==5||id==6)return (elements(r)&(id==5?2:1))!=0;
    if(id==24||id==20)return r.perks[id==20?24:20]!=0;
    return false;
}
// Bits 0..1 belong to the single-use tools. The upper six are an
// individual dry streak, advanced at reveal, never on preview or redraw.
static int rollTier(Run& r,bool premium=false){
    const int dry=r.rules.reserved[1]>>2;
    const int chance=premium?100:lower(50,3+2*dry+(r.act.offered>5?3:0));
    const int pick=toss(r,100);
    return pick<chance?2:pick<chance+34?1:0;
}
static void logOffer(Run& r,int id){
    const int count=powerRarity(r.gift,id)==2?0:lower(63,1+(r.rules.reserved[1]>>2));
    r.rules.reserved[1]=uint8_t((r.rules.reserved[1]&3)|(count<<2));
}
static void mixOffers(Run& r){
    for(int j=2;j>0;--j){
        const int i=toss(r,j+1),temp=r.choice[i];
        r.choice[i]=r.choice[j];r.choice[j]=temp;
    }
}
static void milestoneDeal(Run& r,int (&ids)[4],bool signature){
    for(int j=0;j<3;++j){
        const int tier=rollTier(r);
        int matches[4]{},n=0;
        if(j||!signature)for(int k=j;k<4;++k)if(powerRarity(r.gift,ids[k])==tier)matches[n++]=k;
        int pick=!j&&signature?0:n?matches[toss(r,n)]:j+toss(r,4-j);
        r.choice[j]=ids[pick];ids[pick]=ids[j];
        logOffer(r,r.choice[j]);
    }
    mixOffers(r);
}
static void hybridHand(Run& r,bool* ready,const int* seen){
    // Draw one class direction, an alternative, and a shared tool. Exhausted
    // pools can spill over. Draws use only the owner's RNG and history.
    int filled=0;
    for(int slot=0;slot<3;++slot){
        int pool[CardCount]{},weights[CardCount]{},n=0,total=0;
        const int tier=wideFen(r.act)?rollTier(r,slot==0&&r.premium):-1;
        bool rare=slot==0&&r.premium;
        if(!rare)rare=toss(r,100)<(slot==2?12:26);
        const bool grow=slot==0&&(discovery(r.act)!=Discovery::None||(r.level>=4&&toss(r,100)<58));
        for(int pass=0;pass<2&&!n;++pass){
            for(int id=0;id<CardCount;++id){
                if(!ready[id]||(!pass&&(classArt(id)!=(slot!=2))))continue;
                const int rank=r.stack(id);
                int age=2;
                for(int j=5;j>=0;--j)if(r.rules.recent[j]==id+1||r.line.rare[j]==id+1)age=j/3;
                const bool match=connects(r,id);
                // Recent declines carry almost no weight. A chosen rank can
                // return early in the growth slot, but not crowd out discovery.
                int w=rare==rareCard(id)?36:7;
                if(rank&&grow)w+=66;
                if(rank&&slot==1)w=2;
                if(match)w+=r.level>2?19:7;
                if(wideFen(r.act)&&slot==0&&r.level>2){
                    if(rank&&grow)w+=135;
                    if(!rank&&match)w+=15;
                    if(classArt(id)&&r.art(partnerArt(r.pilot,id-NPerks)))w+=30;
                }
                if(slot==1&&filled&&classArt(id)&&classArt(r.choice[0])){
                    const bool similar=artAction(r.pilot,r.choice[0]-NPerks)==artAction(r.pilot,id-NPerks);
                    const bool sameRole=cardRole(r.pilot,r.choice[0])==cardRole(r.pilot,id);
                    if(similar)w/=2;
                    if(sameRole)w/=2;
                    if(!rank&&!match&&!similar)w+=12;
                }
                if(slot==2){
                    const auto role=cardRole(r.pilot,id);
                    if(r.hp<.6f*r.maxHp&&(role==CardRole::Defense||role==CardRole::Support))w+=55;
                    if(r.shield>=r.shieldCap()&&id==DeepReserve)w+=70;
                    if(role==CardRole::Mobility&&r.dashCD>0)w+=25;
                }
                if(age==1)w=w*2/3;
                if(!age&&!(rank&&grow))w=1;
                // A previous pick is not a decline. Let a learned art grow
                // while keeping the second draw open to new actions.
                if(wideFen(r.act)&&rank&&slot==1)w=age?9:1;
                if(seen&&seen[id])w/=2;
                if(!slot&&r.premium&&!rareCard(id))w=0;
                pool[n]=id;weights[n]=higher(1,w);total+=weights[n++];
            }
        }
        if(tier>=0){
            int costs[CardCount]{},best=100;
            for(int j=0;j<n;++j){
                const int id=pool[j];
                const int offered=powerRarity(Normal,id);
                const bool declined=!r.stack(id)&&(r.rules.recent[0]==id+1||r.rules.recent[1]==id+1||
                    r.rules.recent[2]==id+1||r.line.rare[0]==id+1||r.line.rare[1]==id+1||r.line.rare[2]==id+1);
                const int cost=(offered==tier?0:offered<tier?2:3)+(declined&&!(r.premium&&!slot)?4:0);
                best=lower(best,cost);costs[j]=cost;
            }
            total=0;
            for(int j=0;j<n;++j){
                if(costs[j]!=best)weights[j]=0;
                total+=weights[j];
            }
        }else if(!slot&&r.premium){
            bool haveRare=false;
            for(int j=0;j<n;++j)haveRare|=rareCard(pool[j]);
            if(haveRare)for(int j=0;j<n;++j)if(!rareCard(pool[j])){total-=weights[j];weights[j]=0;}
        }
        int ticket=toss(r,total);
        for(int j=0;j<n;++j)if((ticket-=weights[j])<0){
            const int id=pool[j];r.choice[filled++]=id;ready[id]=false;
            if(tier>=0)logOffer(r,id);
            break;
        }
    }
    if(wideFen(r.act))mixOffers(r);
    emit(r,Level,r.p);
}
