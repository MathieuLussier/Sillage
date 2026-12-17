// Six slots with three houses each. The slot is implied by the loadout index.
static bool validPiece(uint16_t item){
    int house=design(item),n=roll(item);
    return house>=1&&house<=Houses&&n>=3&&n<=21&&grade(item)==lower(3,(n-3)/4);
}
static uint16_t makePiece(int house,int n){
    return uint16_t(house+lower(3,(n-3)/4)*16+n*64);
}
uint16_t spoils(uint32_t seed,int number,int seat,int& index,int tier,int challenge){
    const uint32_t x=scramble(seed^uint32_t(number)*0xd1b54a35u^uint32_t(seat+1)*0x85ebca6bu);
    index=int(x%(Slots*Houses));
    int chance=int((x>>9)%100);
    int rarity=chance<8?3:chance<28?2:chance<62?1:0;
    rarity=journeyGrade(ascendedRarity(rarity,tier,chance,challenge),number,chance,tier,challenge);
    if(challenge>0&&challenge<=3&&rarity==3&&(x>>30)==3)return makePiece(1+index%Houses,18+challenge);
    if(number%5==0)rarity=higher(2,rarity);
    return makePiece(1+index%Houses,3+4*rarity+int(x>>30));
}
int setCount(const Loadout& g,int house){
    int n=0;for(auto p:g.pieces)n+=design(p)==house;return n;
}
bool legendary(const Loadout& g,int slot){return grade(g.pieces[slot])==3;}
bool Arsenal::usable(int index)const{return index>=0&&index<Slots*Houses&&vault[index]!=0;}
bool Arsenal::receive(int index,uint16_t piece){
    if(index<0||index>=Slots*Houses||!validPiece(piece)||design(piece)!=1+index%Houses||roll(vault[index])>=roll(piece))return false;
    vault[index]=piece;last=uint8_t(index+1);
    if(!worn[index/Houses])worn[index/Houses]=uint8_t(design(piece));
    return true;
}
bool Arsenal::sound()const{
    if(last>Slots*Houses||buildings>3)return false;
    for(int i=0;i<Slots*Houses;++i)if(vault[i]&&(!validPiece(vault[i])||design(vault[i])!=1+i%Houses))return false;
    for(int i=0;i<Slots;++i)if(worn[i]&&(worn[i]>Houses||!vault[i*Houses+worn[i]-1]))return false;
    return true;
}
int Arsenal::salvage(int index)const{return usable(index)?4+grade(vault[index])*6:0;}
int Arsenal::price(int index)const{return usable(index)&&roll(vault[index])<18?6+2*roll(vault[index]):0;}
int merchantFee(int slot){return 14+slot*2;}
void unlock(Arsenal& a,int bosses,int wave){
    if(wave>=3)a.buildings|=1;
    if(bosses>=1||wave>=6)a.buildings|=2;
}
bool Arsenal::change(int index,int action,int& coins){
    if(index<0||index>=Slots*Houses)return false;
    int slot=index/Houses,house=1+index%Houses;
    auto& pos=worn[slot];
    if(action==Trade){
        if(usable(index)||coins<merchantFee(slot))return false;
        coins-=merchantFee(slot);
        return receive(index,makePiece(house,(buildings&2)?7:4));
    }
    if(!usable(index))return false;
    if(action==Wear)pos=uint8_t(pos==house?0:house);
    else if(action==Temper){
        int fee=price(index);
        if(!fee||coins<fee)return false;
        coins-=fee;vault[index]=makePiece(house,roll(vault[index])+1);
    }else if(action==Salvage){
        if(pos==house)return false;
        coins=lower(1000000000,coins+salvage(index));vault[index]=0;
        if(last==index+1)last=0;
    }else return false;
    return true;
}
void restoreRun8(Run& r,const void* bytes){
    static_assert(offsetof(Run,vault)==56600);
    r=Run{};
    std::memcpy(&r,bytes,56600);
}
void restoreRun7(Run& r,const void* bytes){
    // 1.6 stored three companions, an enchantment, a cloak, then route through drops.
    constexpr size_t head=56424,tail=56428;
    static_assert(offsetof(Run,gear)==head+2*sizeof(Companion));
    static_assert(offsetof(Run,spec)-offsetof(Run,route)==56536-tail);
    r=Run{};
    auto* b=static_cast<const unsigned char*>(bytes);
    std::memcpy(&r,b,head);
    std::memcpy(&r.gear,b+head,4);
    std::memcpy(&r.route,b+tail,56536-tail);
}
