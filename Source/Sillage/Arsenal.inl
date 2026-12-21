// Six slots with three houses each. The slot is implied by the loadout index.
const Text& passiveInfo(int id,bool english){
    static constexpr Text fr[]={
        {"",""},
        {"Feu follet","Les Coups critiques appliquent Brûlure 3 s. Tuer une cible en feu applique Brûlure 3 s à 3 m de celle-ci."},
        {"Glace noire","Au début de {power}, appliquez Givre 2 s à 5 m de vous. Les impacts d’attaque automatique appliquent Marque 2 s aux cibles déjà sous Givre."},
        {"Haie d’épines","L’Esquive donne 4 de Bouclier. Quand le Bouclier absorbe des dégâts, infligez 32 dégâts sur 4 m et repoussez les ennemis mineurs."},
        {"Âmes jumelles","Après {technique}, levez 1 Squelette pour 4 s. Doublez le nombre de Squelettes levés, jusqu’à 5 actifs."},
        {"Derniers rites","Chaque 6e élimination lève un Squelette pour 4 s. À l’expiration ou au sacrifice, chacun inflige 36 dégâts sur 3 m."},
        {"Sillage écarlate","L’Esquive inflige 18 dégâts sur 4 m. Sous 50 % de PV, infligez 36 dégâts à la place et gagnez Hâte 1 s."},
        {"Cadence","Augmentez votre vitesse d’attaque de 15 %."},
        {"Peau de fer","Subissez 10 % de dégâts en moins, y compris sur le Bouclier."},
        {"Souffle vital","Chaque seconde, récupérez 0,8 % de vos PV maximum."},
        {"Pas cadencé","Au début de {power}, réduisez la recharge de l’Esquive de 1,5 s."},
        {"Reprise","Après les autres effets d’Esquive, gagnez Hâte 1 s ou prolongez-la de 1 s (max. 5 s)."},
        {"Relève","Au début de {technique}, réduisez la recharge de {power} de 1,5 s."},
    };
    static constexpr Text en[]={
        {"",""},
        {"Wispfire","Critical Strikes apply Burn for 3 s. Killing a burning enemy applies Burn for 3 s within 3 m of it."},
        {"Black Ice","When {power} starts, apply Chill for 2 s within 5 m of you. Auto-attack hits apply Mark for 2 s to targets already affected by Chill."},
        {"Thorn Hedge","Dodge grants 4 Shield. When Shield absorbs damage, deal 32 damage within 4 m and push lesser enemies back."},
        {"Twin Souls","After {technique} resolves, raise 1 Skeleton for 4 s. Double all Skeletons raised, up to 5 active."},
        {"Last Rites","Every 6th kill raises a Skeleton for 4 s. On expiry or sacrifice, each Skeleton deals 36 damage within 3 m."},
        {"Crimson Wake","Dodge deals 18 damage within 4 m. Below 50% HP, deal 36 instead and gain Haste for 1 s."},
        {"Quick Hands","Increase Attack Speed by 15%."},
        {"Iron Hide","Take 10% less damage, including damage to Shield."},
        {"Steady Pulse","Every second, recover 0.8% of your maximum HP."},
        {"Relay Step","When {power} starts, reduce your Dodge Cooldown by 1.5 s."},
        {"Back in Stride","After other Dodge effects, gain 1 s of Haste. If already active, extend it by 1 s, up to 5 s."},
        {"Hand Off","When {technique} starts, reduce the Cooldown of {power} by 1.5 s."},
    };
    static_assert(sizeof(fr)/sizeof(Text)==PassiveEnd&&sizeof(en)==sizeof(fr));
    return (english?en:fr)[id>=1&&id<PassiveEnd?id:0];
}
static bool validPiece(uint16_t item,int slot){
    int house=design(item),n=roll(item);
    return house>=1&&house<=designsFor(slot)&&n>=3&&n<=22&&item==packGear(house,n);
}
static uint16_t makePiece(int house,int n){
    return packGear(house,n);
}
// Independent of combat RNG. Preserve every input across a checkpoint.
uint16_t actPiece(uint32_t seed,int number,int seat,int& index,int tier,int source,bool legacy,bool vintage){
    static constexpr int weaponChance[]={4,9,28,45};
    source=lower(3,higher(0,source));
    const uint32_t token=scramble(seed^uint32_t(number)*0xd1b54a35u^uint32_t(seat+1)*0x85ebca6bu);
    const int slot=int(token%100)<weaponChance[source]?0:1+int((token/100)%5);
    const uint32_t shape=scramble(token^0x6ee2a579u);
    const int house=int(shape%(legacy?Houses:vintage?(slot==5?4:3):designsFor(slot)));
    const int rarity=findQuality(scramble(token^0xc2975a4du),tier,source);
    index=gearIndex(slot,house+1);
    return makePiece(house+1,3+4*rarity+int(shape>>30));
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
    int n=0;for(auto p:g.pieces)n+=family(design(p))==house;return n;
}
bool legendary(const Loadout& g,int slot){return grade(g.pieces[slot])==4;}
bool Arsenal::usable(int index)const{return index>=0&&index<PieceCount&&this->piece(index)!=0;}
bool Arsenal::receive(int index,uint16_t piece){
    if(index<0||index>=PieceCount||!validPiece(piece,gearSlotOf(index))||design(piece)!=gearHouseOf(index)||roll(this->piece(index))>=roll(piece))return false;
    this->piece(index)=piece;last=uint8_t(index+1);
    return true;
}
int Arsenal::emptyCell()const{
    for(int i=0;i<capacity();++i)if(!cellAt(i).piece)return i;
    return -1;
}
Arsenal::Copy Arsenal::at(int i)const{
    if(i>=0&&i<capacity())return cellAt(i);
    if(i<160||i>=166||!worn[i-160])return {};
    const int id=gearIndex(i-160,worn[i-160]);
    return {piece(id),uint8_t(id)};
}
bool Arsenal::arrange(){
    if(!sound())return false;
    for(int i=0;i<PieceCount;++i)if(piece(i)&&worn[gearSlotOf(i)]!=gearHouseOf(i)){
        if(emptyCell()<0&&pages<10)++pages;
        int cell=emptyCell();if(cell<0)return false;
        cellAt(cell)={piece(i),uint8_t(i)};piece(i)=0;
    }
    return true;
}
int Arsenal::deposit(int id,uint16_t item,uint32_t seed){
    if(id<0||id>=PieceCount||!validPiece(item,gearSlotOf(id))||design(item)!=gearHouseOf(id))return 0;
    const int free=emptyCell();
    if(free<0)return 5;
    cellAt(free)={item,uint8_t(id)};if(wardrobe.schema){identify(free,seed);++wardrobe.revision;}last=uint8_t(id+1);return 0;
}
bool Arsenal::move(int from,int to){
    if(wardrobe.schema){
        if(from<0||from>=capacity()||to<0||to>=capacity()||from==to||!at(from).piece)return false;
        std::swap(cellAt(from),cellAt(to));std::swap(wardrobe.items[from],wardrobe.items[to]);
        return true;
    }
    if(from>=160&&to>=0&&to<160)return to<capacity()&&at(from).piece&&
        (at(to).piece?move(to,from):[&](){
            auto old=at(from);cellAt(to)=old;piece(old.index)=0;worn[from-160]=0;return true;
        }());
    auto src=at(from);
    if(!src.piece||from>=160||to==from||to<0)return false;
    if(to<capacity()){
        cellAt(from)=at(to);cellAt(to)=src;return true;
    }
    int slot=gearSlotOf(src.index);
    if(to!=160+slot)return false;
    auto old=at(to);
    if(old.piece)piece(old.index)=0;
    cellAt(from)=old;piece(src.index)=src.piece;worn[slot]=uint8_t(gearHouseOf(src.index));return true;
}
Arsenal::Copy Arsenal::stock(uint32_t hour,int pos){
    if(pos<0||pos>=Slots)return {};
    uint32_t h=scramble(hour+uint32_t(pos)*0x9136af71u);
    int house=1+int((hour+uint32_t(pos)*5)%6);
    int value=3+int(h%4)+4*(h%100<6?3:h%100<28?2:h%100<72?1:0);
    return {makePiece(house,value),uint8_t(gearIndex(pos,house))};
}
bool Arsenal::shop(uint32_t hour,int pos,int& coins){
    auto offer=stock(hour,pos);
    if(!offer.piece||hour<rotation||(hour==rotation&&(sold&(1<<pos)))||emptyCell()<0||coins<cost(offer))return false;
    if(hour!=rotation){sold=0;rotation=hour;}
    deposit(offer.index,offer.piece,hour*13+pos);sold|=uint16_t(1<<pos);coins-=cost(offer);return true;
}
bool Arsenal::work(int i,bool salvageItem,int& coins){
    auto item=at(i);if(!item.piece)return false;
    if(salvageItem){
        if(i>=160||protectedCopy(i))return false;
        wardrobe.items[i]={};
        coins=lower(1000000000,coins+4+6*grade(item.piece));cellAt(i)={};return true;
    }
    int n=roll(item.piece),fee=6+2*n;
    if(n==6+4*grade(item.piece)||coins<fee)return false;
    uint16_t refined=makePiece(gearHouseOf(item.index),n+1);
    if(i>=160)piece(item.index)=refined;else cellAt(i).piece=refined;
    coins-=fee;return true;
}
// Always retain the best roll at its known address. Store the displaced
// item, including a former favourite. Never silently equip an empty slot.
int Arsenal::store(int index,uint16_t piece){
    if(index<0||index>=PieceCount||!validPiece(piece,gearSlotOf(index))||design(piece)!=gearHouseOf(index))return 0;
    auto prior=this->piece(index);
    if(receive(index,piece)){
        if(!prior)return 0;
        piece=prior;
    }
    for(int i=0;i<capacity();++i)if(!cellAt(i).piece){
        cellAt(i)={piece,uint8_t(index)};
        return 0;
    }
    return 5;
}
bool Arsenal::manage(int cell,int operation,int& coins){
    if(operation==0){
        const int priceNow=pagePrice();
        if(!priceNow||coins<priceNow||cell!=pages)return false;
        coins-=priceNow;++pages;return true;
    }
    if(cell<0||cell>=capacity())return false;
    auto& copy=cellAt(cell);
    if(!copy.piece)return false;
    if(operation==1){
        const int index=copy.index;
        if(this->piece(index))return false;
        if(!receive(index,copy.piece))return false;
        worn[gearSlotOf(index)]=uint8_t(gearHouseOf(index));
    }else if(operation==2)coins=lower(1000000000,coins+4+grade(copy.piece)*6);
    else return false;
    copy={};return true;
}
bool Arsenal::sound()const{
    if(pages<1||pages>10||sold>63||!consistent())return false;
    for(int i=0;i<160;++i){
        const auto& c=cellAt(i);
        if(c.piece&&(i>=capacity()||c.index>=PieceCount||!validPiece(c.piece,gearSlotOf(c.index))||design(c.piece)!=gearHouseOf(c.index)))return false;
    }
    if(last>PieceCount||buildings>3)return false;
    for(int i=0;i<PieceCount;++i)if(piece(i)&&(!validPiece(piece(i),gearSlotOf(i))||design(piece(i))!=gearHouseOf(i)))return false;
    for(int i=0;i<Slots;++i)if(worn[i]&&(worn[i]>designsFor(i)||!piece(gearIndex(i,worn[i]))))return false;
    return true;
}
int Arsenal::salvage(int index)const{return usable(index)?4+grade(this->piece(index))*6:0;}
int Arsenal::price(int index)const{
    if(!usable(index)||roll(this->piece(index))==6+4*grade(this->piece(index)))return 0;
    return 6+2*roll(this->piece(index));
}
int merchantFee(int slot){return 14+slot*2;}
void unlock(Arsenal& a,int bosses,int wave){
    if(wave>=3)a.buildings|=1;
    if(bosses>=1||wave>=6)a.buildings|=2;
}
bool Arsenal::change(int index,int action,int& coins){
    if(index<0||index>=PieceCount)return false;
    int slot=gearSlotOf(index),house=gearHouseOf(index);
    auto& pos=worn[slot];
    if(action==Trade){
        if(index==Reliquary||!slot||usable(index)||coins<merchantFee(slot))return false;
        coins-=merchantFee(slot);
        return receive(index,makePiece(house,(buildings&2)?7:4));
    }
    if(!usable(index))return false;
    if(action==Wear)pos=uint8_t(pos==house?0:house);
    else if(action==Temper){
        int fee=price(index);
        if(!fee||coins<fee)return false;
        coins-=fee;this->piece(index)=makePiece(house,roll(this->piece(index))+1);
    }else if(action==Salvage){
        if(pos==house)return false;
        coins=lower(1000000000,coins+salvage(index));this->piece(index)=0;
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
