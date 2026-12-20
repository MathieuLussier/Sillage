// Producer cards specialise an existing affinity. Consumers can also
// use statuses supplied by allies (hasCardSource checks ownership).
static CardGate travellerGate(const Run& r,int id,int own){
    const bool ranged=r.pilot==2||r.pilot==3||r.pilot==6||r.pilot==8;
    switch(id){
    case 0:case 1:case 15:case 55:return ranged?CardGate::Open:CardGate::Class;
    case 2:case 3:case 4:case 10:case 12:case 13:return r.pilot!=4?CardGate::Open:CardGate::Class;
    case 5:case 17:case 45:return own&GivesBurn?CardGate::Open:CardGate::Burn;
    case 6:case 18:case 31:return own&GivesChill?CardGate::Open:CardGate::Chill;
    case 7:case 30:case 38:case 57:return conductor(r)?CardGate::Open:CardGate::Lightning;
    case 40:return r.pilot==8||r.pilot==7?CardGate::Open:CardGate::Class;
    case 59:return r.pilot==3||r.perks[35]||r.perks[36]?CardGate::Open:CardGate::Later;
    default:return CardGate::Open;
    }
}
static bool connects(const Run& r,int id){
    if(classArt(id)){
        const int a=id-NPerks;
        if(linkedOwned(r,a)>=0)return true;
        return (r.hollow()&&a<2)||
            (r.pilot==8&&design(r.gear.pieces[0])==3&&(a<=2||a==4))||
            (r.pilot==2&&design(r.gear.pieces[1])==3&&(a==0||a==3||a==5))||
            (r.pilot==7&&design(r.gear.pieces[0])==3&&a==4);
    }
    if(id==DeepReserve)return r.shield>=25||r.perks[22]||r.perks[32]||r.hollow()||
        (r.pilot==8&&r.art(0))||(r.pilot==4&&r.art(0));
    if(id==QuickReprieve)return r.pilot==8||focusRanks(r)>0;
    if(id==14)return r.pilot==1||r.pilot==4||r.perks[13];
    if(id==19)return r.pilot==0&&(r.art(0)||r.art(3));
    if(id==21)return r.perks[16]||r.perks[19];
    if(id==26||id==44||id==54)return r.pilot==4&&r.art(0);
    if(id==29)return r.pilot==0||(r.pilot==6&&r.art(0));
    if(id==53)return r.pilot==5;
    if(id==3)return r.perks[2]||r.pilot==2;
    if(id==12)return (r.pilot==2&&r.art(3))||(r.pilot==7&&r.art(1))||r.pilot==8;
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
// Sources usable without a class button, distinct from a general affinity.
// A teammate or a future cast can unlock an offer but never gets this weight.
// The supported triggers here are movement, critical hits, weapon contacts,
// kills, taking damage and persistent effects. Power-only equipment is absent.
enum Supply : int { RaisesSkeletons=16, CanOverheal=32 };
static int passiveSources(const Run& r){
    const int h=r.pilot;
    const auto& gear=r.gear.pieces;
    const int weapon=design(gear[0]),helm=design(gear[1]),plate=design(gear[2]);
    int bits=0;
    if((h==0&&r.art(3))||(h==3&&r.art(4))||r.perks[7]||r.weapon==Stormbow||helm==1)
        bits|=GivesLightning;
    if(h==7||(h==2&&(r.art(4)||r.talent(9)))||weapon==4||(helm==3&&h!=4)||plate==3)
        bits|=GivesMark;
    if(h==8&&(r.art(5)||r.resonance.has(LastRites)||weapon==3))bits|=RaisesSkeletons;
    if(h==4&&(r.art(5)||r.resonance.has(SlowPulse)||r.perks[44]||r.perks[54]||
       weapon==3||design(r.gear.cloak)==7||r.armour==Chalice))bits|=CanOverheal;
    if(r.talents){
        for(int event:{0,1,3}){
            if(school(r.talents,event/2)!=1+event%2)continue;
            for(int d=0;d<7;++d)if(r.talents&(1<<(d*3+event/2))){
                switch(lesson(h,event,d)){
                case SchoolRule::Hunt:case SchoolRule::Pursuit:bits|=GivesMark;break;
                case SchoolRule::Stoke:bits|=CanOverheal;break;
                case SchoolRule::Reveille:bits|=RaisesSkeletons;break;
                case SchoolRule::Static:bits|=GivesLightning;break;
                }
            }
        }
    }
    if(burningShots(r)||(h==2&&r.path==1)||r.perks[45]||r.resonance.has(Firefly)||
       weapon==1||weapon==5||helm==5||plate==1||(r.perks[38]&&(bits&GivesLightning)))bits|=GivesBurn;
    if(h==6||r.perks[6]||r.armour==Frostmail||weapon==2||weapon==6||helm==6||
       (plate==6&&r.pending!=9))bits|=GivesChill;
    if((bits&GivesChill)&&r.resonance.has(BlackIce))bits|=GivesMark;
    return bits;
}
static bool independentTrigger(const Run& r,int id,int supply){
    const int h=r.pilot;
    if(classArt(id)){
        const int a=id-NPerks;
        if(h==2&&(a==3||a==5))return (supply&GivesMark)!=0;
        if(h==3&&a==3)return (supply&GivesLightning)!=0;
        if(h==4&&a==0)return (supply&CanOverheal)!=0;
        if(h==6&&a==0)return true;
        if(h==7&&a==1)return true;
        if(h==8){
            if(a==0)return true;
            if(a==2||a==4)return (supply&RaisesSkeletons)!=0;
        }
        const int trigger=artAction(h,a);
        return trigger=='W'||trigger=='G';
    }
    if(id==38)return (supply&GivesLightning)!=0;
    if(needs(id))return !(needs(id)&~supply);
    return id<15||(id>=40&&id<=55&&id!=41)||id==58||id==59||id==DeepReserve;
}
static void hybridHand(Run& r,bool* ready,const int* seen){
    // Draw one class direction, an alternative, and a shared tool. Exhausted
    // pools can spill over. Draws use only the owner's RNG and history.
    const int supply=wideFen(r.act)?passiveSources(r):0;
    int filled=0;
    for(int slot=0;slot<3;++slot){
        int pool[CardCount]{},weights[CardCount]{},n=0,total=0;
        const int tier=wideFen(r.act)?rollTier(r,slot==0&&r.premium):-1;
        bool rare=slot==0&&r.premium;
        if(!rare)rare=toss(r,100)<(slot==2?12:26);
        const bool grow=slot==0&&(discovery(r.act)!=Discovery::None||(r.level>=4&&toss(r,100)<58));
        const bool widen=wideFen(r.act)&&slot==2&&filled==2&&
            !independentTrigger(r,r.choice[0],supply)&&!independentTrigger(r,r.choice[1],supply);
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
                if(widen&&independentTrigger(r,id,supply))w*=5;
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
