static bool connects(const Run& r,int id){
    if(classArt(id)){
        const int a=id-NPerks;
        if(r.art(partnerArt(r.pilot,a)))return true;
        for(int j=0;j<ClassCards;++j)if(r.art(j)&&partnerArt(r.pilot,j)==a)return true;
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
static void hybridHand(Run& r,bool* ready,const int* seen){
    // Draw one class direction, an alternative, and a shared tool. Exhausted
    // pools can spill over. Draws use only the owner's RNG and history.
    int filled=0;
    for(int slot=0;slot<3;++slot){
        int pool[CardCount]{},weights[CardCount]{},n=0,total=0;
        bool rare=slot==0&&r.premium;
        if(!rare)rare=toss(r,100)<(slot==2?12:26);
        const bool grow=slot==0&&r.level>=4&&toss(r,100)<58;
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
                if(slot==1&&filled&&classArt(id)&&classArt(r.choice[0])){
                    if((r.choice[0]-NPerks)/2==(id-NPerks)/2)w/=4;
                    if(cardRole(r.pilot,r.choice[0])==cardRole(r.pilot,id))w=w*2/3;
                }
                if(slot==2){
                    const auto role=cardRole(r.pilot,id);
                    if(r.hp<.6f*r.maxHp&&(role==CardRole::Defense||role==CardRole::Support))w+=55;
                    if(r.shield>=r.shieldCap()&&id==DeepReserve)w+=70;
                    if(role==CardRole::Mobility&&r.dashCD>0)w+=25;
                }
                if(age==1)w=w*2/3;
                if(!age&&!(rank&&grow))w=1;
                if(seen&&seen[id])w/=2;
                if(!slot&&r.premium&&!rareCard(id))w=0;
                pool[n]=id;weights[n]=higher(1,w);total+=weights[n++];
            }
        }
        if(!slot&&r.premium){
            bool haveRare=false;
            for(int j=0;j<n;++j)haveRare|=rareCard(pool[j]);
            if(haveRare)for(int j=0;j<n;++j)if(!rareCard(pool[j])){total-=weights[j];weights[j]=0;}
        }
        int ticket=toss(r,total);
        for(int j=0;j<n;++j)if((ticket-=weights[j])<0){
            const int id=pool[j];r.choice[filled++]=id;ready[id]=false;break;
        }
    }
    emit(r,Level,r.p);
}
